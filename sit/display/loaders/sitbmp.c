/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "sitbmpprivate.h"

#include <glib/gi18n-lib.h>
#include "sitprofilerprivate.h"

#define FILE_HEADER_SIZE 14
#define CORE_HEADER_SIZE 12
#define INFO_HEADER_SIZE 40

enum {
  COMPRESSION_RGB = 0,
  COMPRESSION_RLE8 = 1,
  COMPRESSION_RLE4 = 2,
  COMPRESSION_BITFIELDS = 3,
  COMPRESSION_ALPHA_BITFIELDS = 6,
};

typedef struct
{
  guint32 mask;
  guint shift;
  guint bits;
} Channel;

typedef struct
{
  const guchar *data;
  gsize size;

  guint width;
  guint height;
  gboolean top_down;
  guint bpp;
  guint compression;
  gboolean icon;

  const guchar *palette;
  guint palette_entry_size;
  guint palette_count;

  Channel channels[4];
  gboolean has_alpha_mask;

  const guchar *pixels;
  gsize pixels_size;
} Dib;

static guint16
read16 (const guchar *data)
{
  return data[0] | (data[1] << 8);
}

static guint32
read32 (const guchar *data)
{
  return (guint32) data[0] |
         ((guint32) data[1] << 8) |
         ((guint32) data[2] << 16) |
         ((guint32) data[3] << 24);
}

static void
set_corrupt_error (GError **error)
{
  g_set_error_literal (error,
                       SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_CORRUPT_IMAGE,
                       _("Error reading BMP data"));
}

static void
set_channel (Channel *channel,
             guint32  mask)
{
  channel->mask = mask;
  channel->shift = 0;
  channel->bits = 0;

  if (mask == 0)
    return;

  while ((mask & 1) == 0)
    {
      mask >>= 1;
      channel->shift++;
    }

  while (mask & 1)
    {
      mask >>= 1;
      channel->bits++;
    }
}

static guchar
channel_value (const Channel *channel,
               guint32        pixel)
{
  guint32 value;

  if (channel->bits == 0)
    return 0;

  value = (pixel & channel->mask) >> channel->shift;

  if (channel->bits >= 8)
    return value >> (channel->bits - 8);

  return (value * 255 + ((1u << channel->bits) - 1) / 2) /
         ((1u << channel->bits) - 1);
}

static gsize
row_stride (const Dib *dib)
{
  return (((gsize) dib->width * dib->bpp + 31) / 32) * 4;
}

static guchar *
output_row (const Dib *dib,
            guchar    *output,
            guint      row)
{
  guint y = dib->top_down ? row : dib->height - 1 - row;

  return output + (gsize) y * dib->width * 4;
}

static void
put_palette_color (const Dib *dib,
                   guchar    *pixel,
                   guint      index)
{
  const guchar *entry;

  pixel[3] = 255;

  if (index >= dib->palette_count)
    {
      pixel[0] = pixel[1] = pixel[2] = 0;
      return;
    }

  entry = dib->palette + (gsize) index * dib->palette_entry_size;
  pixel[0] = entry[2];
  pixel[1] = entry[1];
  pixel[2] = entry[0];
}

static gboolean
decode_rows (const Dib *dib,
             guchar    *output,
             GError   **error)
{
  gsize stride = row_stride (dib);
  guint row, x;

  if (stride * dib->height > dib->pixels_size)
    {
      set_corrupt_error (error);
      return FALSE;
    }

  for (row = 0; row < dib->height; row++)
    {
      const guchar *src = dib->pixels + stride * row;
      guchar *dest = output_row (dib, output, row);

      for (x = 0; x < dib->width; x++, dest += 4)
        {
          guint32 pixel;

          switch (dib->bpp)
            {
            case 1:
              put_palette_color (dib, dest, (src[x / 8] >> (7 - x % 8)) & 1);
              break;

            case 4:
              put_palette_color (dib, dest, (src[x / 2] >> (x % 2 ? 0 : 4)) & 15);
              break;

            case 8:
              put_palette_color (dib, dest, src[x]);
              break;

            case 16:
              pixel = read16 (src + x * 2);
              dest[0] = channel_value (&dib->channels[0], pixel);
              dest[1] = channel_value (&dib->channels[1], pixel);
              dest[2] = channel_value (&dib->channels[2], pixel);
              dest[3] = dib->has_alpha_mask
                        ? channel_value (&dib->channels[3], pixel) : 255;
              break;

            case 24:
              dest[0] = src[x * 3 + 2];
              dest[1] = src[x * 3 + 1];
              dest[2] = src[x * 3];
              dest[3] = 255;
              break;

            case 32:
              pixel = read32 (src + x * 4);
              dest[0] = channel_value (&dib->channels[0], pixel);
              dest[1] = channel_value (&dib->channels[1], pixel);
              dest[2] = channel_value (&dib->channels[2], pixel);
              dest[3] = dib->has_alpha_mask
                        ? channel_value (&dib->channels[3], pixel) : 255;
              break;

            default:
              g_assert_not_reached ();
            }
        }
    }

  return TRUE;
}

static void
put_rle_index (const Dib *dib,
               guchar    *output,
               guint      x,
               guint      row,
               guint      index)
{
  if (x >= dib->width || row >= dib->height)
    return;

  put_palette_color (dib, output_row (dib, output, row) + (gsize) x * 4, index);
}

static gboolean
decode_rle (const Dib *dib,
            guchar    *output,
            GError   **error)
{
  const guchar *src = dib->pixels;
  gsize size = dib->pixels_size;
  gsize i = 0;
  guint x = 0, row = 0;
  gboolean four = dib->compression == COMPRESSION_RLE4;

  while (i + 1 < size)
    {
      guint count = src[i];
      guint value = src[i + 1];
      guint n;

      i += 2;

      if (count > 0)
        {
          for (n = 0; n < count; n++, x++)
            {
              guint index = four ? (n % 2 ? value & 15 : value >> 4) : value;
              put_rle_index (dib, output, x, row, index);
            }
          continue;
        }

      if (value == 0)
        {
          x = 0;
          row++;
          continue;
        }

      if (value == 1)
        return TRUE;

      if (value == 2)
        {
          if (i + 1 >= size)
            break;
          x += src[i];
          row += src[i + 1];
          i += 2;
          continue;
        }

      n = four ? (value + 1) / 2 : value;
      if (i + n > size)
        break;

      for (guint k = 0; k < value; k++, x++)
        {
          guint index = four ? (k % 2 ? src[i + k / 2] & 15 : src[i + k / 2] >> 4)
                             : src[i + k];
          put_rle_index (dib, output, x, row, index);
        }

      i += n + (n % 2);
    }

  if (row >= dib->height)
    return TRUE;

  set_corrupt_error (error);
  return FALSE;
}

static gboolean
alpha_is_empty (const Dib    *dib,
                const guchar *output)
{
  gsize i, count = (gsize) dib->width * dib->height;

  for (i = 0; i < count; i++)
    {
      if (output[i * 4 + 3] != 0)
        return FALSE;
    }

  return TRUE;
}

static void
make_opaque (const Dib *dib,
             guchar    *output)
{
  gsize i, count = (gsize) dib->width * dib->height;

  for (i = 0; i < count; i++)
    output[i * 4 + 3] = 255;
}

static void
apply_and_mask (const Dib *dib,
                guchar    *output)
{
  gsize stride = (((gsize) dib->width + 31) / 32) * 4;
  gsize offset = row_stride (dib) * dib->height;
  const guchar *mask;
  guint row, x;

  if (offset > dib->pixels_size ||
      stride * dib->height > dib->pixels_size - offset)
    return;

  mask = dib->pixels + offset;

  for (row = 0; row < dib->height; row++)
    {
      const guchar *src = mask + stride * row;
      guchar *dest = output_row (dib, output, row);

      for (x = 0; x < dib->width; x++)
        {
          if ((src[x / 8] >> (7 - x % 8)) & 1)
            dest[x * 4 + 3] = 0;
        }
    }
}

static gboolean
read_header (Dib     *dib,
             gsize    header_offset,
             gsize    pixel_offset,
             GError **error)
{
  const guchar *header;
  gsize header_size, masks_size = 0, palette_offset;
  gint32 height;
  guint32 colors_used = 0;

  if (header_offset + 4 > dib->size)
    {
      set_corrupt_error (error);
      return FALSE;
    }

  header = dib->data + header_offset;
  header_size = read32 (header);

  if (header_size < CORE_HEADER_SIZE ||
      header_offset + header_size > dib->size ||
      (header_size > CORE_HEADER_SIZE && header_size < INFO_HEADER_SIZE))
    {
      set_corrupt_error (error);
      return FALSE;
    }

  if (header_size == CORE_HEADER_SIZE)
    {
      dib->width = read16 (header + 4);
      height = (gint16) read16 (header + 6);
      dib->bpp = read16 (header + 10);
      dib->compression = COMPRESSION_RGB;
      dib->palette_entry_size = 3;
    }
  else
    {
      gint32 width = read32 (header + 4);

      if (width <= 0)
        {
          set_corrupt_error (error);
          return FALSE;
        }

      dib->width = width;
      height = read32 (header + 8);
      dib->bpp = read16 (header + 14);
      dib->compression = read32 (header + 16);
      colors_used = read32 (header + 32);
      dib->palette_entry_size = 4;
    }

  if (dib->icon)
    height /= 2;

  if (height == 0 || height == G_MININT32)
    {
      set_corrupt_error (error);
      return FALSE;
    }

  dib->top_down = height < 0;
  dib->height = ABS (height);

  if (dib->compression == COMPRESSION_BITFIELDS ||
      dib->compression == COMPRESSION_ALPHA_BITFIELDS)
    {
      guint count = dib->compression == COMPRESSION_BITFIELDS ? 3 : 4;
      const guchar *masks;

      if (header_size >= INFO_HEADER_SIZE + 4 * count)
        masks = header + INFO_HEADER_SIZE;
      else
        {
          masks_size = 4 * count;
          if (header_offset + header_size + masks_size > dib->size)
            {
              set_corrupt_error (error);
              return FALSE;
            }
          masks = header + header_size;
        }

      set_channel (&dib->channels[0], read32 (masks));
      set_channel (&dib->channels[1], read32 (masks + 4));
      set_channel (&dib->channels[2], read32 (masks + 8));

      if (count == 4 || header_size >= INFO_HEADER_SIZE + 16)
        set_channel (&dib->channels[3], read32 (masks + 12));

      dib->has_alpha_mask = dib->channels[3].mask != 0;
    }
  else if (dib->bpp == 16)
    {
      set_channel (&dib->channels[0], 0x7c00);
      set_channel (&dib->channels[1], 0x03e0);
      set_channel (&dib->channels[2], 0x001f);
    }
  else if (dib->bpp == 32)
    {
      set_channel (&dib->channels[0], 0x00ff0000);
      set_channel (&dib->channels[1], 0x0000ff00);
      set_channel (&dib->channels[2], 0x000000ff);
      set_channel (&dib->channels[3], 0xff000000);
      dib->has_alpha_mask = TRUE;
    }

  switch (dib->compression)
    {
    case COMPRESSION_RGB:
      if (dib->bpp != 1 && dib->bpp != 4 && dib->bpp != 8 &&
          dib->bpp != 16 && dib->bpp != 24 && dib->bpp != 32)
        goto unsupported;
      break;

    case COMPRESSION_RLE8:
      if (dib->bpp != 8)
        goto unsupported;
      break;

    case COMPRESSION_RLE4:
      if (dib->bpp != 4)
        goto unsupported;
      break;

    case COMPRESSION_BITFIELDS:
    case COMPRESSION_ALPHA_BITFIELDS:
      if (dib->bpp != 16 && dib->bpp != 32)
        goto unsupported;
      break;

    default:
      goto unsupported;
    }

  palette_offset = header_offset + header_size + masks_size;

  if (dib->bpp <= 8)
    {
      guint max_colors = 1u << dib->bpp;

      dib->palette_count = colors_used ? MIN (colors_used, max_colors)
                                       : max_colors;

      if (palette_offset +
          (gsize) dib->palette_count * dib->palette_entry_size > dib->size)
        dib->palette_count = (dib->size - palette_offset) /
                             dib->palette_entry_size;

      dib->palette = dib->data + palette_offset;
      palette_offset += (gsize) dib->palette_count * dib->palette_entry_size;
    }

  if (pixel_offset == 0)
    pixel_offset = palette_offset;

  if (pixel_offset >= dib->size)
    {
      set_corrupt_error (error);
      return FALSE;
    }

  dib->pixels = dib->data + pixel_offset;
  dib->pixels_size = dib->size - pixel_offset;

  return TRUE;

unsupported:
  g_set_error (error,
               SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_UNSUPPORTED_CONTENT,
               _("Unsupported BMP compression %u with %u bits per pixel"),
               dib->compression, dib->bpp);
  return FALSE;
}

SitTexture *
sit_load_dib (const guchar  *data,
              gsize          size,
              gsize          header_offset,
              gsize          pixel_offset,
              gboolean       icon,
              GError       **error)
{
  Dib dib = { 0, };
  guchar *output;
  gboolean has_alpha;
  gboolean ok;

  dib.data = data;
  dib.size = size;
  dib.icon = icon;

  if (!read_header (&dib, header_offset, pixel_offset, error))
    return NULL;

  output = sit_loader_alloc_rgba8 (dib.width, dib.height, error);
  if (output == NULL)
    return NULL;

  if (dib.compression == COMPRESSION_RLE8 ||
      dib.compression == COMPRESSION_RLE4)
    ok = decode_rle (&dib, output, error);
  else
    ok = decode_rows (&dib, output, error);

  if (!ok)
    {
      g_free (output);
      return NULL;
    }

  has_alpha = dib.has_alpha_mask ||
              dib.compression == COMPRESSION_RLE8 ||
              dib.compression == COMPRESSION_RLE4;

  if (dib.has_alpha_mask && alpha_is_empty (&dib, output))
    {
      make_opaque (&dib, output);
      has_alpha = FALSE;
    }

  if (icon && !has_alpha)
    {
      apply_and_mask (&dib, output);
      has_alpha = TRUE;
    }

  return sit_loader_texture_new_rgba8 (output, dib.width, dib.height,
                                       has_alpha);
}

SitTexture *
sit_load_bmp (GBytes  *bytes,
              GError **error)
{
  const guchar *data;
  SitTexture *texture;
  gsize size;
  guint32 pixel_offset;
  G_GNUC_UNUSED guint64 before = SIT_PROFILER_CURRENT_TIME;

  data = g_bytes_get_data (bytes, &size);

  if (size < FILE_HEADER_SIZE + CORE_HEADER_SIZE)
    {
      set_corrupt_error (error);
      return NULL;
    }

  pixel_offset = read32 (data + 10);
  if (pixel_offset < FILE_HEADER_SIZE + CORE_HEADER_SIZE)
    {
      set_corrupt_error (error);
      return NULL;
    }

  texture = sit_load_dib (data, size, FILE_HEADER_SIZE, pixel_offset,
                          FALSE, error);

  sit_profiler_end_mark (before, "Load bmp", NULL);

  return texture;
}
