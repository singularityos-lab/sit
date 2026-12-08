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

#include "sitcrossfadenode.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"
#include "sit/display/sitcairoprivate.h"
#include "sitopacitynode.h"

#include "sitrendernodeprivate.h"

/**
 * SitCrossFadeNode:
 *
 * A render node cross fading between two child nodes.
 */
struct _SitCrossFadeNode
{
  SitRenderNode render_node;

  union {
    SitRenderNode *children[2];
    struct {
      SitRenderNode *start;
      SitRenderNode *end;
    };
  };
  float          progress;
};

static void
sit_cross_fade_node_finalize (SitRenderNode *node)
{
  SitCrossFadeNode *self = (SitCrossFadeNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_CROSS_FADE_NODE));

  sit_render_node_unref (self->start);
  sit_render_node_unref (self->end);

  parent_class->finalize (node);
}

static void
sit_cross_fade_node_draw (SitRenderNode *node,
                          cairo_t       *cr,
                          SitCairoData  *data)
{
  SitCrossFadeNode *self = (SitCrossFadeNode *) node;

  if (sit_cairo_is_all_clipped (cr))
    return;

  cairo_push_group_with_content (cr, CAIRO_CONTENT_COLOR_ALPHA);
  sit_render_node_draw_full (self->start, cr, data);

  cairo_push_group_with_content (cr, CAIRO_CONTENT_COLOR_ALPHA);
  sit_render_node_draw_full (self->end, cr, data);

  cairo_pop_group_to_source (cr);
  cairo_set_operator (cr, CAIRO_OPERATOR_SOURCE);
  cairo_paint_with_alpha (cr, self->progress);

  cairo_pop_group_to_source (cr); /* resets operator */
  cairo_paint (cr);
}

static void
sit_cross_fade_node_diff (SitRenderNode *node1,
                          SitRenderNode *node2,
                          SitDiffData   *data)
{
  SitCrossFadeNode *self1 = (SitCrossFadeNode *) node1;
  SitCrossFadeNode *self2 = (SitCrossFadeNode *) node2;

  if (self1->progress == self2->progress)
    {
      sit_render_node_diff (self1->start, self2->start, data);
      sit_render_node_diff (self1->end, self2->end, data);
      return;
    }

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode **
sit_cross_fade_node_get_children (SitRenderNode *node,
                                  gsize         *n_children)
{
  SitCrossFadeNode *self = (SitCrossFadeNode *) node;

  *n_children = G_N_ELEMENTS (self->children);

  return self->children;
}

static SitRenderNode *
sit_cross_fade_node_replay (SitRenderNode   *node,
                            SitRenderReplay *replay)
{
  SitCrossFadeNode *self = (SitCrossFadeNode *) node;
  SitRenderNode *result, *start, *end;

  start = sit_render_replay_filter_node (replay, self->start);
  end = sit_render_replay_filter_node (replay, self->end);

  if (start == NULL)
    {
      if (end == NULL)
        return NULL;

      result = sit_opacity_node_new (end, self->progress);
    }
  else if (end == NULL)
    {
      result = sit_opacity_node_new (start, 1.0 - self->progress);
    }
  else if (start == self->start && end == self->end)
    {
      result = sit_render_node_ref (node);
    }
  else
    {
      result = sit_cross_fade_node_new (start, end, self->progress);
    }

  g_clear_pointer (&start, sit_render_node_unref);
  g_clear_pointer (&end, sit_render_node_unref);

  return result;
}

static void
sit_cross_fade_node_render_opacity (SitRenderNode  *node,
                                    SitOpacityData *data)
{
  SitCrossFadeNode *self = (SitCrossFadeNode *) node;
  SitOpacityData start_data = SIT_OPACITY_DATA_INIT_EMPTY (data->copies);
  SitOpacityData end_data = SIT_OPACITY_DATA_INIT_EMPTY (data->copies);
  graphene_rect_t intersect;

  sit_render_node_render_opacity (self->start, &start_data);
  sit_render_node_render_opacity (self->end, &end_data);

  if (sit_rect_intersection (&start_data.opaque, &end_data.opaque, &intersect))
    {
      if (sit_rect_is_empty (&data->opaque))
        data->opaque = intersect;
      else
        sit_rect_coverage (&data->opaque, &intersect, &data->opaque);
    }
}

static void
sit_cross_fade_node_class_init (gpointer g_class,
                                gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_CROSS_FADE_NODE;

  node_class->finalize = sit_cross_fade_node_finalize;
  node_class->draw = sit_cross_fade_node_draw;
  node_class->diff = sit_cross_fade_node_diff;
  node_class->get_children = sit_cross_fade_node_get_children;
  node_class->replay = sit_cross_fade_node_replay;
  node_class->render_opacity = sit_cross_fade_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitCrossFadeNode, sit_cross_fade_node)

/**
 * sit_cross_fade_node_new:
 * @start: The start node to be drawn
 * @end: The node to be cross_fadeed onto the @start node
 * @progress: How far the fade has progressed from start to end. The value will
 *     be clamped to the range [0 ... 1]
 *
 * Creates a `SitRenderNode` that will do a cross-fade between @start and @end.
 *
 * Returns: (transfer full) (type SitCrossFadeNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_cross_fade_node_new (SitRenderNode *start,
                         SitRenderNode *end,
                         float          progress)
{
  SitCrossFadeNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (start), NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (end), NULL);

  self = sit_render_node_alloc (SIT_TYPE_CROSS_FADE_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = start->fully_opaque && end->fully_opaque &&
    sit_rect_equal (&start->bounds, &end->bounds);

  self->start = sit_render_node_ref (start);
  self->end = sit_render_node_ref (end);
  self->progress = CLAMP (progress, 0.0, 1.0);

  graphene_rect_union (&start->bounds, &end->bounds, &node->bounds);

  node->preferred_depth = sit_memory_depth_merge (sit_render_node_get_preferred_depth (start),
                                                  sit_render_node_get_preferred_depth (end));
  node->is_hdr = sit_render_node_is_hdr (start) ||
                 sit_render_node_is_hdr (end);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (start) ||
                                   sit_render_node_contains_subsurface_node (end);
  node->contains_paste_node = sit_render_node_contains_paste_node (start) ||
                              sit_render_node_contains_paste_node (end);

  return node;
}

/**
 * sit_cross_fade_node_get_start_child:
 * @node: (type SitCrossFadeNode): a cross-fading `SitRenderNode`
 *
 * Retrieves the child `SitRenderNode` at the beginning of the cross-fade.
 *
 * Returns: (transfer none): a `SitRenderNode`
 */
SitRenderNode *
sit_cross_fade_node_get_start_child (const SitRenderNode *node)
{
  const SitCrossFadeNode *self = (const SitCrossFadeNode *) node;

  return self->start;
}

/**
 * sit_cross_fade_node_get_end_child:
 * @node: (type SitCrossFadeNode): a cross-fading `SitRenderNode`
 *
 * Retrieves the child `SitRenderNode` at the end of the cross-fade.
 *
 * Returns: (transfer none): a `SitRenderNode`
 */
SitRenderNode *
sit_cross_fade_node_get_end_child (const SitRenderNode *node)
{
  const SitCrossFadeNode *self = (const SitCrossFadeNode *) node;

  return self->end;
}

/**
 * sit_cross_fade_node_get_progress:
 * @node: (type SitCrossFadeNode): a cross-fading `SitRenderNode`
 *
 * Retrieves the progress value of the cross fade.
 *
 * Returns: the progress value, between 0 and 1
 */
float
sit_cross_fade_node_get_progress (const SitRenderNode *node)
{
  const SitCrossFadeNode *self = (const SitCrossFadeNode *) node;

  return self->progress;
}
