/*
 * Copyright © 2016 Red Hat Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitcssimagerecolorprivate.h"
#include "sitcssimageprivate.h"
#include "sitcsspalettevalueprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sitcsscolorvalueprivate.h"
#include "sit/render/sitrendersnapshotprivate.h"
#include "sittextureutilsprivate.h"

#include "sitstyleproviderprivate.h"

G_DEFINE_TYPE (SitCssImageRecolor, _sit_css_image_recolor, SIT_TYPE_CSS_IMAGE)

static void
sit_css_image_recolor_print (SitCssImage *image,
                             GString     *string)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);
  char *uri;

  g_string_append (string, "-sit-recolor(url(");
  uri = g_file_get_uri (recolor->file);
  g_string_append (string, uri);
  g_free (uri);
  g_string_append (string, ")");
  if (recolor->palette)
    {
      g_string_append (string, ",");
      sit_css_value_print (recolor->palette, string);
    }
  g_string_append (string, ")");
}

static void
sit_css_image_recolor_dispose (GObject *object)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (object);

  g_clear_pointer (&recolor->palette, sit_css_value_unref);
  g_clear_pointer (&recolor->color, sit_css_value_unref);
  g_clear_object (&recolor->file);
  g_clear_pointer (&recolor->node, sit_render_node_unref);

  G_OBJECT_CLASS (_sit_css_image_recolor_parent_class)->dispose (object);
}

static void
sit_css_image_recolor_load_node (SitCssImageRecolor  *recolor,
                                 GError             **error)
{
  char *uri;

  if (recolor->node)
    return;

  uri = g_file_get_uri (recolor->file);

  if (g_file_has_uri_scheme (recolor->file, "resource"))
    {
      char *resource_path = g_uri_unescape_string (uri + strlen ("resource://"), NULL);

      if (g_str_has_suffix (resource_path, "-symbolic.svg") ||
          g_str_has_suffix (resource_path, "-symbolic-ltr.svg") ||
          g_str_has_suffix (resource_path, "-symbolic-rtl.svg"))
        {
          recolor->node = sit_render_node_new_from_resource_symbolic (resource_path,
                                                                      &recolor->only_fg,
                                                                      &recolor->single_path,
                                                                      &recolor->has_strokes,
                                                                      &recolor->width,
                                                                      &recolor->height);
        }

      if (!recolor->node)
        {
          SitTexture *texture;
          gboolean only_fg;

          if (g_str_has_suffix (uri, ".symbolic.png"))
            texture = sit_texture_new_from_resource (resource_path);
          else
            texture = sit_texture_new_from_resource_symbolic (resource_path, 0, 0, &only_fg, NULL);

          recolor->only_fg = FALSE;
          recolor->single_path = FALSE;
          recolor->width = sit_texture_get_width (texture);
          recolor->height = sit_texture_get_height (texture);
          recolor->node = sit_texture_node_new (texture, &GRAPHENE_RECT_INIT (0, 0,
                                                                              recolor->width,
                                                                              recolor->height));
        }

      g_free (resource_path);
    }
  else
    {
      const char *path = g_file_peek_path (recolor->file);

      if (g_str_has_suffix (path, "-symbolic.svg") ||
          g_str_has_suffix (path, "-symbolic-ltr.svg") ||
          g_str_has_suffix (path, "-symbolic-rtl.svg"))
        {
          recolor->node = sit_render_node_new_from_filename_symbolic (path,
                                                                      &recolor->only_fg,
                                                                      &recolor->single_path,
                                                                      &recolor->has_strokes,
                                                                      &recolor->width,
                                                                      &recolor->height);
        }

      if (!recolor->node)
        {
          SitTexture *texture;
          gboolean only_fg;

          if (g_str_has_suffix (uri, ".symbolic.png"))
            texture = sit_texture_new_from_file (recolor->file, NULL);
          else
            texture = sit_texture_new_from_file_symbolic (recolor->file, 0, 0, &only_fg, NULL);
          recolor->only_fg = FALSE;
          recolor->single_path = FALSE;
          recolor->has_strokes = FALSE;
          recolor->width = sit_texture_get_width (texture);
          recolor->height = sit_texture_get_height (texture);
          recolor->node = sit_texture_node_new (texture, &GRAPHENE_RECT_INIT (0, 0,
                                                                              recolor->width,
                                                                              recolor->height));
        }
    }

  g_free (uri);
}

static SitCssImage *
sit_css_image_recolor_load (SitCssImageRecolor    *recolor,
                            SitCssComputeContext  *context,
                            SitCssValue           *palette,
                            int                    scale,
                            GError               **gerror)
{
  GError *local_error = NULL;
  SitCssImageRecolor *image;

  image = g_object_new (SIT_TYPE_CSS_IMAGE_RECOLOR, NULL);

  image->file = g_object_ref (recolor->file);
  image->palette = sit_css_value_ref (palette);
  image->color = sit_css_value_ref (context->style->core->color);

  sit_css_image_recolor_load_node (recolor, &local_error);

  if (recolor->node)
    {
      image->node = sit_render_node_ref (recolor->node);
      image->width = recolor->width;
      image->height = recolor->height;
      image->only_fg = recolor->only_fg;
      image->has_strokes = recolor->has_strokes;
      image->single_path = recolor->single_path;
    }
  else
    {
      if (gerror)
        {
          char *uri;

          uri = g_file_get_uri (recolor->file);
          g_set_error (gerror,
                       SIT_CSS_PARSER_ERROR,
                       SIT_CSS_PARSER_ERROR_FAILED,
                       "Error loading image '%s': %s", uri, local_error ? local_error->message : "");
          g_free (uri);
       }
    }

  g_clear_error (&local_error);

  return SIT_CSS_IMAGE (image);
}

static void
sit_css_image_recolor_snapshot (SitCssImage *image,
                                SitSnapshot *snapshot,
                                double       width,
                                double       height)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);
  const SitRGBA *fg, *sc, *wc, *ec;
  const SitCssValue *color;
  graphene_matrix_t matrix;
  graphene_vec4_t offset;
  SitRGBA colors[4];
  double render_width;
  double render_height;
  SitRenderNode *recolored;
  graphene_rect_t icon_rect;
  graphene_rect_t render_rect;
  gboolean colors_opaque;

  if (recolor->node == NULL)
    return;

  if (recolor->width >= recolor->height)
    {
      render_width = width;
      render_height = height * (recolor->height / recolor->width);
    }
  else
    {
      render_width = width * (recolor->width / recolor->height);
      render_height = height;
    }

  graphene_rect_init (&icon_rect, 0, 0, recolor->width, recolor->height);
  graphene_rect_init (&render_rect,
                      (width - render_width) / 2,
                      (height - render_height) / 2,
                      render_width,
                      render_height);

  fg = sit_css_color_value_get_rgba (recolor->color);

  color = sit_css_palette_value_get_color (recolor->palette, "success");
  if (color)
    sc = sit_css_color_value_get_rgba (color);
  else
    sc = fg;

  color = sit_css_palette_value_get_color (recolor->palette, "warning");
  if (color)
    wc = sit_css_color_value_get_rgba (color);
  else
    wc = fg;

  color = sit_css_palette_value_get_color (recolor->palette, "error");
  if (color)
    ec = sit_css_color_value_get_rgba (color);
  else
    ec = fg;

  colors[SIT_SYMBOLIC_COLOR_FOREGROUND] = *fg;
  colors[SIT_SYMBOLIC_COLOR_SUCCESS] = *sc;
  colors[SIT_SYMBOLIC_COLOR_WARNING] = *wc;
  colors[SIT_SYMBOLIC_COLOR_ERROR] = *ec;

    if (recolor->only_fg)
    colors_opaque = sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_FOREGROUND]);
  else
    colors_opaque = sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_FOREGROUND]) &&
                    sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_SUCCESS]) &&
                    sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_WARNING]) &&
                    sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_ERROR]);

  if ((recolor->single_path || colors_opaque) &&
      sit_render_node_recolor (recolor->node, colors, 4, 400, &recolored))
    {
      sit_snapshot_append_node_scaled (snapshot, recolored, &icon_rect, &render_rect);
      sit_render_node_unref (recolored);
    }
  else
    {
      graphene_matrix_init_from_float (&matrix,
              (float[16]) {
                           sc->red - fg->red, sc->green - fg->green, sc->blue - fg->blue, 0,
                           wc->red - fg->red, wc->green - fg->green, wc->blue - fg->blue, 0,
                           ec->red - fg->red, ec->green - fg->green, ec->blue - fg->blue, 0,
                           0, 0, 0, fg->alpha
                          });

      graphene_vec4_init (&offset, fg->red, fg->green, fg->blue, 0);
      sit_snapshot_push_color_matrix (snapshot, &matrix, &offset);
      sit_snapshot_append_node_scaled (snapshot, recolor->node, &icon_rect, &render_rect);
      sit_snapshot_pop (snapshot);
    }
}

static SitCssImage *
sit_css_image_recolor_compute (SitCssImage          *image,
                               guint                 property_id,
                               SitCssComputeContext *context)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);
  SitCssValue *palette;
  SitCssImage *img;
  int scale;
  GError *error = NULL;

  scale = sit_style_provider_get_scale (context->provider);

  if (recolor->palette)
    palette = sit_css_value_compute (recolor->palette, property_id, context);
  else
    palette = sit_css_value_ref (context->style->core->icon_palette);

  img = sit_css_image_recolor_load (recolor, context, palette, scale, &error);

  if (error)
    {
      SitCssSection *section = sit_css_style_get_section (context->style, property_id);
      sit_style_provider_emit_error (context->provider, section, error);
      g_error_free (error);
    }

  sit_css_value_unref (palette);

  return img;
}

static guint
sit_css_image_recolor_parse_arg (SitCssParser *parser,
                                 guint         arg,
                                 gpointer      data)
{
  SitCssImageRecolor *self = data;

  switch (arg)
  {
    case 0:
      {
        char *url = sit_css_parser_consume_url (parser);
        if (url == NULL)
          return 0;
        self->file = sit_css_parser_resolve_url (parser, url);
        g_free (url);
        if (self->file == NULL)
          return 0;
        return 1;
      }

    case 1:
      self->palette = sit_css_palette_value_parse (parser);
      if (self->palette == NULL)
        return 0;
      return 1;

    default:
      g_assert_not_reached ();
      return 0;
  }
}

static gboolean
sit_css_image_recolor_parse (SitCssImage  *image,
                             SitCssParser *parser)
{
  if (!sit_css_parser_has_function (parser, "-sit-recolor"))
    {
      sit_css_parser_error_syntax (parser, "Expected '-sit-recolor('");
      return FALSE;
    }

  return sit_css_parser_consume_function (parser, 1, 2, sit_css_image_recolor_parse_arg, image);
}

static int
sit_css_image_recolor_get_width (SitCssImage *image)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);

  sit_css_image_recolor_load_node (recolor, NULL);

  if (recolor->node == NULL)
    return 0;

  return (int) recolor->width;
}

static int
sit_css_image_recolor_get_height (SitCssImage *image)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);

  sit_css_image_recolor_load_node (recolor, NULL);

  if (recolor->node == NULL)
    return 0;

  return (int) recolor->height;
}

static gboolean
sit_css_image_recolor_is_computed (SitCssImage *image)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);

  return recolor->node && sit_css_value_is_computed (recolor->palette);
}

static gboolean
sit_css_image_recolor_contains_current_color (SitCssImage *image)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);

  if (!recolor->palette || !recolor->color)
    return TRUE;

  return sit_css_value_contains_current_color (recolor->palette) ||
         sit_css_value_contains_current_color (recolor->color);
}

static SitCssImage *
sit_css_image_recolor_resolve (SitCssImage          *image,
                               SitCssComputeContext *context,
                               SitCssValue          *current_color)
{
  SitCssImageRecolor *recolor = SIT_CSS_IMAGE_RECOLOR (image);
  SitCssImageRecolor *img;

  img = g_object_new (SIT_TYPE_CSS_IMAGE_RECOLOR, NULL);

  img->palette = sit_css_value_resolve (recolor->palette, context, current_color);
  img->color = sit_css_value_resolve (recolor->color, context, current_color);
  img->file = g_object_ref (recolor->file);
  if (recolor->node)
    img->node = sit_render_node_ref (recolor->node);

  return SIT_CSS_IMAGE (img);
}

static void
_sit_css_image_recolor_class_init (SitCssImageRecolorClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  image_class->get_width = sit_css_image_recolor_get_width;
  image_class->get_height = sit_css_image_recolor_get_height;
  image_class->compute = sit_css_image_recolor_compute;
  image_class->snapshot = sit_css_image_recolor_snapshot;
  image_class->parse = sit_css_image_recolor_parse;
  image_class->print = sit_css_image_recolor_print;
  image_class->is_computed = sit_css_image_recolor_is_computed;
  image_class->contains_current_color = sit_css_image_recolor_contains_current_color;
  image_class->resolve = sit_css_image_recolor_resolve;

  object_class->dispose = sit_css_image_recolor_dispose;
}

static void
_sit_css_image_recolor_init (SitCssImageRecolor *image_recolor)
{
}
