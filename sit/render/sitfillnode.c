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

#include "sitfillnode.h"

#include "sitcolornodeprivate.h"
#include "sitpath.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include <sit/display/sitcairoprivate.h>

/**
 * SitFillNode:
 *
 * A render node filling the area given by [struct@Sit.Path]
 * and [enum@Sit.FillRule] with the child node.
 *
 * Since: 4.14
 */

struct _SitFillNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitPath *path;
  SitFillRule fill_rule;
};

static void
sit_fill_node_finalize (SitRenderNode *node)
{
  SitFillNode *self = (SitFillNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_FILL_NODE));

  sit_render_node_unref (self->child);
  sit_path_unref (self->path);

  parent_class->finalize (node);
}

static void
sit_fill_node_draw (SitRenderNode *node,
                    cairo_t       *cr,
                    SitCairoData  *data)
{
  SitFillNode *self = (SitFillNode *) node;

  switch (self->fill_rule)
  {
    case SIT_FILL_RULE_WINDING:
      cairo_set_fill_rule (cr, CAIRO_FILL_RULE_WINDING);
      break;
    case SIT_FILL_RULE_EVEN_ODD:
      cairo_set_fill_rule (cr, CAIRO_FILL_RULE_EVEN_ODD);
      break;
    default:
      g_assert_not_reached ();
      break;
  }
  sit_path_to_cairo (self->path, cr);
  if (sit_render_node_get_node_type (self->child) == SIT_COLOR_NODE &&
      sit_rect_contains_rect (&self->child->bounds, &node->bounds))
    {
      sit_cairo_set_source_rgba_ccs (cr, data->ccs, sit_color_node_get_color (self->child));
      cairo_fill (cr);
    }
  else
    {
      cairo_clip (cr);
      sit_render_node_draw_full (self->child, cr, data);
    }
}

static void
sit_fill_node_diff (SitRenderNode *node1,
                    SitRenderNode *node2,
                    SitDiffData   *data)
{
  SitFillNode *self1 = (SitFillNode *) node1;
  SitFillNode *self2 = (SitFillNode *) node2;

  if (self1->path == self2->path)
    {
      cairo_region_t *save;
      cairo_rectangle_int_t clip_rect;

      save = cairo_region_copy (data->region);
      sit_render_node_diff (self1->child, self2->child, data);
      sit_rect_to_cairo_grow (&node1->bounds, &clip_rect);
      cairo_region_intersect_rectangle (data->region, &clip_rect);
      cairo_region_union (data->region, save);
      cairo_region_destroy (save);
    }
  else
    {
      sit_render_node_diff_impossible (node1, node2, data);
    }
}

static SitRenderNode **
sit_fill_node_get_children (SitRenderNode *node,
                            gsize         *n_children)
{
  SitFillNode *self = (SitFillNode *) node;

  *n_children = 1;

  return &self->child;
}

static SitRenderNode *
sit_fill_node_replay (SitRenderNode   *node,
                      SitRenderReplay *replay)
{
  SitFillNode *self = (SitFillNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_fill_node_new (child, self->path, self->fill_rule);

  sit_render_node_unref (child);

  return result;
}

static void
sit_fill_node_class_init (gpointer g_class,
                          gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_FILL_NODE;

  node_class->finalize = sit_fill_node_finalize;
  node_class->draw = sit_fill_node_draw;
  node_class->diff = sit_fill_node_diff;
  node_class->get_children = sit_fill_node_get_children;
  node_class->replay = sit_fill_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitFillNode, sit_fill_node)

/**
 * sit_fill_node_new:
 * @child: The node to fill the area with
 * @path: The path describing the area to fill
 * @fill_rule: The fill rule to use
 *
 * Creates a `SitRenderNode` that will fill the @child in the area
 * given by @path and @fill_rule.
 *
 * Returns: (transfer none) (type SitFillNode): A new `SitRenderNode`
 *
 * Since: 4.14
 */
SitRenderNode *
sit_fill_node_new (SitRenderNode *child,
                   SitPath       *path,
                   SitFillRule    fill_rule)
{
  SitFillNode *self;
  SitRenderNode *node;
  graphene_rect_t path_bounds;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (path != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_FILL_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);

  self->child = sit_render_node_ref (child);
  self->path = sit_path_ref (path);
  self->fill_rule = fill_rule;

  if (!sit_path_get_bounds (path, &path_bounds) || 
      !sit_rect_intersection (&path_bounds, &child->bounds, &node->bounds))
    node->bounds = GRAPHENE_RECT_INIT (0, 0, 0, 0);

  return node;
}

/**
 * sit_fill_node_get_child:
 * @node: (type SitFillNode): a fill `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): The child that is getting drawn
 *
 * Since: 4.14
 */
SitRenderNode *
sit_fill_node_get_child (const SitRenderNode *node)
{
  const SitFillNode *self = (const SitFillNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_FILL_NODE), NULL);

  return self->child;
}

/**
 * sit_fill_node_get_path:
 * @node: (type SitFillNode): a fill `SitRenderNode`
 *
 * Retrieves the path used to describe the area filled with the contents of
 * the @node.
 *
 * Returns: (transfer none): a `SitPath`
 *
 * Since: 4.14
 */
SitPath *
sit_fill_node_get_path (const SitRenderNode *node)
{
  const SitFillNode *self = (const SitFillNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_FILL_NODE), NULL);

  return self->path;
}

/**
 * sit_fill_node_get_fill_rule:
 * @node: (type SitFillNode): a fill `SitRenderNode`
 *
 * Retrieves the fill rule used to determine how the path is filled.
 *
 * Returns: a `SitFillRule`
 *
 * Since: 4.14
 */
SitFillRule
sit_fill_node_get_fill_rule (const SitRenderNode *node)
{
  const SitFillNode *self = (const SitFillNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_FILL_NODE), SIT_FILL_RULE_WINDING);

  return self->fill_rule;
}

