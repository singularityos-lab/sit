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

#include "sittransformnode.h"

#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"
#include "sitrectprivate.h"
#include "sittransformprivate.h"

#include "sit/display/sitcairoprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sit/display/sitrectangleprivate.h"


static void
region_union_region_affine (cairo_region_t       *region,
                            const cairo_region_t *sub,
                            float                 scale_x,
                            float                 scale_y,
                            float                 offset_x,
                            float                 offset_y)
{
  cairo_rectangle_int_t rect;
  int i;
  
  for (i = 0; i < cairo_region_num_rectangles (sub); i++)
    {
      cairo_region_get_rectangle (sub, i, &rect);
      sit_rectangle_transform_affine (&rect, scale_x, scale_y, offset_x, offset_y, &rect);
      cairo_region_union_rectangle (region, &rect);
    }
}

/**
 * SitTransformNode:
 *
 * A render node applying a `SitTransform` to its single child node.
 */
struct _SitTransformNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitTransform *transform;
};

static void
sit_transform_node_finalize (SitRenderNode *node)
{
  SitTransformNode *self = (SitTransformNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_TRANSFORM_NODE));

  sit_render_node_unref (self->child);
  sit_transform_unref (self->transform);

  parent_class->finalize (node);
}

static void
sit_transform_node_draw (SitRenderNode *node,
                         cairo_t       *cr,
                         SitCairoData  *data)
{
  SitTransformNode *self = (SitTransformNode *) node;
  float xx, yx, xy, yy, dx, dy;
  cairo_matrix_t ctm;

  if (sit_transform_get_category (self->transform) < SIT_TRANSFORM_CATEGORY_2D)
    {
      SitRGBA pink = { 255 / 255., 105 / 255., 180 / 255., 1.0 };
      sit_cairo_set_source_rgba_ccs (cr, data->ccs, &pink);
      sit_cairo_rect (cr, &node->bounds);
      cairo_fill (cr);
      return;
    }

  sit_transform_to_2d (self->transform, &xx, &yx, &xy, &yy, &dx, &dy);
  cairo_matrix_init (&ctm, xx, yx, xy, yy, dx, dy);
  if (xx * yy == xy * yx)
    {
      /* broken matrix here. This can happen during transitions
       * (like when flipping an axis at the point where scale == 0)
       * and just means that nothing should be drawn.
       * But Cairo throws lots of ugly errors instead of silently
       * going on. So we silently go on.
       */
      return;
    }
  cairo_transform (cr, &ctm);

  sit_render_node_draw_full (self->child, cr, data);
}

static gboolean
sit_transform_node_can_diff (const SitRenderNode *node1,
                             const SitRenderNode *node2)
{
  SitTransformNode *self1 = (SitTransformNode *) node1;
  SitTransformNode *self2 = (SitTransformNode *) node2;

  if (!sit_transform_equal (self1->transform, self2->transform))
    return FALSE;

  return sit_render_node_can_diff (self1->child, self2->child);
}

static void
sit_transform_node_diff (SitRenderNode *node1,
                         SitRenderNode *node2,
                         SitDiffData   *data)
{
  SitTransformNode *self1 = (SitTransformNode *) node1;
  SitTransformNode *self2 = (SitTransformNode *) node2;

  if (!sit_transform_equal (self1->transform, self2->transform))
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  if (self1->child == self2->child)
    return;

  switch (sit_transform_get_category (self1->transform))
    {
    case SIT_TRANSFORM_CATEGORY_IDENTITY:
      sit_render_node_diff (self1->child, self2->child, data);
      break;

    case SIT_TRANSFORM_CATEGORY_2D_TRANSLATE:
      {
        float dx, dy;
        sit_transform_to_translate (self1->transform, &dx, &dy);
        if (floorf (dx) == dx && floorf (dy) != dy)
          {
            cairo_region_translate (data->region, -dx, -dy);
            sit_render_node_diff (self1->child, self2->child, data);
            cairo_region_translate (data->region, dx, dy);
            break;
          }
      }
      G_GNUC_FALLTHROUGH;

    case SIT_TRANSFORM_CATEGORY_2D_AFFINE:
      {
        cairo_region_t *sub;
        float scale_x, scale_y, dx, dy;
        sit_transform_to_affine (self1->transform, &scale_x, &scale_y, &dx, &dy);
        sub = cairo_region_create ();
        if (sit_render_node_get_copy_mode (node1) != SIT_COPY_NONE ||
            sit_render_node_get_copy_mode (node2) != SIT_COPY_NONE)
          region_union_region_affine (sub, data->region, 1.0f / scale_x, 1.0f / scale_y, - dx / scale_x, - dy / scale_y);
        sit_render_node_diff (self1->child, self2->child, &(SitDiffData) { sub, data->copies, data->surface });
        region_union_region_affine (data->region, sub, scale_x, scale_y, dx, dy);
        cairo_region_destroy (sub);
      }
      break;

    case SIT_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_TRANSFORM_CATEGORY_ANY:
    case SIT_TRANSFORM_CATEGORY_3D:
    case SIT_TRANSFORM_CATEGORY_2D:
    default:
      sit_render_node_diff_impossible (node1, node2, data);
      break;
    }
}

static SitRenderNode **
sit_transform_node_get_children (SitRenderNode *node,
                                 gsize         *n_children)
{
  SitTransformNode *self = (SitTransformNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static SitRenderNode *
sit_transform_node_replay (SitRenderNode   *node,
                           SitRenderReplay *replay)
{
  SitTransformNode *self = (SitTransformNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_transform_node_new (child, self->transform);

  sit_render_node_unref (child);

  return result;
}

static void
sit_transform_node_render_opacity (SitRenderNode  *node,
                                   SitOpacityData *data)
{
  SitTransformNode *self = (SitTransformNode *) node;

  if (sit_transform_get_fine_category (self->transform) < SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL)
    {
      /* too complex, skip child */
      if (sit_render_node_clears_background (node) && !sit_rect_is_empty (&data->opaque))
        {
          if (!sit_rect_subtract (&data->opaque, &node->bounds, &data->opaque))
            data->opaque = GRAPHENE_RECT_INIT (0, 0, 0, 0);
        }
      return;
    }

  if (!sit_rect_is_empty (&data->opaque))
    {
      SitTransform *inverse;

      inverse = sit_transform_invert (sit_transform_ref (self->transform));
      if (inverse == NULL)
        return;

      sit_transform_transform_bounds (inverse, &data->opaque, &data->opaque);
      sit_transform_unref (inverse);
    }


  sit_render_node_render_opacity (self->child, data);

  if (!sit_rect_is_empty (&data->opaque))
    sit_transform_transform_bounds (self->transform, &data->opaque, &data->opaque);
}

static void
sit_transform_node_class_init (gpointer g_class,
                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_TRANSFORM_NODE;

  node_class->finalize = sit_transform_node_finalize;
  node_class->draw = sit_transform_node_draw;
  node_class->can_diff = sit_transform_node_can_diff;
  node_class->diff = sit_transform_node_diff;
  node_class->get_children = sit_transform_node_get_children;
  node_class->replay = sit_transform_node_replay;
  node_class->render_opacity = sit_transform_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitTransformNode, sit_transform_node)

/**
 * sit_transform_node_new:
 * @child: The node to transform
 * @transform: (transfer none) (nullable): The transform to apply
 *
 * Creates a `SitRenderNode` that will transform the given @child
 * with the given @transform.
 *
 * Returns: (transfer full) (type SitTransformNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_transform_node_new (SitRenderNode *child,
                        SitTransform  *transform)
{
  SitTransformNode *self;
  SitRenderNode *node;
  SitTransformCategory category;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  category = sit_transform_get_category (transform);

  self = sit_render_node_alloc (SIT_TYPE_TRANSFORM_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = child->fully_opaque && category >= SIT_TRANSFORM_CATEGORY_2D_AFFINE;

  self->child = sit_render_node_ref (child);
  self->transform = sit_transform_ref (transform);

  sit_transform_transform_bounds (self->transform,
                                  &child->bounds,
                                  &node->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child) ? SIT_COPY_ANY : SIT_COPY_NONE;
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  return node;
}

/**
 * sit_transform_node_get_child:
 * @node: (type SitTransformNode): a `SitRenderNode` for a transform
 *
 * Gets the child node that is getting transformed by the given @node.
 *
 * Returns: (transfer none): The child that is getting transformed
 */
SitRenderNode *
sit_transform_node_get_child (const SitRenderNode *node)
{
  const SitTransformNode *self = (const SitTransformNode *) node;

  return self->child;
}

/**
 * sit_transform_node_get_transform:
 * @node: (type SitTransformNode): a `SitRenderNode` for a transform
 *
 * Retrieves the `SitTransform` used by the @node.
 *
 * Returns: (transfer none): a `SitTransform`
 */
SitTransform *
sit_transform_node_get_transform (const SitRenderNode *node)
{
  const SitTransformNode *self = (const SitTransformNode *) node;

  return self->transform;
}
