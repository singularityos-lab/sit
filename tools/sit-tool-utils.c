/*  Copyright 2024 Red Hat, Inc.
 *
 * SIT is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * SIT is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with SIT; see the file COPYING.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#include "config.h"

#include "sit-tool-utils.h"

#include <sit/sit.h>
#include <glib/gi18n-lib.h>
#ifdef SIT_WINDOWING_BROADWAY
#include <sit/render/broadway/sitbroadwayrenderer.h>
#endif

static void
deserialize_error_func (const SitParseLocation *start,
                        const SitParseLocation *end,
                        const GError           *error,
                        gpointer                user_data)
{
  GString *string = g_string_new ("<data>");

  g_string_append_printf (string, ":%zu:%zu",
                          start->lines + 1, start->line_chars + 1);
  if (start->lines != end->lines || start->line_chars != end->line_chars)
    {
      g_string_append (string, "-");
      if (start->lines != end->lines)
        g_string_append_printf (string, "%zu:", end->lines + 1);
      g_string_append_printf (string, "%zu", end->line_chars + 1);
    }

  g_printerr (_("Error at %s: %s\n"), string->str, error->message);

  g_string_free (string, TRUE);
}

SitRenderNode *
load_node_file (const char *filename)
{
  GFile *file;
  GBytes *bytes;
  GError *error = NULL;

  file = g_file_new_for_commandline_arg (filename);
  bytes = g_file_load_bytes (file, NULL, NULL, &error);
  g_object_unref (file);

  if (bytes == NULL)
    {
      g_printerr (_("Failed to load node file: %s\n"), error->message);
      g_clear_error (&error);
      exit (1);
    }

  return sit_render_node_deserialize (bytes, deserialize_error_func, NULL);
}

SitTexture *
load_image_file (const char *filename)
{
  GError *error = NULL;
  SitTexture *texture;

  if (g_str_has_suffix (filename, ".node"))
    {
      SitRenderNode *node;

      node = load_node_file (filename);
      if (sit_render_node_get_node_type (node) != SIT_TEXTURE_NODE)
        {
          g_printerr (_("%s is not a texture node\n"), filename);
          exit (1);
        }

      texture = g_object_ref (sit_texture_node_get_texture (node));
      sit_render_node_unref (node);

      return texture;
    }

  texture = sit_texture_new_from_filename (filename, &error);
  if (!texture)
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      exit (1);
    }

  return texture;
}

gboolean
find_format_by_name (const char      *name,
                     SitMemoryFormat *format)
{
  GEnumClass *class;
  GEnumValue *value;

  class = g_type_class_ref (SIT_TYPE_MEMORY_FORMAT);

  value = g_enum_get_value_by_nick (class, name);
  if (value)
    *format = value->value;

  g_type_class_unref (class);

  return value != NULL;
}

char **
get_format_names (void)
{
  GEnumClass *class;
  GStrvBuilder *builder;
  char **res;

  builder = g_strv_builder_new ();
  class = g_type_class_ref (SIT_TYPE_MEMORY_FORMAT);

  for (int i = 0; i < class->n_values; i++)
    {
      if (class->values[i].value == SIT_MEMORY_N_FORMATS)
        continue;
      g_strv_builder_add (builder, class->values[i].value_nick);
    }

  g_type_class_unref (class);

  res = g_strv_builder_end (builder);

  g_strv_builder_unref (builder);

  return res;
}

SitColorState *
find_color_state_by_name (const char *name)
{
  SitCicpParams *params = NULL;
  SitColorState *color_state = NULL;
  GError *error = NULL;

  if (g_strcmp0 (name, "srgb") == 0)
    color_state = sit_color_state_get_srgb ();
  else if (g_strcmp0 (name, "srgb-linear") == 0)
    color_state = sit_color_state_get_srgb_linear ();
  else if (g_strcmp0 (name, "rec2100-pq") == 0)
    color_state = sit_color_state_get_rec2100_pq ();
  else if (g_strcmp0 (name, "rec2100-linear") == 0)
    color_state = sit_color_state_get_rec2100_linear ();
  else if (g_strcmp0 (name, "display-p3") == 0)
    {
      params = sit_cicp_params_new ();

      sit_cicp_params_set_color_primaries (params, 12);
      sit_cicp_params_set_transfer_function (params, 13);
      sit_cicp_params_set_matrix_coefficients (params, 0);
      sit_cicp_params_set_range (params, SIT_CICP_RANGE_FULL);

      color_state = sit_cicp_params_build_color_state (params, &error);
    }
  else if (g_strcmp0 (name, "rec2020") == 0)
    {
      params = sit_cicp_params_new ();

      sit_cicp_params_set_color_primaries (params, 9);
      sit_cicp_params_set_transfer_function (params, 1);
      sit_cicp_params_set_matrix_coefficients (params, 0);
      sit_cicp_params_set_range (params, SIT_CICP_RANGE_FULL);

      color_state = sit_cicp_params_build_color_state (params, &error);
    }
  else if (g_strcmp0 (name, "rec2100-hlg") == 0)
    {
      params = sit_cicp_params_new ();

      sit_cicp_params_set_color_primaries (params, 9);
      sit_cicp_params_set_transfer_function (params, 18);
      sit_cicp_params_set_matrix_coefficients (params, 0);
      sit_cicp_params_set_range (params, SIT_CICP_RANGE_FULL);

      color_state = sit_cicp_params_build_color_state (params, &error);
    }
  else if (g_strcmp0 (name, "yuv") == 0 ||
           g_strcmp0 (name, "bt601") == 0)
    {
      params = sit_cicp_params_new ();

      sit_cicp_params_set_color_primaries (params, 1);
      sit_cicp_params_set_transfer_function (params, 13);
      sit_cicp_params_set_matrix_coefficients (params, 6);
      sit_cicp_params_set_range (params, SIT_CICP_RANGE_NARROW);

      color_state = sit_cicp_params_build_color_state (params, &error);
    }
  else if (g_strcmp0 (name, "bt709") == 0)
    {
      params = sit_cicp_params_new ();

      sit_cicp_params_set_color_primaries (params, 1);
      sit_cicp_params_set_transfer_function (params, 1);
      sit_cicp_params_set_matrix_coefficients (params, 6);
      sit_cicp_params_set_range (params, SIT_CICP_RANGE_NARROW);

      color_state = sit_cicp_params_build_color_state (params, &error);
    }

  if (error)
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      exit (1);
    }

  g_clear_object (&params);

  return color_state;
}

char **
get_color_state_names (void)
{
  static const char *names[] = {
    "default",
    "srgb", "srgb-linear", "display-p3", "rec2020",
    "rec2100-pq", "rec2100-linear", "rec2100-hlg",
    "yuv", "bt601", "bt709",
    NULL,
  };

  return g_strdupv ((char **) names);
}

char *
get_color_state_cicp (SitColorState *color_state)
{
  SitCicpParams *params;
  char *str = NULL;

  params = sit_color_state_create_cicp_params (color_state);

  if (params)
    {
      str = g_strdup_printf ("%u/%u/%u/%u",
                              sit_cicp_params_get_color_primaries (params),
                              sit_cicp_params_get_transfer_function (params),
                              sit_cicp_params_get_matrix_coefficients (params),
                              sit_cicp_params_get_range (params));
      g_object_unref (params);
    }

  return str;
}

char *
get_color_state_name (SitColorState *color_state)
{
  char **names;
  char *name = NULL;

  names = get_color_state_names ();

  for (int i = 0; names[i]; i++)
    {
      SitColorState *cs = find_color_state_by_name (names[i]);
      if (sit_color_state_equal (cs, color_state))
        {
          name = g_strdup (names[i]);
          break;
        }
    }

  g_strfreev (names);

  return name;
}

SitColorState *
parse_cicp_tuple (const char  *cicp_tuple,
                  GError     **error)
{
  char **tokens;
  guint64 num[4];
  SitCicpParams *params;
  SitColorState *color_state;

  tokens = g_strsplit (cicp_tuple, "/", 0);

  if (g_strv_length (tokens) != 4 ||
      !g_ascii_string_to_unsigned (tokens[0], 10, 0, 255, &num[0], NULL) ||
      !g_ascii_string_to_unsigned (tokens[1], 10, 0, 255, &num[1], NULL) ||
      !g_ascii_string_to_unsigned (tokens[2], 10, 0, 255, &num[2], NULL) ||
      !g_ascii_string_to_unsigned (tokens[3], 10, 0, 255, &num[3], NULL))
    {
      g_strfreev (tokens);
      g_set_error (error,
                   G_IO_ERROR, G_IO_ERROR_FAILED,
                   _("cicp must be 4 numbers, separated by /\n"));
      return NULL;
    }

  g_strfreev (tokens);

  params = sit_cicp_params_new ();

  sit_cicp_params_set_color_primaries (params, (guint) num[0]);
  sit_cicp_params_set_transfer_function (params, (guint) num[1]);
  sit_cicp_params_set_matrix_coefficients (params, (guint) num[2]);
  sit_cicp_params_set_range (params, num[3] == 0 ? SIT_CICP_RANGE_NARROW : SIT_CICP_RANGE_FULL);
  color_state = sit_cicp_params_build_color_state (params, error);

  g_object_unref (params);

  return color_state;
}

/* keep in sync with sit/render/sitrenderer.c */
static SitRenderer *
get_renderer_for_name (const char *renderer_name)
{
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  if (renderer_name == NULL)
    return NULL;
#ifdef SIT_WINDOWING_BROADWAY
  else if (g_ascii_strcasecmp (renderer_name, "broadway") == 0)
    return sit_broadway_renderer_new ();
#endif
  else if (g_ascii_strcasecmp (renderer_name, "cairo") == 0)
    return sit_cairo_renderer_new ();
  else if (g_ascii_strcasecmp (renderer_name, "gl") == 0)
    return sit_gl_renderer_new ();
#ifdef SIT_RENDERING_VULKAN
  else if (g_ascii_strcasecmp (renderer_name, "vulkan") == 0)
    return sit_vulkan_renderer_new ();
#endif
  else
    return NULL;
G_GNUC_END_IGNORE_DEPRECATIONS
}

static const char **
get_renderer_names (void)
{
  static const char *names[] = {
#ifdef SIT_WINDOWING_BROADWAY
    "broadway",
#endif
    "cairo",
    "gl",
#ifdef SIT_RENDERING_VULKAN
    "vulkan",
#endif
    NULL
  };

  return names;
}

SitRenderer *
create_renderer (const char *name, GError **error)
{
  SitRenderer *renderer;

  if (name == NULL || g_str_equal (name, "default"))
    {
      /* awwwwwkward - there should be code to get the
       * default renderer without a surface */
      static SitSurface *window = NULL;

      if (window == NULL)
        window = sit_surface_new_toplevel (sit_display_get_default ());
      return sit_renderer_new_for_surface (window);
    }

  renderer = get_renderer_for_name (name);

  if (renderer == NULL)
    {
      char **names;
      char *suggestion;

      names = (char **) get_renderer_names ();
      suggestion = g_strjoinv ("\n  ", names);

      g_set_error (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                   "No renderer named \"%s\"\nPossible values:\n  %s", name, suggestion);
      return NULL;
    }

  if (!sit_renderer_realize_for_display (renderer, sit_display_get_default (), error))
    {
      g_object_unref (renderer);
      return NULL;
    }

  return renderer;
}

const char *
get_node_name (SitRenderNodeType type)
{
  GEnumClass *class;
  GEnumValue *value;
  const char *name;
  static char buf[80];

  class = g_type_class_get (SIT_TYPE_RENDER_NODE_TYPE);
  value = g_enum_get_value (class, type);
  name = value->value_nick;

  if (g_str_has_suffix (name, "-node"))
    {
      unsigned int i;

      for (i = 0; i < MIN (strlen (name) - strlen ("-node"), sizeof (buf) - 1); i++)
        buf[i] = name[i];
      buf[i] = '\0';

      return buf;
    }

  return name;
}
