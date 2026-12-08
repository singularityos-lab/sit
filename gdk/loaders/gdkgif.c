/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "gdkgifprivate.h"

#include <glib/gi18n-lib.h>
#include "gdkprofilerprivate.h"

#include <gif_lib.h>

typedef struct
{
  const guchar *data;
  gsize size;
  gsize offset;
} GifSource;

static int
read_source (GifFileType *gif,
             GifByteType *buffer,
             int          length)
{
  GifSource *source = gif->UserData;
  gsize count;

  if (length <= 0)
    return 0;

  count = MIN ((gsize) length, source->size - source->offset);
  memcpy (buffer, source->data + source->offset, count);
  source->offset += count;

  return count;
}

static void
set_gif_error (GError **error,
               int      code)
{
  const char *message = GifErrorString (code);

  g_set_error (error,
               GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_CORRUPT_IMAGE,
               _("Error reading GIF data: %s"),
               message ? message : "?");
}

static void
close_gif (GifFileType *gif)
{
  int code;

  DGifCloseFile (gif, &code);
}

static void
draw_frame (guchar          *data,
            guint            canvas_width,
            guint            canvas_height,
            SavedImage      *image,
            ColorMapObject  *colors,
            int              transparent)
{
  GifImageDesc *desc = &image->ImageDesc;
  int x, y;

  for (y = 0; y < desc->Height; y++)
    {
      int row = desc->Top + y;

      if (row < 0 || (guint) row >= canvas_height)
        continue;

      for (x = 0; x < desc->Width; x++)
        {
          int column = desc->Left + x;
          int index = image->RasterBits[(gsize) y * desc->Width + x];
          guchar *pixel;
          GifColorType *color;

          if (column < 0 || (guint) column >= canvas_width)
            continue;

          if (index == transparent || index >= colors->ColorCount)
            continue;

          color = &colors->Colors[index];
          pixel = data + ((gsize) row * canvas_width + column) * 4;
          pixel[0] = color->Red;
          pixel[1] = color->Green;
          pixel[2] = color->Blue;
          pixel[3] = 255;
        }
    }
}

GdkTexture *
gdk_load_gif (GBytes  *bytes,
              GError **error)
{
  GraphicsControlBlock control = { 0, };
  ColorMapObject *colors;
  GifFileType *gif;
  SavedImage *image;
  GdkTexture *texture;
  GifSource source;
  guchar *data;
  int code;
  G_GNUC_UNUSED guint64 before = GDK_PROFILER_CURRENT_TIME;

  source.data = g_bytes_get_data (bytes, &source.size);
  source.offset = 0;

  gif = DGifOpen (&source, read_source, &code);
  if (gif == NULL)
    {
      set_gif_error (error, code);
      return NULL;
    }

  if (DGifSlurp (gif) != GIF_OK && gif->ImageCount == 0)
    {
      set_gif_error (error, gif->Error);
      close_gif (gif);
      return NULL;
    }

  if (gif->ImageCount == 0)
    {
      g_set_error_literal (error,
                           GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_CORRUPT_IMAGE,
                           _("GIF data contains no image"));
      close_gif (gif);
      return NULL;
    }

  image = &gif->SavedImages[0];
  colors = image->ImageDesc.ColorMap ? image->ImageDesc.ColorMap
                                     : gif->SColorMap;
  if (colors == NULL || image->RasterBits == NULL)
    {
      g_set_error_literal (error,
                           GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_CORRUPT_IMAGE,
                           _("GIF data contains no colors"));
      close_gif (gif);
      return NULL;
    }

  control.TransparentColor = NO_TRANSPARENT_COLOR;
  DGifSavedExtensionToGCB (gif, 0, &control);

  data = gdk_loader_alloc_rgba8 (MAX (gif->SWidth, 1),
                                 MAX (gif->SHeight, 1),
                                 error);
  if (data == NULL)
    {
      close_gif (gif);
      return NULL;
    }

  draw_frame (data,
              MAX (gif->SWidth, 1),
              MAX (gif->SHeight, 1),
              image,
              colors,
              control.TransparentColor);

  texture = gdk_loader_texture_new_rgba8 (data,
                                          MAX (gif->SWidth, 1),
                                          MAX (gif->SHeight, 1),
                                          TRUE);
  close_gif (gif);

  gdk_profiler_end_mark (before, "Load gif", NULL);

  return texture;
}
