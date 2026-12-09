/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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

#include "sitinsetshadownodeprivate.h"

#include "sitrendernodeprivate.h"

#include "sitrectprivate.h"
#include "sitroundedrectprivate.h"
#include "sitcairoblurprivate.h"
#include "sitcairoshadowprivate.h"

/**
 * SitInsetShadowNode:
 *
 * A render node for an inset shadow.
 */
struct _SitInsetShadowNode
{
  SitRenderNode render_node;

  SitRoundedRect outline;
  SitColor color;
  graphene_point_t offset;
  float spread;
  float blur_radius;
};

static void
sit_inset_shadow_node_finalize (SitRenderNode *node)
{
  SitInsetShadowNode *self = (SitInsetShadowNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_INSET_SHADOW_NODE));

  sit_color_finish (&self->color);

  parent_class->finalize (node);
}

static void
sit_inset_shadow_node_draw (SitRenderNode *node,
                            cairo_t       *cr,
                            SitCairoData  *data)
{
  SitInsetShadowNode *self = (SitInsetShadowNode *) node;
  SitRoundedRect box, clip_box;
  int clip_radius;
  graphene_rect_t clip_rect;
  double blur_radius;

  /* We don't need to draw invisible shadows */
  if (sit_color_is_clear (&self->color))
    return;

  _graphene_rect_init_from_clip_extents (&clip_rect, cr);
  if (!sit_rounded_rect_intersects_rect (&self->outline, &clip_rect))
    return;

  blur_radius = self->blur_radius / 2;

  clip_radius = sit_cairo_blur_compute_pixels (blur_radius);

  cairo_save (cr);

  sit_rounded_rect_path (&self->outline, cr);
  cairo_clip (cr);

  sit_rounded_rect_init_copy (&box, &self->outline);
  sit_rounded_rect_offset (&box, self->offset.x, self->offset.y);
  sit_rounded_rect_shrink (&box, self->spread, self->spread, self->spread, self->spread);

  sit_rounded_rect_init_copy (&clip_box, &self->outline);
  sit_rounded_rect_shrink (&clip_box, -clip_radius, -clip_radius, -clip_radius, -clip_radius);

  if (!sit_cairo_shadow_needs_blur (blur_radius))
    {
      sit_cairo_shadow_draw (cr, data->ccs, TRUE, &box, &clip_box, blur_radius, &self->color, SIT_BLUR_NONE);
    }
  else
    {
      cairo_region_t *remaining;
      cairo_rectangle_int_t r;
      int i;

      /* For the blurred case we divide the rendering into 9 parts,
       * 4 of the corners, 4 for the horizonat/vertical lines and
       * one for the interior. We make the non-interior parts
       * large enough to fit the full radius of the blur, so that
       * the interior part can be drawn solidly.
       */

      /* In the inset case we want to paint the whole clip-box.
       * We could remove the part of "box" where the blur doesn't
       * reach, but computing that is a bit tricky since the
       * rounded corners are on the "inside" of it. */
      sit_rect_to_cairo_grow (&clip_box.bounds, &r);
      remaining = cairo_region_create_rectangle (&r);

      /* First do the corners of box */
      for (i = 0; i < 4; i++)
        {
          cairo_save (cr);
          /* Always clip with remaining to ensure we never draw any area twice */
          sit_cairo_region (cr, remaining);
          cairo_clip (cr);
          sit_cairo_shadow_draw_corner (cr, data->ccs, TRUE, &box, &clip_box, blur_radius, &self->color, i, &r);
          cairo_restore (cr);

          /* We drew the region, remove it from remaining */
          cairo_region_subtract_rectangle (remaining, &r);
        }

      /* Then the sides */
      for (i = 0; i < 4; i++)
        {
          cairo_save (cr);
          /* Always clip with remaining to ensure we never draw any area twice */
          sit_cairo_region (cr, remaining);
          cairo_clip (cr);
          sit_cairo_shadow_draw_side (cr, data->ccs, TRUE, &box, &clip_box, blur_radius, &self->color, i, &r);
          cairo_restore (cr);

          /* We drew the region, remove it from remaining */
          cairo_region_subtract_rectangle (remaining, &r);
        }

      /* Then the rest, which needs no blurring */

      cairo_save (cr);
      sit_cairo_region (cr, remaining);
      cairo_clip (cr);
      sit_cairo_shadow_draw (cr, data->ccs, TRUE, &box, &clip_box, blur_radius, &self->color, SIT_BLUR_NONE);
      cairo_restore (cr);

      cairo_region_destroy (remaining);
    }

  cairo_restore (cr);
}

static void
sit_inset_shadow_node_diff (SitRenderNode *node1,
                            SitRenderNode *node2,
                            SitDiffData   *data)
{
  SitInsetShadowNode *self1 = (SitInsetShadowNode *) node1;
  SitInsetShadowNode *self2 = (SitInsetShadowNode *) node2;

  if (sit_rounded_rect_equal (&self1->outline, &self2->outline) &&
      sit_color_equal (&self1->color, &self2->color) &&
      graphene_point_equal (&self1->offset, &self2->offset) &&
      self1->spread == self2->spread &&
      self1->blur_radius == self2->blur_radius)
    return;

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode *
sit_render_node_replay_as_self (SitRenderNode   *node,
                                SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

static void
sit_inset_shadow_node_class_init (gpointer g_class,
                                  gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_INSET_SHADOW_NODE;

  node_class->finalize = sit_inset_shadow_node_finalize;
  node_class->draw = sit_inset_shadow_node_draw;
  node_class->diff = sit_inset_shadow_node_diff;
  node_class->replay = sit_render_node_replay_as_self;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitInsetShadowNode, sit_inset_shadow_node)

/**
 * sit_inset_shadow_node_new:
 * @outline: outline of the region containing the shadow
 * @color: color of the shadow
 * @dx: horizontal offset of shadow
 * @dy: vertical offset of shadow
 * @spread: how far the shadow spreads towards the inside
 * @blur_radius: how much blur to apply to the shadow
 *
 * Creates a `SitRenderNode` that will render an inset shadow
 * into the box given by @outline.
 *
 * Returns: (transfer full) (type SitInsetShadowNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_inset_shadow_node_new (const SitRoundedRect *outline,
                           const SitRGBA        *color,
                           float                 dx,
                           float                 dy,
                           float                 spread,
                           float                 blur_radius)
{
  SitColor color2;
  SitRenderNode *node;

  sit_color_init_from_rgba (&color2, color);
  node = sit_inset_shadow_node_new2 (outline,
                                     &color2,
                                     &GRAPHENE_POINT_INIT (dx, dy),
                                     spread, blur_radius);
  sit_color_finish (&color2);

  return node;
}

/*< private >
 * sit_inset_shadow_node_new2:
 * @outline: outline of the region containing the shadow
 * @color: color of the shadow
 * @offset: offset of shadow
 * @spread: how far the shadow spreads towards the inside
 * @blur_radius: how much blur to apply to the shadow
 *
 * Creates a `SitRenderNode` that will render an inset shadow
 * into the box given by @outline.
 *
 * Returns: (transfer full) (type SitInsetShadowNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_inset_shadow_node_new2 (const SitRoundedRect   *outline,
                            const SitColor         *color,
                            const graphene_point_t *offset,
                            float                   spread,
                            float                   blur_radius)
{
  SitInsetShadowNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (outline != NULL, NULL);
  g_return_val_if_fail (color != NULL, NULL);
  g_return_val_if_fail (offset != NULL, NULL);
  g_return_val_if_fail (blur_radius >= 0, NULL);

  self = sit_render_node_alloc (SIT_TYPE_INSET_SHADOW_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = SIT_MEMORY_NONE;

  sit_rounded_rect_init_copy (&self->outline, outline);
  sit_color_init_copy (&self->color, color);
  self->offset = *offset;
  self->spread = spread;
  self->blur_radius = blur_radius;

  sit_rect_init_from_rect (&node->bounds, &self->outline.bounds);

  return node;
}

/**
 * sit_inset_shadow_node_get_outline:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the outline rectangle of the inset shadow.
 *
 * Returns: (transfer none): a rounded rectangle
 */
const SitRoundedRect *
sit_inset_shadow_node_get_outline (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return &self->outline;
}

/**
 * sit_inset_shadow_node_get_color:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the color of the inset shadow.
 *
 * The value returned by this function will not be correct
 * if the render node was created for a non-sRGB color.
 *
 * Returns: (transfer none): the color of the shadow
 */
const SitRGBA *
sit_inset_shadow_node_get_color (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  /* NOTE: This is only correct for nodes with sRGB colors */
  return (const SitRGBA *) &self->color.values;
}

/*< private >
 * sit_inset_shadow_node_get_sit_color:
 * @node: (type SitInsetShadowNode): a `SitRenderNode`
 *
 * Retrieves the color of the given @node.
 *
 * Returns: (transfer none): the color of the node
 */
const SitColor *
sit_inset_shadow_node_get_sit_color (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return &self->color;
}

/**
 * sit_inset_shadow_node_get_dx:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the horizontal offset of the inset shadow.
 *
 * Returns: an offset, in pixels
 */
float
sit_inset_shadow_node_get_dx (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return self->offset.x;
}

/**
 * sit_inset_shadow_node_get_dy:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the vertical offset of the inset shadow.
 *
 * Returns: an offset, in pixels
 */
float
sit_inset_shadow_node_get_dy (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return self->offset.y;
}

/**
 * sit_inset_shadow_node_get_offset:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the offset of the inset shadow.
 *
 * Returns: an offset, in pixels
 **/
const graphene_point_t *
sit_inset_shadow_node_get_offset (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return &self->offset;
}

/**
 * sit_inset_shadow_node_get_spread:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves how much the shadow spreads inwards.
 *
 * Returns: the size of the shadow, in pixels
 */
float
sit_inset_shadow_node_get_spread (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return self->spread;
}

/**
 * sit_inset_shadow_node_get_blur_radius:
 * @node: (type SitInsetShadowNode): a `SitRenderNode` for an inset shadow
 *
 * Retrieves the blur radius to apply to the shadow.
 *
 * Returns: the blur radius, in pixels
 */
float
sit_inset_shadow_node_get_blur_radius (const SitRenderNode *node)
{
  const SitInsetShadowNode *self = (const SitInsetShadowNode *) node;

  return self->blur_radius;
}
