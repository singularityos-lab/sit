/* Copyright (C) 2016 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sit/render/loaders/svg/sitsvgsymbolicprivate.h"

#include "sit/render/sitrendersnapshotprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sit/render/sitrenderdebugprivate.h"
#include "sit/display/sitdisplaydebugprivate.h"

/* {{{ Render node API */

typedef struct
{
  double width, height;
  SitSnapshot *snapshot;
  gboolean only_fg;
  gboolean has_strokes;
  gboolean has_clip;
  guint n_paths;
} ParserData;

static void
set_attribute_error (GError     **error,
                     const char  *name,
                     const char  *value)
{
  g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
               "Could not handle %s attribute: %s", name, value);
}

static void
set_missing_attribute_error (GError     **error,
                             const char  *name)
{
  g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
               "Missing attribute: %s", name);
}

static gboolean
markup_filter_attributes (const char *element_name,
                          const char **attribute_names,
                          const char **attribute_values,
                          GError     **error,
                          const char  *name,
                          ...)
{
  va_list ap;
  guint64 filtered = 0;

  va_start (ap, name);
  while (name)
    {
      const char **ptr;

      ptr = va_arg (ap, const char **);

      if (ptr)
        *ptr = NULL;

      /* Ignoring a whole namespace */
      if (g_str_has_suffix (name, ":*"))
        {
          GPatternSpec *spec = g_pattern_spec_new (name);

          for (int i = 0; attribute_names[i]; i++)
            {
              if (filtered & (1ull << i))
                continue;

              if (g_pattern_spec_match_string (spec, attribute_names[i]))
                {
                  filtered |= 1ull << i;
                  continue;
                }
            }

          g_pattern_spec_free (spec);
        }

      for (int i = 0; attribute_names[i]; i++)
        {
          if (filtered & (1ull << i))
            continue;

          if (strcmp (attribute_names[i], name) == 0)
            {
              if (ptr)
                *ptr = attribute_values[i];
              filtered |= 1ull << i;
              break;
            }
        }

      name = va_arg (ap, const char *);
    }

  va_end (ap);

  for (guint i = 0; attribute_names[i]; i++)
    {
      if ((filtered & (1ull << i)) == 0)
        {
          g_set_error (error, G_MARKUP_ERROR,
                       G_MARKUP_ERROR_UNKNOWN_ATTRIBUTE,
                       "attribute '%s' is invalid for element '%s'",
                       attribute_names[i], element_name);
          return FALSE;
        }
    }

  return TRUE;
}

static SitPath *
circle_path_new (float cx,
                 float cy,
                 float radius)
{
  SitPathBuilder *builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, &GRAPHENE_POINT_INIT (cx, cy), radius);
  return sit_path_builder_free_to_path (builder);
}

static SitPath *
rect_path_new (float x,
               float y,
               float width,
               float height,
               float rx,
               float ry)
{
  SitPathBuilder *builder = sit_path_builder_new ();
  if (rx == 0 && ry == 0)
    sit_path_builder_add_rect (builder, &GRAPHENE_RECT_INIT (x, y, width, height));
  else
    sit_path_builder_add_rounded_rect (builder,
                                       &(SitRoundedRect) { .bounds = GRAPHENE_RECT_INIT (x, y, width, height),
                                                           .corner = {
                                                             GRAPHENE_SIZE_INIT (rx, ry),
                                                             GRAPHENE_SIZE_INIT (rx, ry),
                                                             GRAPHENE_SIZE_INIT (rx, ry),
                                                             GRAPHENE_SIZE_INIT (rx, ry)
                                                           }
                                                         });
  return sit_path_builder_free_to_path (builder);
}

static void
start_element_cb (GMarkupParseContext  *context,
                  const gchar          *element_name,
                  const gchar         **attribute_names,
                  const gchar         **attribute_values,
                  gpointer              user_data,
                  GError              **error)
{
  ParserData *data = user_data;
  const char *path_attr = NULL;
  const char *fill_rule_attr = NULL;
  const char *fill_opacity_attr = NULL;
  const char *stroke_width_attr = NULL;
  const char *stroke_opacity_attr = NULL;
  const char *stroke_linecap_attr = NULL;
  const char *stroke_linejoin_attr = NULL;
  const char *stroke_miterlimit_attr = NULL;
  const char *stroke_dasharray_attr = NULL;
  const char *stroke_dashoffset_attr = NULL;
  const char *opacity_attr = NULL;
  const char *class_attr = NULL;
  const char *visibility_attr = NULL;
  const char *viewbox_attr = NULL;
  SitPath *path = NULL;
  SitStroke *stroke = NULL;
  SitFillRule fill_rule;
  double opacity;
  double fill_opacity;
  double stroke_opacity;
  SitRGBA fill_color;
  SitRGBA stroke_color;
  char *end;
  gboolean do_fill = FALSE;
  gboolean do_stroke = FALSE;
  gboolean visibility = TRUE;

  if (strcmp (element_name, "svg") == 0)
    {
      const char *width_attr = NULL;
      const char *height_attr = NULL;

      markup_filter_attributes (element_name,
                                attribute_names,
                                attribute_values,
                                NULL,
                                "width", &width_attr,
                                "height", &height_attr,
                                "viewBox", &viewbox_attr,
                                NULL);

      if (width_attr == NULL)
        {
          set_missing_attribute_error (error, "width");
          return;
        }

      data->width = g_ascii_strtod (width_attr, &end);
      if (end && *end != '\0' && strcmp (end, "px") != 0)
        {
          set_attribute_error (error, "width", width_attr);
          return;
        }

      if (height_attr == NULL)
        {
          set_missing_attribute_error (error, "height");
          return;
        }

      data->height = g_ascii_strtod (height_attr, &end);
      if (end && *end != '\0' && strcmp (end, "px") != 0)
        {
          set_attribute_error (error, "height", height_attr);
          return;
        }

      if (viewbox_attr)
        {
          GStrv strv;

          strv = g_strsplit (viewbox_attr, " ", 0);
          if (g_strv_length (strv) == 4)
            {
              double d[4];
              char *endp[4];

              for (unsigned int i = 0; i < 4; i++)
                d[i] = g_ascii_strtod (strv[i], &endp[i]);

              if (d[0] != 0 || d[1] != 0 ||
                  d[2] != data->width ||
                  d[3] != data->height ||
                 (endp[0] && *(endp[0])) ||
                 (endp[1] && *(endp[1])) ||
                 (endp[2] && *(endp[2])) ||
                 (endp[3] && *(endp[3])))
                {
                  g_strfreev (strv);
                  set_attribute_error (error, "viewBox", viewbox_attr);
                  return;
                }

              g_strfreev (strv);
            }
        }

      sit_snapshot_push_clip (data->snapshot, &GRAPHENE_RECT_INIT (0, 0, data->width, data->height));
      data->has_clip = TRUE;

      /* Done */
      return;
    }
  else if (strcmp (element_name, "g") == 0 ||
           strcmp (element_name, "defs") == 0 ||
           strcmp (element_name, "style") == 0 ||
           g_str_has_prefix (element_name, "sodipodi:") ||
           g_str_has_prefix (element_name, "inkscape:") ||
           strcmp (element_name, "metadata") == 0 ||
           g_str_has_prefix (element_name, "rdf:") ||
           g_str_has_prefix (element_name, "cc:") ||
           g_str_has_prefix (element_name, "dc:"))
    {
      if (SIT_RENDER_NOTE_ENABLED (ICONTHEME))
        sit_debug_message ("Ignoring element in symbolic icon: <%s>", element_name);
      return;
    }
  else if (strcmp (element_name, "circle") == 0)
    {
      const char *cx_attr = NULL;
      const char *cy_attr = NULL;
      const char *r_attr = NULL;
      float cx = 0;
      float cy = 0;
      float r = 0;

      markup_filter_attributes (element_name,
                                attribute_names,
                                attribute_values,
                                NULL,
                                "cx", &cx_attr,
                                "cy", &cy_attr,
                                "r", &r_attr,
                                NULL);

      if (cx_attr)
        {
          cx = g_ascii_strtod (cx_attr, &end);
          if (end && *end != '\0')
            {
              set_attribute_error (error, "cx", cx_attr);
              return;
            }
        }

      if (cy_attr)
        {
          cy = g_ascii_strtod (cy_attr, &end);
          if (end && *end != '\0')
            {
              set_attribute_error (error, "cy", cy_attr);
              return;
            }
        }

      if (r_attr)
        {
          r = g_ascii_strtod (r_attr, &end);
          if ((end && *end != '\0') || r < 0)
            {
              set_attribute_error (error, "r", r_attr);
              return;
            }
        }

      if (r == 0)
        return;  /* nothing to do */

      path = circle_path_new (cx, cy, r);
    }
  else if (strcmp (element_name, "rect") == 0)
    {
      const char *x_attr = NULL;
      const char *y_attr = NULL;
      const char *width_attr = NULL;
      const char *height_attr = NULL;
      const char *rx_attr = NULL;
      const char *ry_attr = NULL;
      float x = 0;
      float y = 0;
      float width = 0;
      float height = 0;
      float rx = 0;
      float ry = 0;

      markup_filter_attributes (element_name,
                                attribute_names,
                                attribute_values,
                                NULL,
                                "x", &x_attr,
                                "y", &y_attr,
                                "width", &width_attr,
                                "height", &height_attr,
                                "rx", &rx_attr,
                                "ry", &ry_attr,
                                NULL);

      if (x_attr)
        {
          x = g_ascii_strtod (x_attr, &end);
          if (end && *end != '\0')
            {
              set_attribute_error (error, "x", x_attr);
              return;
            }
        }

      if (y_attr)
        {
          y = g_ascii_strtod (y_attr, &end);
          if (end && *end != '\0')
            {
              set_attribute_error (error, "y", y_attr);
              return;
            }
        }

      width = g_ascii_strtod (width_attr, &end);
      if ((end && *end != '\0') || width < 0)
        {
          set_attribute_error (error, "width", width_attr);
          return;
        }

      height = g_ascii_strtod (height_attr, &end);
      if ((end && *end != '\0') || height < 0)
        {
          set_attribute_error (error, "height", height_attr);
          return;
        }

      if (width == 0 || height == 0)
        return;  /* nothing to do */

      if (rx_attr)
        {
          rx = g_ascii_strtod (rx_attr, &end);
          if ((end && *end != '\0') || rx < 0)
            {
              set_attribute_error (error, "rx", rx_attr);
              return;
            }
        }

      if (ry_attr)
        {
          ry = g_ascii_strtod (ry_attr, &end);
          if ((end && *end != '\0') || ry < 0)
            {
              set_attribute_error (error, "ry", ry_attr);
              return;
            }
        }

      if (!rx_attr && ry_attr)
        rx = ry;
      else if (rx_attr && !ry_attr)
        ry = rx;

      path = rect_path_new (x, y, width, height, rx, ry);
    }
  else if (strcmp (element_name, "path") == 0)
    {
      markup_filter_attributes (element_name,
                                attribute_names,
                                attribute_values,
                                NULL,
                                "d", &path_attr,
                                NULL);

      if (!path_attr)
        {
          set_missing_attribute_error (error, "d");
          return;
        }

      path = sit_path_parse (path_attr);
      if (!path)
        {
          set_attribute_error (error, "d", path_attr);
          return;
        }
    }
  else
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                   "Unhandled element: %s", element_name);
      return;
    }

  g_assert (path != NULL);

  if (!markup_filter_attributes (element_name,
                                 attribute_names,
                                 attribute_values,
                                 error,
                                 "class", &class_attr,
                                 "opacity", &opacity_attr,
                                 "visibility", &visibility_attr,
                                 "fill-rule", &fill_rule_attr,
                                 "fill-opacity", &fill_opacity_attr,
                                 "stroke-width", &stroke_width_attr,
                                 "stroke-opacity", &stroke_opacity_attr,
                                 "stroke-linecap", &stroke_linecap_attr,
                                 "stroke-linejoin", &stroke_linejoin_attr,
                                 "stroke-miterlimit", &stroke_miterlimit_attr,
                                 "stroke-dasharray", &stroke_dasharray_attr,
                                 "stroke-dashoffset", &stroke_dashoffset_attr,
                                 "fill", NULL,
                                 "stroke", NULL,
                                 "style", NULL,
                                 "id", NULL,
                                 "color", NULL,
                                 "overflow", NULL,
                                 "d", NULL,
                                 "x", NULL,
                                 "y", NULL,
                                 "width", NULL,
                                 "height", NULL,
                                 "rx", NULL,
                                 "ry", NULL,
                                 "cx", NULL,
                                 "cy", NULL,
                                 "r", NULL,
                                 "gpa:*", NULL, /* Ignore sit namespace attrs */
                                 NULL))
    goto cleanup;

  fill_opacity = 1;
  if (fill_opacity_attr)
    {
      fill_opacity = g_ascii_strtod (fill_opacity_attr, &end);
      if (end && *end != '\0')
        {
          set_attribute_error (error, "fill-opacity", fill_opacity_attr);
          goto cleanup;
        }
      fill_opacity = CLAMP (fill_opacity, 0, 1);
    }

  stroke_opacity = 1;
  if (stroke_opacity_attr)
    {
      stroke_opacity = g_ascii_strtod (stroke_opacity_attr, &end);
      if (end && *end != '\0')
        {
          set_attribute_error (error, "stroke-opacity", stroke_opacity_attr);
          goto cleanup;
        }
      stroke_opacity = CLAMP (stroke_opacity, 0, 1);
    }

  if (!class_attr)
    {
      fill_color = (SitRGBA) { 0, 0, 0, fill_opacity };
      do_fill = TRUE;
      do_stroke = FALSE;
    }
  else
    {
      const char * const *classes;

      classes = (const char * const *) g_strsplit (class_attr, " ", 0);

      if (g_strv_contains (classes, "transparent-fill"))
        {
          do_fill = FALSE;
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "foreground-fill"))
        {
          do_fill = TRUE;
          fill_color = (SitRGBA) { 0, 0, 0, fill_opacity };
        }
      else if (g_strv_contains (classes, "success") ||
               g_strv_contains (classes, "success-fill"))
        {
          do_fill = TRUE;
          fill_color = (SitRGBA) { 1, 0, 0, fill_opacity };
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "warning") ||
               g_strv_contains (classes, "warning-fill"))
        {
          do_fill = TRUE;
          fill_color = (SitRGBA) { 0, 1, 0, 1 };
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "error") ||
               g_strv_contains (classes, "error-fill"))
        {
          do_fill = TRUE;
          fill_color = (SitRGBA) { 0, 0, 1, fill_opacity };
          data->only_fg = FALSE;
        }
      else
        {
          do_fill = TRUE;
          fill_color = (SitRGBA) { 0, 0, 0, fill_opacity };
        }

      if (g_strv_contains (classes, "success-stroke"))
        {
          do_stroke = TRUE;
          stroke_color = (SitRGBA) { 1, 0, 0, stroke_opacity };
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "warning-stroke"))
        {
          do_stroke = TRUE;
          stroke_color = (SitRGBA) { 0, 1, 0, stroke_opacity };
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "error-stroke"))
        {
          do_stroke = TRUE;
          stroke_color = (SitRGBA) { 0, 0, 1, stroke_opacity };
          data->only_fg = FALSE;
        }
      else if (g_strv_contains (classes, "foreground-stroke"))
        {
          do_stroke = TRUE;
          stroke_color = (SitRGBA) { 0, 0, 0, stroke_opacity };
        }
      else
        {
          do_stroke = FALSE;
        }

      g_strfreev ((char **) classes);
    }

  opacity = 1;
  if (opacity_attr)
    {
      opacity = g_ascii_strtod (opacity_attr, &end);
      if (end && *end != '\0')
        {
          set_attribute_error (error, "opacity", opacity_attr);
          goto cleanup;
        }
    }

  visibility = TRUE;
  if (visibility_attr)
    {
      if (strcmp (visibility_attr, "hidden") == 0)
        visibility = FALSE;
    }

  if (fill_rule_attr && strcmp (fill_rule_attr, "evenodd") == 0)
    fill_rule = SIT_FILL_RULE_EVEN_ODD;
  else
    fill_rule = SIT_FILL_RULE_WINDING;

  stroke = sit_stroke_new (2);
  sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_ROUND);
  sit_stroke_set_line_join (stroke, SIT_LINE_JOIN_ROUND);

  if (stroke_width_attr)
    {
      double w = g_ascii_strtod (stroke_width_attr, &end);
      if (end && *end != '\0')
        {
          set_attribute_error (error, "stroke-width", stroke_width_attr);
          goto cleanup;
        }

      sit_stroke_set_line_width (stroke, w);
    }

  if (stroke_linecap_attr)
    {
      if (strcmp (stroke_linecap_attr, "butt") == 0)
        sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_BUTT);
      else if (strcmp (stroke_linecap_attr, "round") == 0)
        sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_ROUND);
      else if (strcmp (stroke_linecap_attr, "square") == 0)
        sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_SQUARE);
      else
        {
          set_attribute_error (error, "stroke-linecap", stroke_linecap_attr);
          goto cleanup;
        }
    }

  if (stroke_linejoin_attr)
    {
      if (strcmp (stroke_linejoin_attr, "miter") == 0)
        sit_stroke_set_line_join (stroke, SIT_LINE_JOIN_MITER);
      else if (strcmp (stroke_linejoin_attr, "round") == 0)
        sit_stroke_set_line_join (stroke, SIT_LINE_JOIN_ROUND);
      else if (strcmp (stroke_linejoin_attr, "bevel") == 0)
        sit_stroke_set_line_join (stroke, SIT_LINE_JOIN_BEVEL);
      else
        {
          set_attribute_error (error, "stroke-linejoin", stroke_linejoin_attr);
          goto cleanup;
        }
    }

  if (stroke_miterlimit_attr)
    {
      double ml = g_ascii_strtod (stroke_miterlimit_attr, &end);
      if ((end && *end != '\0') || ml < 1)
        {
          set_attribute_error (error, "stroke-miterlimit", stroke_miterlimit_attr);
          goto cleanup;
        }

      sit_stroke_set_miter_limit (stroke, ml);
    }

  if (stroke_dasharray_attr &&
      strcmp (stroke_dasharray_attr, "none") != 0)
    {
      char **str;
      gsize n_dash;

      str = g_strsplit_set (stroke_dasharray_attr, ", ", 0);

      n_dash = g_strv_length (str);
      if (n_dash > 0)
        {
          float *dash = g_newa (float, n_dash);

          for (int i = 0; i < n_dash; i++)
            {
              dash[i] = g_ascii_strtod (str[i], &end);
              if (end && *end != '\0')
                {
                  set_attribute_error (error, "stroke-dasharray", stroke_dasharray_attr);
                  g_strfreev (str);
                  goto cleanup;
                }
            }

          sit_stroke_set_dash (stroke, dash, n_dash);
        }

      g_strfreev (str);
    }

  if (stroke_dashoffset_attr)
    {
      double offset = g_ascii_strtod (stroke_dashoffset_attr, &end);
      if (end && *end != '\0')
        {
          set_attribute_error (error, "stroke-dashoffset", stroke_dashoffset_attr);
          goto cleanup;
        }

      sit_stroke_set_dash_offset (stroke, offset);
    }

  if (visibility)
    {
      if (opacity != 1)
        sit_snapshot_push_opacity (data->snapshot, opacity);

      if (do_fill)
        {
          data->n_paths++;
          sit_snapshot_append_fill (data->snapshot, path, fill_rule, &fill_color);
        }

      if (do_stroke)
        {
          data->n_paths++;
          data->has_strokes = TRUE;
          sit_snapshot_append_stroke (data->snapshot, path, stroke, &stroke_color);
        }

      if (opacity != 1)
        sit_snapshot_pop (data->snapshot);
    }

cleanup:
  g_clear_pointer (&path, sit_path_unref);
  g_clear_pointer (&stroke, sit_stroke_free);
}

static void
end_element_cb (GMarkupParseContext *context,
                const gchar         *element_name,
                gpointer             user_data,
                GError             **error)
{
  ParserData *data = user_data;

  if (strcmp (element_name, "svg") == 0)
    {
      if (data->has_clip)
        {
          sit_snapshot_pop (data->snapshot);
          data->has_clip = FALSE;
        }
    }
}

static SitRenderNode *
sit_render_node_new_from_bytes_symbolic (GBytes    *bytes,
                                         gboolean  *only_fg,
                                         gboolean  *single_path,
                                         gboolean  *has_strokes,
                                         double    *width,
                                         double    *height,
                                         GError   **error)
{
  GMarkupParseContext *context;
  GMarkupParser parser = {
    start_element_cb,
    end_element_cb,
    NULL,
    NULL,
    NULL,
  };
  ParserData data;
  const char *text;
  gsize len;

  data.width = data.height = 0;
  data.only_fg = TRUE;
  data.has_strokes = FALSE;
  data.snapshot = sit_snapshot_new ();
  data.has_clip = FALSE;
  data.n_paths = 0;

  text = g_bytes_get_data (bytes, &len);

  context = g_markup_parse_context_new (&parser, G_MARKUP_PREFIX_ERROR_POSITION, &data, NULL);
  if (!g_markup_parse_context_parse (context, text, len, error))
    {
      SitRenderNode *node;

      g_markup_parse_context_free (context);

      if (data.has_clip)
        sit_snapshot_pop (data.snapshot);

      node = sit_snapshot_free_to_node (data.snapshot);
      g_clear_pointer (&node, sit_render_node_unref);

      return NULL;
    }

  g_markup_parse_context_free (context);

  if (only_fg)
    *only_fg = data.only_fg;

  if (single_path)
    *single_path = data.n_paths == 1;

  if (has_strokes)
    *has_strokes = data.has_strokes;

  *width = data.width;
  *height = data.height;

  return sit_snapshot_free_to_node (data.snapshot);
}

SitRenderNode *
sit_render_node_new_from_resource_symbolic (const char *path,
                                            gboolean   *only_fg,
                                            gboolean   *single_path,
                                            gboolean   *has_strokes,
                                            double     *width,
                                            double     *height)
{
  GBytes *bytes;
  SitRenderNode *node;
  GError *error = NULL;

  if (!sit_has_feature (SIT_FEATURE_ICON_NODES))
    return NULL;

  bytes = g_resources_lookup_data (path, 0, NULL);
  if (!bytes)
    return NULL;

  node = sit_render_node_new_from_bytes_symbolic (bytes, only_fg, single_path, has_strokes, width, height, &error);
  g_bytes_unref (bytes);
  if (error)
    {
      if (SIT_RENDER_NOTE_ENABLED (ICONTHEME))
        sit_debug_message ("Failed to convert resource %s to node: %s", path, error->message);
      g_error_free (error);
    }

  return node;
}

SitRenderNode *
sit_render_node_new_from_filename_symbolic (const char *filename,
                                            gboolean   *only_fg,
                                            gboolean   *single_path,
                                            gboolean   *has_strokes,
                                            double     *width,
                                            double     *height)
{
  char *text;
  gsize len;
  GBytes *bytes;
  SitRenderNode *node;
  GError *error = NULL;

  if (!sit_has_feature (SIT_FEATURE_ICON_NODES))
    return NULL;

  if (!g_file_get_contents (filename, &text, &len, NULL))
    return NULL;

  bytes = g_bytes_new_take (text, len);
  node = sit_render_node_new_from_bytes_symbolic (bytes, only_fg, single_path, has_strokes, width, height, &error);
  g_bytes_unref (bytes);
  if (error)
    {
      if (SIT_RENDER_NOTE_ENABLED (ICONTHEME))
        sit_debug_message ("Failed to convert file %s to node: %s", filename, error->message);
      g_error_free (error);
    }

  return node;
}

/* }}} */
/* {{{ Render node recoloring */

static SitStroke *
apply_weight (const SitStroke *orig,
              float            weight)
{
  SitStroke *stroke = sit_stroke_copy (orig);
  float min_width, width, max_width;

  width = sit_stroke_get_line_width (orig);
  min_width = width * 0.25;
  max_width = width * 1.5;

  if (weight < 1.f)
    {
      g_assert_not_reached ();
    }
  else if (weight < 400.f)
    {
      float f = (400.f - weight) / (400.f - 1.f);
      width = min_width * f + width * (1.f - f);
    }
  else if (weight == 400.f)
    {
      /* nothing to do */
    }
  else if (weight <= 1000.f)
    {
      float f = (weight - 400.f) / (1000.f - 400.f);
      width = max_width * f + width * (1.f - f);
    }
  else
    {
      g_assert_not_reached ();
    }

  sit_stroke_set_line_width (stroke, width);

  return stroke;
}

static gboolean
restroke_node (SitRenderNode *node,
               float          weight,
               SitSnapshot   *snapshot)
{
  switch ((int) sit_render_node_get_node_type (node))
    {
    case SIT_CONTAINER_NODE:
      for (guint i = 0; i < sit_container_node_get_n_children (node); i++)
        if (!restroke_node (sit_container_node_get_child (node, i), weight, snapshot))
          return FALSE;
      return TRUE;

    case SIT_TRANSFORM_NODE:
      {
        gboolean ret;

        sit_snapshot_save (snapshot);
        sit_snapshot_transform (snapshot, sit_transform_node_get_transform (node));
        ret = restroke_node (sit_transform_node_get_child (node), weight, snapshot);
        sit_snapshot_restore (snapshot);

        return ret;
      }

    case SIT_CLIP_NODE:
      {
        gboolean ret;

        sit_snapshot_push_clip (snapshot, sit_clip_node_get_clip (node));
        ret = restroke_node (sit_clip_node_get_child (node), weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_OPACITY_NODE:
      {
        gboolean ret;

        sit_snapshot_push_opacity (snapshot, sit_opacity_node_get_opacity (node));
        ret = restroke_node (sit_opacity_node_get_child (node), weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_FILL_NODE:
      {
        gboolean ret;

        sit_snapshot_push_fill (snapshot,
                                sit_fill_node_get_path (node),
                                sit_fill_node_get_fill_rule (node));
        ret = restroke_node (sit_fill_node_get_child (node), weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }
      break;

    case SIT_STROKE_NODE:
      {
        gboolean ret;
        SitStroke *stroke;

        stroke = apply_weight (sit_stroke_node_get_stroke (node), weight);
        sit_snapshot_push_stroke (snapshot,
                                  sit_stroke_node_get_path (node),
                                  stroke);
        sit_stroke_free (stroke);

        ret = restroke_node (sit_stroke_node_get_child (node), weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_COLOR_NODE:
      {
        graphene_rect_t bounds;
        SitRGBA color;

        sit_render_node_get_bounds (node, &bounds);
        color = *sit_color_node_get_color (node);
        sit_snapshot_append_color (snapshot, &color, &bounds);
      }
      return TRUE;

    default:
      return FALSE;
    }
}

static gboolean
recolor_node (SitRenderNode *node,
              const SitRGBA *colors,
              gsize          n_colors,
              float          weight,
              SitSnapshot   *snapshot)
{
  switch ((int) sit_render_node_get_node_type (node))
    {
    case SIT_CONTAINER_NODE:
      for (guint i = 0; i < sit_container_node_get_n_children (node); i++)
        if (!recolor_node (sit_container_node_get_child (node, i), colors, n_colors, weight, snapshot))
          return FALSE;
      return TRUE;

    case SIT_TRANSFORM_NODE:
      {
        gboolean ret;

        sit_snapshot_save (snapshot);
        sit_snapshot_transform (snapshot, sit_transform_node_get_transform (node));
        ret = recolor_node (sit_transform_node_get_child (node), colors, n_colors, weight, snapshot);
        sit_snapshot_restore (snapshot);

        return ret;
      }

    case SIT_CLIP_NODE:
      {
        gboolean ret;

        sit_snapshot_push_clip (snapshot, sit_clip_node_get_clip (node));
        ret = recolor_node (sit_clip_node_get_child (node), colors, n_colors, weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_OPACITY_NODE:
      {
        gboolean ret;

        sit_snapshot_push_opacity (snapshot, sit_opacity_node_get_opacity (node));
        ret = recolor_node (sit_opacity_node_get_child (node), colors, n_colors, weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_FILL_NODE:
      {
        gboolean ret;

        sit_snapshot_push_fill (snapshot,
                                sit_fill_node_get_path (node),
                                sit_fill_node_get_fill_rule (node));
        ret = recolor_node (sit_fill_node_get_child (node), colors, n_colors, weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }
      break;

    case SIT_STROKE_NODE:
      {
        gboolean ret;
        SitStroke *stroke;

        stroke = apply_weight (sit_stroke_node_get_stroke (node), weight);
        sit_snapshot_push_stroke (snapshot,
                                  sit_stroke_node_get_path (node),
                                  stroke);
        sit_stroke_free (stroke);

        ret = recolor_node (sit_stroke_node_get_child (node), colors, n_colors, weight, snapshot);
        sit_snapshot_pop (snapshot);

        return ret;
      }

    case SIT_COLOR_NODE:
      {
        graphene_rect_t bounds;
        SitRGBA color;
        float alpha;

        sit_render_node_get_bounds (node, &bounds);
        color = *sit_color_node_get_color (node);

        /* Preserve the alpha that was set from fill-opacity */
        alpha = color.alpha;
        color.alpha = 1;

        if (sit_rgba_equal (&color, &(SitRGBA) { 0, 0, 0, 1 }))
          color = colors[SIT_SYMBOLIC_COLOR_FOREGROUND];
        else if (sit_rgba_equal (&color, &(SitRGBA) { 0, 0, 1, 1 }))
          color = colors[SIT_SYMBOLIC_COLOR_ERROR];
        else if (sit_rgba_equal (&color, &(SitRGBA) { 0, 1, 0, 1 }))
          color = colors[SIT_SYMBOLIC_COLOR_WARNING];
        else if (sit_rgba_equal (&color, &(SitRGBA) { 1, 0, 0, 1 }))
          color = colors[SIT_SYMBOLIC_COLOR_SUCCESS];

        color.alpha *= alpha;

        sit_snapshot_append_color (snapshot, &color, &bounds);
      }
      return TRUE;

    default:
      return FALSE;
    }
}

gboolean
sit_render_node_recolor (SitRenderNode  *node,
                         const SitRGBA  *colors,
                         gsize           n_colors,
                         float           weight,
                         SitRenderNode **recolored)
{
  SitSnapshot *snapshot;
  gboolean ret;

  if (sit_render_node_get_node_type (node) == SIT_TEXTURE_NODE)
    {
      *recolored = NULL;
      return FALSE;
    }

  snapshot = sit_snapshot_new ();
  ret = recolor_node (node, colors, n_colors, weight, snapshot);
  *recolored = sit_snapshot_free_to_node (snapshot);

  if (!ret)
    g_clear_pointer (recolored, sit_render_node_unref);

  return ret;
}

gboolean
sit_render_node_restroke (SitRenderNode  *node,
                          float           weight,
                          SitRenderNode **restroked)
{
  SitSnapshot *snapshot;
  gboolean ret;

  if (sit_render_node_get_node_type (node) == SIT_TEXTURE_NODE)
    {
      *restroked = NULL;
      return FALSE;
    }

  snapshot = sit_snapshot_new ();
  ret = restroke_node (node, weight, snapshot);
  *restroked = sit_snapshot_free_to_node (snapshot);

  if (!ret)
    g_clear_pointer (restroked, sit_render_node_unref);

  return ret;
}

/* }}} */

/* vim:set foldmethod=marker: */
