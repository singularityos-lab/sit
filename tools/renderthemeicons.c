/* renderthemeicons.c
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include <glib.h>
#include <glib/gi18n.h>
#include <glib/gstdio.h>
#include <sit/display.h>

#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sittextureutilsprivate.h"

static int default_sizes[] = { 16, 24, 32, 48, 64, 96, 128 };

static char **size_args = NULL;
static gboolean quiet = FALSE;

static GOptionEntry entries[] = {
  { "size", 's', 0, G_OPTION_ARG_STRING_ARRAY, &size_args, N_("Render at this size, can be repeated"), N_("SIZE") },
  { "quiet", 'q', 0, G_OPTION_ARG_NONE, &quiet, N_("Print nothing"), NULL },
  { NULL }
};

typedef struct {
  char *subdir;
  char *context;
  int size;
} Target;

static gboolean
is_symbolic (const char *name)
{
  return g_str_has_suffix (name, "-symbolic.svg") ||
         g_str_has_suffix (name, ".symbolic.svg");
}

static char *
png_name (const char *svg_name)
{
  GString *name = g_string_new_len (svg_name, strlen (svg_name) - 4);

  g_string_append (name, ".png");
  return g_string_free (name, FALSE);
}

static gboolean
render_one (const char  *source,
            const char  *dest,
            int          size,
            GError     **error)
{
  GFile *file;
  GInputStream *stream;
  SitTexture *texture;
  gboolean only_fg = FALSE;
  gboolean saved;

  file = g_file_new_for_path (source);
  stream = G_INPUT_STREAM (g_file_read (file, NULL, error));
  g_object_unref (file);
  if (!stream)
    return FALSE;

  texture = sit_texture_new_from_stream_at_scale (stream, size, size, &only_fg, NULL, error);
  g_object_unref (stream);
  if (!texture)
    return FALSE;

  saved = sit_texture_save_to_png (texture, dest);
  g_object_unref (texture);
  if (!saved)
    g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_FAILED, "Cannot write %s", dest);

  return saved;
}

static int
render_dir (const char *theme,
            const char *subdir,
            const char *target_dir,
            int         size)
{
  char *source_dir, *dest_dir;
  GDir *dir;
  const char *name;
  int count = 0;

  source_dir = g_build_filename (theme, subdir, NULL);
  dest_dir = g_build_filename (theme, target_dir, NULL);
  dir = g_dir_open (source_dir, 0, NULL);
  if (!dir)
    goto out;

  if (g_mkdir_with_parents (dest_dir, 0755) != 0)
    goto out;

  while ((name = g_dir_read_name (dir)) != NULL)
    {
      char *source, *dest, *png, *link;
      GError *error = NULL;

      if (!g_str_has_suffix (name, ".svg") || is_symbolic (name))
        continue;

      source = g_build_filename (source_dir, name, NULL);
      png = png_name (name);
      dest = g_build_filename (dest_dir, png, NULL);
      link = g_file_read_link (source, NULL);
      g_unlink (dest);

      if (link && strchr (link, '/') == NULL && g_str_has_suffix (link, ".svg"))
        {
          char *target = png_name (link);
          if (symlink (target, dest) == 0)
            count++;
          g_free (target);
        }
      else if (render_one (source, dest, size, &error))
        count++;
      else
        {
          g_printerr ("%s: %s\n", source, error ? error->message : "cannot render");
          g_clear_error (&error);
        }

      g_free (link);
      g_free (dest);
      g_free (png);
      g_free (source);
    }

  g_dir_close (dir);

out:
  g_free (dest_dir);
  g_free (source_dir);
  return count;
}

static gboolean
has_dir (GPtrArray  *dirs,
         const char *name)
{
  return g_ptr_array_find_with_equal_func (dirs, name, g_str_equal, NULL);
}

static int
render_theme (const char *theme,
              int        *sizes,
              int         n_sizes)
{
  GKeyFile *index;
  char *index_path;
  char **dirs;
  GPtrArray *kept;
  GPtrArray *targets;
  GError *error = NULL;
  int total = 0;

  index_path = g_build_filename (theme, "index.theme", NULL);
  index = g_key_file_new ();
  g_key_file_set_list_separator (index, ',');
  if (!g_key_file_load_from_file (index, index_path, G_KEY_FILE_KEEP_COMMENTS, &error))
    {
      g_printerr ("%s: %s\n", index_path, error->message);
      g_error_free (error);
      g_key_file_free (index);
      g_free (index_path);
      return -1;
    }

  dirs = g_key_file_get_string_list (index, "Icon Theme", "Directories", NULL, NULL);
  kept = g_ptr_array_new_with_free_func (g_free);
  targets = g_ptr_array_new ();

  for (char **dir = dirs; dir && *dir; dir++)
    {
      char *type;

      if (g_key_file_get_boolean (index, *dir, "X-Sit-Prerendered", NULL))
        continue;

      g_ptr_array_add (kept, g_strdup (*dir));
      type = g_key_file_get_string (index, *dir, "Type", NULL);
      if (g_strcmp0 (type, "Scalable") == 0)
        g_ptr_array_add (targets, *dir);
      g_free (type);
    }

  for (guint i = 0; i < targets->len; i++)
    {
      const char *subdir = g_ptr_array_index (targets, i);
      char *context = g_key_file_get_string (index, subdir, "Context", NULL);
      char *leaf = g_path_get_basename (subdir);

      for (int s = 0; s < n_sizes; s++)
        {
          char *target = g_strdup_printf ("%dx%d/%s", sizes[s], sizes[s], leaf);
          int count = render_dir (theme, subdir, target, sizes[s]);

          if (count > 0)
            {
              if (!has_dir (kept, target))
                g_ptr_array_add (kept, g_strdup (target));
              g_key_file_set_integer (index, target, "Size", sizes[s]);
              g_key_file_set_string (index, target, "Type", "Fixed");
              if (context)
                g_key_file_set_string (index, target, "Context", context);
              g_key_file_set_boolean (index, target, "X-Sit-Prerendered", TRUE);
              total += count;
            }

          g_free (target);
        }

      g_free (leaf);
      g_free (context);
    }

  g_ptr_array_add (kept, NULL);
  g_key_file_set_string_list (index, "Icon Theme", "Directories",
                              (const char * const *) kept->pdata, kept->len - 1);

  if (!g_key_file_save_to_file (index, index_path, &error))
    {
      g_printerr ("%s: %s\n", index_path, error->message);
      g_error_free (error);
      total = -1;
    }

  g_ptr_array_unref (targets);
  g_ptr_array_unref (kept);
  g_strfreev (dirs);
  g_key_file_free (index);
  g_free (index_path);

  return total;
}

int
main (int argc, char **argv)
{
  GOptionContext *context;
  GError *error = NULL;
  int *sizes = default_sizes;
  int n_sizes = G_N_ELEMENTS (default_sizes);
  int status = 0;

  setlocale (LC_ALL, "");
  g_set_prgname ("sit-render-theme-icons");

  context = g_option_context_new ("THEME…");
  g_option_context_set_summary (context, _("Render the color SVG icons of icon themes to PNG at fixed sizes, for toolkits without a vector icon cache"));
  g_option_context_add_main_entries (context, entries, NULL);
  if (!g_option_context_parse (context, &argc, &argv, &error))
    {
      g_printerr ("%s\n", error->message);
      return 1;
    }
  g_option_context_free (context);

  if (argc < 2)
    {
      g_printerr (_("No icon theme given\n"));
      return 1;
    }

  if (size_args)
    {
      n_sizes = g_strv_length (size_args);
      sizes = g_new (int, n_sizes);
      for (int i = 0; i < n_sizes; i++)
        {
          sizes[i] = atoi (size_args[i]);
          if (sizes[i] <= 0)
            {
              g_printerr (_("Bad size %s\n"), size_args[i]);
              return 1;
            }
        }
    }

  for (int i = 1; i < argc; i++)
    {
      int count = render_theme (argv[i], sizes, n_sizes);
      if (count < 0)
        status = 1;
      else if (!quiet)
        g_print ("%s: %d icons\n", argv[i], count);
    }

  return status;
}
