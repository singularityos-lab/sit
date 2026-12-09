/* SIT - The SIT Scene Kit
 *
 * Copyright 2025  Benjamin Otte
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

#include "sitpastenode.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"

/**
 * SitPasteNode:
 *
 * A render node for a paste.
 *
 * Since: 4.22
 */
struct _SitPasteNode
{
  SitRenderNode render_node;
  gsize depth;
};

static void
sit_paste_node_draw (SitRenderNode *node,
                     cairo_t       *cr,
                     SitCairoData  *data)
{
  /* FIXME */
}

static void
sit_paste_node_diff (SitRenderNode *node1,
                     SitRenderNode *node2,
                     SitDiffData   *data)
{
  SitPasteNode *self1 = (SitPasteNode *) node1;
  SitPasteNode *self2 = (SitPasteNode *) node2;
  const GSList *copy;
  cairo_region_t *sub;
  cairo_rectangle_int_t bounds;

  if (!sit_rect_equal (&node1->bounds, &node2->bounds) ||
      self1->depth != self2->depth)
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  copy = g_slist_nth (data->copies, self1->depth);
  if (copy == NULL)
    return;

  sub = cairo_region_copy (copy->data);
  sit_rect_to_cairo_grow (&node1->bounds, &bounds);
  cairo_region_intersect_rectangle (sub, &bounds);
  cairo_region_union (data->region, sub);
  cairo_region_destroy (sub);
}

static SitRenderNode *
sit_paste_node_replay (SitRenderNode   *node,
                       SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

static void
sit_paste_node_render_opacity (SitRenderNode  *node,
                               SitOpacityData *data)
{
  SitPasteNode *self = (SitPasteNode *) node;
  const graphene_rect_t *copy;
  graphene_rect_t clipped;

  copy = g_slist_nth_data (data->copies, self->depth);
  if (copy == NULL)
    return;

  if (sit_rect_intersection (copy, &node->bounds, &clipped))
    sit_rect_coverage (&data->opaque, &clipped, &data->opaque);
}

static void
sit_paste_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_PASTE_NODE;

  node_class->draw = sit_paste_node_draw;
  node_class->diff = sit_paste_node_diff;
  node_class->replay = sit_paste_node_replay;
  node_class->render_opacity = sit_paste_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitPasteNode, sit_paste_node)

/**
 * sit_paste_node_get_depth:
 * @node: (type SitPasteNode): a `SitRenderNode`
 *
 * Retrieves the index of the copy that should be pasted.
 *
 * Returns: the index of the copy to paste.
 *
 * Since: 4.22
 */
gsize
sit_paste_node_get_depth (const SitRenderNode *node)
{
  SitPasteNode *self = (SitPasteNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_PASTE_NODE), 0);

  return self->depth;
}

/**
 * sit_paste_node_new:
 * @bounds: the rectangle to render the paste into
 * @depth: the index of which copy to paste. This will usually be 0.
 *
 * Creates a `SitRenderNode` that will paste copied contents.
 *
 * Returns: (transfer full) (type SitPasteNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_paste_node_new (const graphene_rect_t *bounds,
                    gsize                  depth)
{
  SitPasteNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_PASTE_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = FALSE;
  node->preferred_depth = SIT_MEMORY_NONE;
  node->contains_paste_node = TRUE;
  node->needs_blending = TRUE;

  self->depth = depth;

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);

  return node;
}

