/*
 * Copyright (C) 2017 Red Hat, Inc.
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
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include "config.h"

#include "sit/render.h"
#include "sit/render/sitrendernodeprivate.h"
#include "sit/render/sitrenderpangoprivate.h"
#include "sit/render/sitrendersnapshotprivate.h"
#include "sit/display/sitrgbaprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sit/display/sitcairoprivate.h"

#include <math.h>

#include <pango/pango.h>
#include <cairo.h>

G_DEFINE_TYPE (SitPangoRenderer, sit_pango_renderer, PANGO_TYPE_RENDERER)

void
sit_pango_renderer_set_shape_handler (SitPangoRenderer    *crenderer,
                                      SitPangoShapeHandler handler)
{
  g_return_if_fail (SIT_IS_PANGO_RENDERER (crenderer));

  crenderer->shape_handler = handler;
}

static void
get_color (SitPangoRenderer *crenderer,
           PangoRenderPart   part,
           SitColor         *out_color)
{
  const PangoColor *color = pango_renderer_get_color ((PangoRenderer *) (crenderer), part);
  const guint16 a = pango_renderer_get_alpha ((PangoRenderer *) (crenderer), part);

  if (color)
    {
      sit_color_init (out_color, SIT_COLOR_STATE_SRGB,
                      (float[]) {
                        color->red / 65535.,
                        color->green / 65535.,
                        color->blue / 65535.,
                        a ? a  / 65535. : crenderer->fg_color.alpha,
                      });
    }
  else
    {
      sit_color_init_copy (out_color, &crenderer->fg_color);
      if (a)
        out_color->alpha = a / 65535.;
    }
}

static void
set_color (SitPangoRenderer *crenderer,
           PangoRenderPart   part,
           cairo_t          *cr)
{
  SitColor color;

  get_color (crenderer, part, &color);
  sit_cairo_set_source_color (cr, SIT_COLOR_STATE_SRGB, &color);
  sit_color_finish (&color);
}

static void
get_item_bounds (PangoGlyphItem  *run,
                 graphene_rect_t *bounds)
{
  PangoRectangle ink_rect;

  pango_glyph_string_extents (run->glyphs, run->item->analysis.font, &ink_rect, NULL);
  pango_extents_to_pixels (&ink_rect, NULL);
  graphene_rect_init (bounds, ink_rect.x, ink_rect.y, ink_rect.width, ink_rect.height);
}

static void
sit_pango_renderer_draw_glyph_item (PangoRenderer  *renderer,
                                    const char     *text,
                                    PangoGlyphItem *glyph_item,
                                    int             x,
                                    int             y)
{
  SitPangoRenderer *crenderer = (SitPangoRenderer *) (renderer);
  SitColor text_color;
  gboolean has_color_glyphs;
  gboolean has_alpha;

  if (!glyph_item->item->analysis.font)
    return;

  has_color_glyphs = sit_pango_glyph_item_has_color_glyphs (glyph_item);

  if (crenderer->has_shadow)
    {
      const graphene_point_t *offset = &crenderer->shadow_offset;
      const SitColor *color = &crenderer->shadow_color;
      double radius = crenderer->shadow_radius;

      sit_snapshot_save (crenderer->snapshot);
      sit_snapshot_translate (crenderer->snapshot, offset);

      if (radius != 0)
        sit_snapshot_push_blur (crenderer->snapshot, radius);

      if (has_color_glyphs)
        {
          SitColor black = SIT_COLOR_SRGB (0, 0, 0, 1);
          graphene_rect_t bounds;

          get_item_bounds (glyph_item, &bounds);
          sit_snapshot_push_mask (crenderer->snapshot, SIT_MASK_MODE_ALPHA);

          sit_snapshot_add_text (crenderer->snapshot,
                                 glyph_item->item->analysis.font,
                                 glyph_item->glyphs,
                                 &black,
                                 (float) x / PANGO_SCALE,
                                 (float) y / PANGO_SCALE);

          sit_snapshot_pop (crenderer->snapshot);
          sit_snapshot_add_color (crenderer->snapshot, color, &bounds);
          sit_snapshot_pop (crenderer->snapshot);
          sit_color_finish (&black);
        }
      else
        {
          sit_snapshot_add_text (crenderer->snapshot,
                                 glyph_item->item->analysis.font,
                                 glyph_item->glyphs,
                                 color,
                                 (float) x / PANGO_SCALE,
                                 (float) y / PANGO_SCALE);
        }

      if (radius != 0)
        sit_snapshot_pop (crenderer->snapshot);

      sit_snapshot_restore (crenderer->snapshot);

    }

  get_color (crenderer, PANGO_RENDER_PART_FOREGROUND, &text_color);

  has_alpha = !sit_color_is_opaque (&text_color);

  if (has_color_glyphs && has_alpha)
    {
      sit_snapshot_push_opacity (crenderer->snapshot, text_color.alpha);
      text_color.alpha = 1;
    }

  sit_snapshot_add_text (crenderer->snapshot,
                         glyph_item->item->analysis.font,
                         glyph_item->glyphs,
                         &text_color,
                         (float) x / PANGO_SCALE,
                         (float) y / PANGO_SCALE);

  if (has_color_glyphs && has_alpha)
    sit_snapshot_pop (crenderer->snapshot);

  sit_color_finish (&text_color);
}

static void
sit_pango_renderer_draw_rectangle (PangoRenderer     *renderer,
                                   PangoRenderPart    part,
                                   int                x,
                                   int                y,
                                   int                width,
                                   int                height)
{
  SitPangoRenderer *crenderer = (SitPangoRenderer *) (renderer);
  SitColor color;

  get_color (crenderer, part, &color);

  sit_snapshot_add_color (crenderer->snapshot,
                          &color,
                          &GRAPHENE_RECT_INIT ((double)x / PANGO_SCALE,
                                               (double)y / PANGO_SCALE,
                                               (double)width / PANGO_SCALE,
                                               (double)height / PANGO_SCALE));

  sit_color_finish (&color);
}

static void
sit_pango_renderer_draw_trapezoid (PangoRenderer   *renderer,
                                   PangoRenderPart  part,
                                   double           y1_,
                                   double           x11,
                                   double           x21,
                                   double           y2,
                                   double           x12,
                                   double           x22)
{
  SitPangoRenderer *crenderer = (SitPangoRenderer *) (renderer);
  PangoLayout *layout;
  PangoRectangle ink_rect;
  cairo_t *cr;
  double x, y;

  layout = pango_renderer_get_layout (renderer);
  if (!layout)
    return;

  pango_layout_get_pixel_extents (layout, &ink_rect, NULL);
  cr = sit_snapshot_append_cairo (crenderer->snapshot,
                                  &GRAPHENE_RECT_INIT (ink_rect.x, ink_rect.y,
                                                       ink_rect.width, ink_rect.height));
  set_color (crenderer, part, cr);

  x = y = 0;
  cairo_user_to_device_distance (cr, &x, &y);
  cairo_identity_matrix (cr);
  cairo_translate (cr, x, y);

  cairo_move_to (cr, x11, y1_);
  cairo_line_to (cr, x21, y1_);
  cairo_line_to (cr, x22, y2);
  cairo_line_to (cr, x12, y2);
  cairo_close_path (cr);

  cairo_fill (cr);

  cairo_destroy (cr);
}

static void
sit_pango_renderer_draw_error_underline (PangoRenderer *renderer,
                                         int            x,
                                         int            y,
                                         int            width,
                                         int            height)
{
  SitPangoRenderer *crenderer = (SitPangoRenderer *) (renderer);
  double xx, yy, ww, hh;
  SitColor color;
  SitRoundedRect dot;

  xx = (double)x / PANGO_SCALE;
  yy = (double)y / PANGO_SCALE;
  ww = (double)width / PANGO_SCALE;
  hh = (double)height / PANGO_SCALE;

  /* Pango sets the height of error underlines to be 3 * underline thickness.
   * That is appropriate for the traditional zigzag pattern, but our balls
   * get just too big with that, so scale things down to 1.3 * underline
   * thickness, which looks good, experimentally.
   */
  hh = hh * 1.3 / 3.0;

  get_color (crenderer, PANGO_RENDER_PART_UNDERLINE, &color);

  sit_snapshot_push_repeat (crenderer->snapshot,
                            &GRAPHENE_RECT_INIT (xx, yy, ww, hh),
                            &GRAPHENE_RECT_INIT (xx, yy, 1.5 * hh, hh));

  sit_rounded_rect_init_from_rect (&dot,
                                   &GRAPHENE_RECT_INIT (xx, yy, hh, hh),
                                   hh / 2);

  sit_snapshot_push_rounded_clip (crenderer->snapshot, &dot);
  sit_snapshot_add_color (crenderer->snapshot, &color, &dot.bounds);
  sit_snapshot_pop (crenderer->snapshot);

  sit_color_finish (&color);

  sit_snapshot_pop (crenderer->snapshot);
}

static void
sit_pango_renderer_draw_shape (PangoRenderer  *renderer,
                               PangoAttrShape *attr,
                               int             x,
                               int             y)
{
  SitPangoRenderer *crenderer = (SitPangoRenderer *) (renderer);
  PangoLayout *layout;
  PangoCairoShapeRendererFunc shape_renderer;
  gpointer shape_renderer_data;
  double base_x = (double)x / PANGO_SCALE;
  double base_y = (double)y / PANGO_SCALE;
  gboolean handled = FALSE;

  if (crenderer->shape_handler)
    {
      double shape_x = base_x;
      double shape_y = (double) (y + attr->logical_rect.y) / PANGO_SCALE;

      if (shape_x != 0 || shape_y != 0)
        {
          sit_snapshot_save (crenderer->snapshot);
          sit_snapshot_translate (crenderer->snapshot, &GRAPHENE_POINT_INIT (shape_x, shape_y));
        }

      handled = crenderer->shape_handler (attr,
                                          crenderer->snapshot,
                                          (double)attr->logical_rect.width / PANGO_SCALE,
                                          (double)attr->logical_rect.height / PANGO_SCALE);
      if (shape_x != 0 || shape_y != 0)
        sit_snapshot_restore (crenderer->snapshot);
    }

  if (!handled)
    {
      cairo_t *cr;
      PangoRectangle ink_rect;

      layout = pango_renderer_get_layout (renderer);
      if (!layout)
        return;

      pango_layout_get_pixel_extents (layout, &ink_rect, NULL);
      cr = sit_snapshot_append_cairo (crenderer->snapshot,
                                      &GRAPHENE_RECT_INIT (ink_rect.x, ink_rect.y,
                                                           ink_rect.width, ink_rect.height));
      shape_renderer = pango_cairo_context_get_shape_renderer (pango_layout_get_context (layout),
                                                               &shape_renderer_data);

      if (!shape_renderer)
        {
          cairo_destroy (cr);
          return;
        }

      set_color (crenderer, PANGO_RENDER_PART_FOREGROUND, cr);

      cairo_move_to (cr, base_x, base_y);

      shape_renderer (cr, attr, FALSE, shape_renderer_data);

      cairo_destroy (cr);
    }
}

static void
sit_pango_renderer_init (SitPangoRenderer *renderer G_GNUC_UNUSED)
{
}

void
sit_pango_renderer_set_shadow (SitPangoRenderer       *crenderer,
                               const graphene_point_t *offset,
                               const SitColor         *color,
                               double                  radius)
{
  sit_pango_renderer_clear_shadow (crenderer);

  crenderer->has_shadow = TRUE;
  crenderer->shadow_offset = *offset;
  sit_color_init_copy (&crenderer->shadow_color, color);
  crenderer->shadow_radius = radius;
}

void
sit_pango_renderer_clear_shadow (SitPangoRenderer *crenderer)
{
  if (!crenderer->has_shadow)
    return;

  sit_color_finish (&crenderer->shadow_color);
  crenderer->has_shadow = FALSE;
}

void
sit_pango_renderer_reset (SitPangoRenderer *crenderer)
{
  crenderer->shape_handler = NULL;
}

void
sit_pango_renderer_finish (SitPangoRenderer *crenderer)
{
  crenderer->snapshot = NULL;
  sit_pango_renderer_clear_shadow (crenderer);
}

static void
sit_pango_renderer_finalize (GObject *object)
{
  sit_pango_renderer_clear_shadow (SIT_PANGO_RENDERER (object));

  G_OBJECT_CLASS (sit_pango_renderer_parent_class)->finalize (object);
}

static void
sit_pango_renderer_class_init (SitPangoRendererClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  PangoRendererClass *renderer_class = PANGO_RENDERER_CLASS (klass);

  object_class->finalize = sit_pango_renderer_finalize;

  renderer_class->draw_glyph_item = sit_pango_renderer_draw_glyph_item;
  renderer_class->draw_rectangle = sit_pango_renderer_draw_rectangle;
  renderer_class->draw_trapezoid = sit_pango_renderer_draw_trapezoid;
  renderer_class->draw_error_underline = sit_pango_renderer_draw_error_underline;
  renderer_class->draw_shape = sit_pango_renderer_draw_shape;
}

static SitPangoRenderer *cached_renderer = NULL; /* MT-safe */
G_LOCK_DEFINE_STATIC (cached_renderer);

SitPangoRenderer *
sit_pango_renderer_acquire (void)
{
  SitPangoRenderer *renderer;

  if (G_LIKELY (G_TRYLOCK (cached_renderer)))
    {
      if (G_UNLIKELY (!cached_renderer))
        {
          cached_renderer = g_object_new (SIT_TYPE_PANGO_RENDERER, NULL);
          cached_renderer->is_cached_renderer = TRUE;
        }

      renderer = cached_renderer;

      sit_pango_renderer_reset (renderer);
    }
  else
    {
      renderer = g_object_new (SIT_TYPE_PANGO_RENDERER, NULL);
    }

  return renderer;
}

void
sit_pango_renderer_release (SitPangoRenderer *renderer)
{
  if (G_LIKELY (renderer->is_cached_renderer))
    {
      sit_pango_renderer_finish (renderer);

      G_UNLOCK (cached_renderer);
    }
  else
    g_object_unref (renderer);
}

gboolean
sit_pango_glyph_item_has_color_glyphs (PangoGlyphItem *run)
{
  for (int i = 0; i < run->glyphs->num_glyphs; i++)
    {
      if (run->glyphs->glyphs[i].attr.is_color)
        return TRUE;
   }

  return FALSE;
}

gboolean
sit_pango_layout_has_color_glyphs (PangoLayout *layout)
{
  gboolean ret = FALSE;
  PangoLayoutIter *iter;

  iter = pango_layout_get_iter (layout);

  while (pango_layout_iter_next_run (iter) && !ret)
    {
      PangoLayoutRun *run = pango_layout_iter_get_run_readonly (iter);

      if (!run)
        continue;

      if (sit_pango_glyph_item_has_color_glyphs (run))
        {
          ret = TRUE;
          break;
        }
    }

  pango_layout_iter_free (iter);

  return ret;
}

/**
 * sit_snapshot_append_layout:
 * @snapshot: a `SitSnapshot`
 * @layout: the `PangoLayout` to render
 * @color: the foreground color to render the layout in
 *
 * Creates render nodes for rendering @layout in the given foregound @color
 * and appends them to the current node of @snapshot without changing the
 * current node. The current theme's foreground color for a widget can be
 * obtained with [method@Sit.Widget.get_color].
 *
 * Note that if the layout does not produce any visible output, then nodes
 * may not be added to the @snapshot.
 **/
void
sit_snapshot_append_layout (SitSnapshot   *snapshot,
                            PangoLayout   *layout,
                            const SitRGBA *color)
{
  SitColor color2;

  sit_color_init_from_rgba (&color2, color);
  sit_snapshot_add_layout (snapshot, layout, &color2);
  sit_color_finish (&color2);
}

/* < private >
 * sit_snapshot_add_layout:
 * @snapshot: a `SitSnapshot`
 * @layout: the `PangoLayout` to render
 * @color: the foreground color to render the layout in
 *
 * Creates render nodes for rendering @layout in the given foregound @color
 * and appends them to the current node of @snapshot without changing the
 * current node. The current theme's foreground color for a widget can be
 * obtained with [method@Sit.Widget.get_color].
 *
 * Note that if the layout does not produce any visible output, then nodes
 * may not be added to the @snapshot.
 **/
void
sit_snapshot_add_layout (SitSnapshot    *snapshot,
                         PangoLayout    *layout,
                         const SitColor *color)
{
  SitPangoRenderer *crenderer;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (PANGO_IS_LAYOUT (layout));

  crenderer = sit_pango_renderer_acquire ();

  crenderer->snapshot = snapshot;
  sit_color_init_copy (&crenderer->fg_color, color);

  pango_renderer_draw_layout (PANGO_RENDERER (crenderer), layout, 0, 0);

  sit_color_finish (&crenderer->fg_color);

  sit_pango_renderer_release (crenderer);
}
