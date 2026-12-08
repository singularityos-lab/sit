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

#include "sitopacitynode.h"

#include "sitrectprivate.h"
#include "sitrenderreplay.h"
#include "sitrendernodeprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitOpacityNode:
 *
 * A render node controlling the opacity of its single child node.
 */
struct _SitOpacityNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  float opacity;
};

static void
sit_opacity_node_finalize (SitRenderNode *node)
{
  SitOpacityNode *self = (SitOpacityNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_OPACITY_NODE));

  sit_render_node_unref (self->child);

  parent_class->finalize (node);
}

static void
sit_opacity_node_draw (SitRenderNode *node,
                       cairo_t       *cr,
                       SitCairoData  *data)
{
  SitOpacityNode *self = (SitOpacityNode *) node;

  /* clip so the push_group() creates a smaller surface */
  sit_cairo_rectangle_snap_to_grid (cr, &node->bounds);
  cairo_clip (cr);

  if (sit_cairo_is_all_clipped (cr))
    return;

  cairo_push_group (cr);

  sit_render_node_draw_full (self->child, cr, data);

  cairo_pop_group_to_source (cr);
  cairo_paint_with_alpha (cr, self->opacity);
}

static void
sit_opacity_node_diff (SitRenderNode *node1,
                       SitRenderNode *node2,
                       SitDiffData   *data)
{
  SitOpacityNode *self1 = (SitOpacityNode *) node1;
  SitOpacityNode *self2 = (SitOpacityNode *) node2;

  if (self1->opacity == self2->opacity)
    sit_render_node_diff (self1->child, self2->child, data);
  else
    sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode **
sit_opacity_node_get_children (SitRenderNode *node,
                               gsize         *n_children)
{
  SitOpacityNode *self = (SitOpacityNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static SitRenderNode *
sit_opacity_node_replay (SitRenderNode   *node,
                         SitRenderReplay *replay)
{
  SitOpacityNode *self = (SitOpacityNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_opacity_node_new (child, self->opacity);

  sit_render_node_unref (child);

  return result;
}

static void
sit_opacity_node_class_init (gpointer g_class,
                             gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_OPACITY_NODE;

  node_class->finalize = sit_opacity_node_finalize;
  node_class->draw = sit_opacity_node_draw;
  node_class->diff = sit_opacity_node_diff;
  node_class->get_children = sit_opacity_node_get_children;
  node_class->replay = sit_opacity_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitOpacityNode, sit_opacity_node)

/**
 * sit_opacity_node_new:
 * @child: The node to draw
 * @opacity: The opacity to apply
 *
 * Creates a `SitRenderNode` that will drawn the @child with reduced
 * @opacity.
 *
 * Returns: (transfer full) (type SitOpacityNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_opacity_node_new (SitRenderNode *child,
                      float          opacity)
{
  SitOpacityNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  self = sit_render_node_alloc (SIT_TYPE_OPACITY_NODE);
  node = (SitRenderNode *) self;

  self->child = sit_render_node_ref (child);
  self->opacity = CLAMP (opacity, 0.0, 1.0);

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  return node;
}

/**
 * sit_opacity_node_get_child:
 * @node: (type SitOpacityNode): a `SitRenderNode` for an opacity
 *
 * Gets the child node that is getting opacityed by the given @node.
 *
 * Returns: (transfer none): The child that is getting opacityed
 */
SitRenderNode *
sit_opacity_node_get_child (const SitRenderNode *node)
{
  const SitOpacityNode *self = (const SitOpacityNode *) node;

  return self->child;
}

/**
 * sit_opacity_node_get_opacity:
 * @node: (type SitOpacityNode): a `SitRenderNode` for an opacity
 *
 * Gets the transparency factor for an opacity node.
 *
 * Returns: the opacity factor
 */
float
sit_opacity_node_get_opacity (const SitRenderNode *node)
{
  const SitOpacityNode *self = (const SitOpacityNode *) node;

  return self->opacity;
}
