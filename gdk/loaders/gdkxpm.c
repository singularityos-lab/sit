/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "gdkxpmprivate.h"

#include <glib/gi18n-lib.h>
#include <pango/pango.h>
#include "gdkprofilerprivate.h"

#define MAX_CHARS_PER_PIXEL 31

typedef struct
{
  const char *data;
  const char *end;
  gboolean xpm2;
} Reader;

typedef struct
{
  guchar rgba[4];
} XpmColor;

static gboolean
reader_next_c_string (Reader      *reader,
                      const char **start,
                      gsize       *length)
{
  const char *p = reader->data;

  while (p < reader->end)
    {
      if (*p == '/' && p + 1 < reader->end && p[1] == '*')
        {
          p += 2;
          while (p + 1 < reader->end && !(p[0] == '*' && p[1] == '/'))
            p++;
          p += 2;
        }
      else if (*p == '"')
        {
          const char *q = ++p;

          while (q < reader->end && *q != '"')
            q++;
          if (q >= reader->end)
            return FALSE;

          *start = p;
          *length = q - p;
          reader->data = q + 1;
          return TRUE;
        }
      else
        p++;
    }

  return FALSE;
}

static gboolean
reader_next_line (Reader      *reader,
                  const char **start,
                  gsize       *length)
{
  const char *p = reader->data;
  const char *eol;

  if (p >= reader->end)
    return FALSE;

  eol = memchr (p, '\n', reader->end - p);
  if (eol == NULL)
    eol = reader->end;

  *start = p;
  *length = eol - p;
  if (*length > 0 && p[*length - 1] == '\r')
    (*length)--;
  reader->data = eol < reader->end ? eol + 1 : eol;

  return TRUE;
}

static gboolean
reader_next (Reader      *reader,
             const char **start,
             gsize       *length)
{
  if (reader->xpm2)
    return reader_next_line (reader, start, length);

  return reader_next_c_string (reader, start, length);
}

static int
color_key_rank (const char *word,
                gsize       length)
{
  if (length == 1 && word[0] == 'c')
    return 5;
  if (length == 1 && word[0] == 'g')
    return 4;
  if (length == 2 && word[0] == 'g' && word[1] == '4')
    return 3;
  if (length == 1 && word[0] == 'm')
    return 2;
  if (length == 1 && word[0] == 's')
    return 1;

  return 0;
}

static char *
extract_color (const char *spec,
               gsize       length)
{
  const char *p = spec, *end = spec + length;
  GString *value = NULL;
  char *best = NULL;
  int best_rank = 0, rank = 0;

  while (p < end)
    {
      const char *word;
      gsize word_length;
      int word_rank;

      while (p < end && g_ascii_isspace (*p))
        p++;
      if (p >= end)
        break;

      word = p;
      while (p < end && !g_ascii_isspace (*p))
        p++;
      word_length = p - word;

      word_rank = color_key_rank (word, word_length);
      if (word_rank > 0 && (value == NULL || value->len > 0))
        {
          if (value != NULL && rank > best_rank)
            {
              g_free (best);
              best = g_string_free (value, FALSE);
              best_rank = rank;
            }
          else if (value != NULL)
            g_string_free (value, TRUE);

          value = g_string_new (NULL);
          rank = word_rank;
          continue;
        }

      if (value == NULL)
        continue;

      if (value->len > 0)
        g_string_append_c (value, ' ');
      g_string_append_len (value, word, word_length);
    }

  if (value != NULL && value->len > 0 && rank > best_rank)
    {
      g_free (best);
      best = g_string_free (value, FALSE);
    }
  else if (value != NULL)
    g_string_free (value, TRUE);

  return best;
}

static gboolean
parse_color (const char *name,
             XpmColor   *color)
{
  PangoColor pango_color;

  if (g_ascii_strcasecmp (name, "None") == 0)
    {
      memset (color->rgba, 0, 4);
      return TRUE;
    }

  if (!pango_color_parse (&pango_color, name))
    return FALSE;

  color->rgba[0] = pango_color.red >> 8;
  color->rgba[1] = pango_color.green >> 8;
  color->rgba[2] = pango_color.blue >> 8;
  color->rgba[3] = 255;

  return TRUE;
}

static gboolean
corrupt (GError     **error,
         const char  *message)
{
  g_set_error_literal (error,
                       GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_CORRUPT_IMAGE,
                       message);
  return FALSE;
}

GdkTexture *
gdk_load_xpm (GBytes  *bytes,
              GError **error)
{
  Reader reader;
  const char *line;
  gsize length, size;
  guint width, height, n_colors, cpp, i, x, y;
  GHashTable *colors;
  XpmColor *table, *fallback = NULL;
  gboolean has_alpha = FALSE;
  guchar *pixels;
  char *header;
  G_GNUC_UNUSED guint64 before = GDK_PROFILER_CURRENT_TIME;

  reader.data = g_bytes_get_data (bytes, &size);
  reader.end = reader.data + size;
  reader.xpm2 = gdk_loader_has_prefix (bytes, 0, "! XPM2", 6);
  if (reader.xpm2)
    reader_next_line (&reader, &line, &length);

  if (!reader_next (&reader, &line, &length))
    {
      corrupt (error, _("No XPM header found"));
      return NULL;
    }

  header = g_strndup (line, length);
  if (sscanf (header, "%u %u %u %u", &width, &height, &n_colors, &cpp) != 4)
    {
      g_free (header);
      corrupt (error, _("Invalid XPM header"));
      return NULL;
    }
  g_free (header);

  if (width == 0 || height == 0)
    {
      corrupt (error, _("XPM file has image width or height <= 0"));
      return NULL;
    }
  if (cpp == 0 || cpp > MAX_CHARS_PER_PIXEL)
    {
      corrupt (error, _("XPM has invalid number of chars per pixel"));
      return NULL;
    }
  if (n_colors == 0 || (cpp < 4 && n_colors > (1u << (cpp * 8))) || n_colors > size)
    {
      corrupt (error, _("XPM file has invalid number of colors"));
      return NULL;
    }

  colors = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
  table = g_new0 (XpmColor, n_colors);

  for (i = 0; i < n_colors; i++)
    {
      char *name;

      if (!reader_next (&reader, &line, &length) || length < cpp)
        {
          corrupt (error, _("Cannot read XPM colormap"));
          goto fail;
        }

      name = extract_color (line + cpp, length - cpp);
      if (name == NULL || !parse_color (name, &table[i]))
        {
          g_free (name);
          corrupt (error, _("Cannot read XPM colormap"));
          goto fail;
        }

      if (table[i].rgba[3] == 0)
        {
          has_alpha = TRUE;
          fallback = &table[i];
        }

      g_free (name);
      g_hash_table_insert (colors, g_strndup (line, cpp), &table[i]);
    }

  if (fallback == NULL)
    fallback = &table[0];

  pixels = gdk_loader_alloc_rgba8 (width, height, error);
  if (pixels == NULL)
    goto fail;

  for (y = 0; y < height; y++)
    {
      char key[MAX_CHARS_PER_PIXEL + 1];

      if (!reader_next (&reader, &line, &length))
        break;

      for (x = 0; x < width && (gsize) (x + 1) * cpp <= length; x++)
        {
          XpmColor *color;

          memcpy (key, line + (gsize) x * cpp, cpp);
          key[cpp] = '\0';
          color = g_hash_table_lookup (colors, key);
          if (color == NULL)
            color = fallback;

          memcpy (pixels + ((gsize) y * width + x) * 4, color->rgba, 4);
        }
    }

  g_hash_table_unref (colors);
  g_free (table);

  gdk_profiler_end_mark (before, "Load xpm", NULL);

  return gdk_loader_texture_new_rgba8 (pixels, width, height, has_alpha);

fail:
  g_hash_table_unref (colors);
  g_free (table);
  return NULL;
}
