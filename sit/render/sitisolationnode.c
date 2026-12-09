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

#include "sitisolationnodeprivate.h"

#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitIsolationNode:
 *
 * A render node that isolates its child from surrounding rendernodes.
 *
 * Since: 4.22
 */
struct _SitIsolationNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitIsolation isolations;
};

static gboolean
sit_isolation_node_is_isolating (SitIsolationNode *self,
                                 SitIsolation      feature)
{
  return (self->isolations & feature) == feature;
}

static void
sit_isolation_node_finalize (SitRenderNode *node)
{
  SitIsolationNode *self = (SitIsolationNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_ISOLATION_NODE));

  sit_render_node_unref (self->child);

  parent_class->finalize (node);
}

static void
sit_isolation_node_draw (SitRenderNode *node,
                         cairo_t       *cr,
                         SitCairoData  *data)
{
  SitIsolationNode *self = (SitIsolationNode *) node;

  if (sit_isolation_node_is_isolating (self, SIT_ISOLATION_BACKGROUND))
    {
      sit_cairo_rectangle_snap_to_grid (cr, &node->bounds);
      cairo_clip (cr);
      cairo_push_group (cr);
    }

  sit_render_node_draw_full (self->child, cr, data);

  if (sit_isolation_node_is_isolating (self, SIT_ISOLATION_BACKGROUND))
    {
      cairo_pop_group_to_source (cr);
      cairo_paint (cr);
    }
}

static void
sit_isolation_node_diff (SitRenderNode *node1,
                         SitRenderNode *node2,
                         SitDiffData   *data)
{
  SitIsolationNode *self1 = (SitIsolationNode *) node1;
  SitIsolationNode *self2 = (SitIsolationNode *) node2;
  SitDiffData child_data = {
    .surface = data->surface
  };

  if (self1->isolations != self2->isolations)
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  if (sit_isolation_node_is_isolating (self1, SIT_ISOLATION_BACKGROUND))
    child_data.region = cairo_region_create ();
  else
    child_data.region = data->region;

  if (sit_isolation_node_is_isolating (self1, SIT_ISOLATION_COPY_PASTE))
    child_data.copies = NULL;
  else
    child_data.copies = data->copies;

  sit_render_node_diff (self1->child, self2->child, &child_data);

  if (sit_isolation_node_is_isolating (self1, SIT_ISOLATION_BACKGROUND))
    {
      cairo_region_union (data->region, child_data.region);
      cairo_region_destroy (child_data.region);
    }
}

static SitRenderNode **
sit_isolation_node_get_children (SitRenderNode *node,
                                 gsize         *n_children)
{
  SitIsolationNode *self = (SitIsolationNode *) node;

  *n_children = 1;

  return &self->child;
}

static void
sit_isolation_node_render_opacity (SitRenderNode  *node,
                                   SitOpacityData *data)
{
  SitIsolationNode *self = (SitIsolationNode *) node;
  SitOpacityData child_data = SIT_OPACITY_DATA_INIT_EMPTY (NULL);

  if (!sit_isolation_node_is_isolating (self, SIT_ISOLATION_BACKGROUND))
    child_data.opaque = data->opaque;

  if (!sit_isolation_node_is_isolating (self, SIT_ISOLATION_COPY_PASTE))
    child_data.copies = data->copies;

  sit_render_node_render_opacity (self->child, &child_data);

  if (sit_isolation_node_is_isolating (self, SIT_ISOLATION_BACKGROUND))
    {
      if (sit_rect_is_empty (&data->opaque))
        data->opaque = child_data.opaque;
      else
        sit_rect_coverage (&data->opaque, &child_data.opaque, &data->opaque);
    }
  else
    {
      data->opaque = child_data.opaque;
    }
}

static SitRenderNode *
sit_isolation_node_replay (SitRenderNode   *node,
                           SitRenderReplay *replay)
{
  SitIsolationNode *self = (SitIsolationNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_isolation_node_new (child, self->isolations);

  sit_render_node_unref (child);

  return result;
}

static void
sit_isolation_node_class_init (gpointer g_class,
                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_ISOLATION_NODE;

  node_class->finalize = sit_isolation_node_finalize;
  node_class->draw = sit_isolation_node_draw;
  node_class->diff = sit_isolation_node_diff;
  node_class->get_children = sit_isolation_node_get_children;
  node_class->replay = sit_isolation_node_replay;
  node_class->render_opacity = sit_isolation_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitIsolationNode, sit_isolation_node)

/**
 * sit_isolation_node_new:
 * @child: The child
 * @isolations: features to isolate
 *
 * Creates a `SitRenderNode` that isolates the drawing operations of
 * the child from surrounding ones.
 *
 * You can express "everything but these flags" in a forward compatible
 * way by using bit math:
 * `SIT_ISOLATION_ALL & ~(SIT_ISOLATION_BACKGROUND | SIT_ISOLATION_COPY_PASTE)`
 * will isolate everything but background and copy/paste.
 *
 * For the available isolations, see [flags@Sit.Isolation].
 *
 * Returns: (transfer full) (type SitIsolationNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_isolation_node_new (SitRenderNode *child,
                        SitIsolation   isolations)
{
  SitIsolationNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  self = sit_render_node_alloc (SIT_TYPE_ISOLATION_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = child->fully_opaque;

  self->child = sit_render_node_ref (child);
  self->isolations = isolations;

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  if (!sit_isolation_node_is_isolating (self, SIT_ISOLATION_BACKGROUND))
    {
      node->clears_background = sit_render_node_clears_background (child);
      node->copy_mode = sit_render_node_get_copy_mode (child);
    }
  if (!sit_isolation_node_is_isolating (self, SIT_ISOLATION_COPY_PASTE))
    node->contains_paste_node = sit_render_node_contains_paste_node (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  return node;
}

/**
 * sit_isolation_node_get_child:
 * @node: (type SitIsolationNode): an isolation `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_isolation_node_get_child (const SitRenderNode *node)
{
  const SitIsolationNode *self = (const SitIsolationNode *) node;

  return self->child;
}

/**
 * sit_isolation_node_get_isolations:
 * @node: (type SitIsolationNode): an isolation `SitRenderNode`
 *
 * Gets the isolation features that are enforced by this node.
 *
 * Returns: the isolation features
 *
 * Since: 4.22
 **/
SitIsolation
sit_isolation_node_get_isolations (const SitRenderNode *node)
{
  const SitIsolationNode *self = (const SitIsolationNode *) node;

  return self->isolations;
}

SitIsolation
sit_isolation_features_simplify_for_node (SitIsolation   features,
                                          SitRenderNode *node)
{
  SitIsolation result;

  result = 0;

  if (features & SIT_ISOLATION_BACKGROUND)
    {
      if (sit_render_node_clears_background (node) ||
          sit_render_node_get_copy_mode (node) != SIT_COPY_NONE)
        result |= SIT_ISOLATION_BACKGROUND;
    }

  if (features & SIT_ISOLATION_COPY_PASTE)
    {
      if (sit_render_node_contains_paste_node (node))
        result |= SIT_ISOLATION_COPY_PASTE;
    }

  return result;
}

