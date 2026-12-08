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

#include "sitroundedclipnode.h"

#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sitrectprivate.h"
#include "sitroundedrectprivate.h"

/**
 * SitRoundedClipNode:
 *
 * A render node applying a rounded rectangle clip to its single child.
 */
struct _SitRoundedClipNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitRoundedRect clip;
};

static void
sit_rounded_clip_node_finalize (SitRenderNode *node)
{
  SitRoundedClipNode *self = (SitRoundedClipNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_ROUNDED_CLIP_NODE));

  sit_render_node_unref (self->child);

  parent_class->finalize (node);
}

static void
sit_rounded_clip_node_draw (SitRenderNode *node,
                            cairo_t       *cr,
                            SitCairoData  *data)
{
  SitRoundedClipNode *self = (SitRoundedClipNode *) node;

  cairo_save (cr);

  sit_rounded_rect_path (&self->clip, cr);
  cairo_clip (cr);

  sit_render_node_draw_full (self->child, cr, data);

  cairo_restore (cr);
}

static void
sit_rounded_clip_node_diff (SitRenderNode *node1,
                            SitRenderNode *node2,
                            SitDiffData   *data)
{
  SitRoundedClipNode *self1 = (SitRoundedClipNode *) node1;
  SitRoundedClipNode *self2 = (SitRoundedClipNode *) node2;

  if (sit_rounded_rect_equal (&self1->clip, &self2->clip))
    {
      cairo_region_t *save;
      cairo_rectangle_int_t clip_rect;

      save = cairo_region_copy (data->region);
      sit_render_node_diff (self1->child, self2->child, data);
      sit_rect_to_cairo_grow (&self1->clip.bounds, &clip_rect);
      cairo_region_intersect_rectangle (data->region, &clip_rect);
      cairo_region_union (data->region, save);
      cairo_region_destroy (save);
    }
  else
    {
      sit_render_node_diff_impossible (node1, node2, data);
    }
}

static void
sit_rounded_clip_node_render_opacity (SitRenderNode  *node,
                                      SitOpacityData *data)
{
  SitRoundedClipNode *self = (SitRoundedClipNode *) node;
  SitOpacityData child_data;

  child_data = SIT_OPACITY_DATA_INIT_COPY (data);
  sit_render_node_render_opacity (self->child, &child_data);

  if (sit_render_node_clears_background (self->child) &&
      !sit_rect_contains_rect (&child_data.opaque, &self->clip.bounds))
    {
      if (!sit_rect_subtract (&data->opaque, &self->clip.bounds, &data->opaque))
        data->opaque = GRAPHENE_RECT_INIT (0, 0, 0, 0);
    }

  if (!sit_rect_is_empty (&child_data.opaque) &&
      sit_rounded_rect_get_largest_cover (&self->clip, &child_data.opaque, &child_data.opaque))
    {
      if (sit_rect_is_empty (&data->opaque))
        data->opaque = child_data.opaque;
      else
        sit_rect_coverage (&data->opaque, &child_data.opaque, &data->opaque);
    }
}

static SitRenderNode **
sit_rounded_clip_node_get_children (SitRenderNode *node,
                                    gsize         *n_children)
{
  SitRoundedClipNode *self = (SitRoundedClipNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static SitRenderNode *
sit_rounded_clip_node_replay (SitRenderNode   *node,
                              SitRenderReplay *replay)
{
  SitRoundedClipNode *self = (SitRoundedClipNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_rounded_clip_node_new (child, &self->clip);

  sit_render_node_unref (child);

  return result;
}

static void
sit_rounded_clip_node_class_init (gpointer g_class,
                                  gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_ROUNDED_CLIP_NODE;

  node_class->finalize = sit_rounded_clip_node_finalize;
  node_class->draw = sit_rounded_clip_node_draw;
  node_class->diff = sit_rounded_clip_node_diff;
  node_class->get_children = sit_rounded_clip_node_get_children;
  node_class->replay = sit_rounded_clip_node_replay;
  node_class->render_opacity = sit_rounded_clip_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitRoundedClipNode, sit_rounded_clip_node)

/**
 * sit_rounded_clip_node_new:
 * @child: The node to draw
 * @clip: The clip to apply
 *
 * Creates a `SitRenderNode` that will clip the @child to the area
 * given by @clip.
 *
 * Returns: (transfer full) (type SitRoundedClipNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_rounded_clip_node_new (SitRenderNode         *child,
                           const SitRoundedRect  *clip)
{
  SitRoundedClipNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (clip != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_ROUNDED_CLIP_NODE);
  node = (SitRenderNode *) self;

  self->child = sit_render_node_ref (child);
  sit_rounded_rect_init_copy (&self->clip, clip);

  if (!sit_rect_intersection (&self->clip.bounds, &child->bounds, &node->bounds))
    node->bounds = GRAPHENE_RECT_INIT (0, 0, 0, 0);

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
 * sit_rounded_clip_node_get_child:
 * @node: (type SitRoundedClipNode): a rounded clip `SitRenderNode`
 *
 * Gets the child node that is getting clipped by the given @node.
 *
 * Returns: (transfer none): The child that is getting clipped
 **/
SitRenderNode *
sit_rounded_clip_node_get_child (const SitRenderNode *node)
{
  const SitRoundedClipNode *self = (const SitRoundedClipNode *) node;

  return self->child;
}

/**
 * sit_rounded_clip_node_get_clip:
 * @node: (type SitRoundedClipNode): a rounded clip `SitRenderNode`
 *
 * Retrieves the rounded rectangle used to clip the contents of the @node.
 *
 * Returns: (transfer none): a rounded rectangle
 */
const SitRoundedRect *
sit_rounded_clip_node_get_clip (const SitRenderNode *node)
{
  const SitRoundedClipNode *self = (const SitRoundedClipNode *) node;

  return &self->clip;
}
