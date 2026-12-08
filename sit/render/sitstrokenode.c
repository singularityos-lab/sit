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

#include "sitstrokenode.h"

#include "sitcolornodeprivate.h"
#include "sitrendernodeprivate.h"
#include "sitpathprivate.h"
#include "sitcontourprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"
#include "sitstrokeprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitStrokeNode:
 *
 * A render node that will fill the area determined by stroking the the given
 * [struct@Sit.Path] using the [struct@Sit.Stroke] attributes.
 *
 * Since: 4.14
 */

struct _SitStrokeNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitPath *path;
  SitStroke stroke;
};

static void
sit_stroke_node_finalize (SitRenderNode *node)
{
  SitStrokeNode *self = (SitStrokeNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_STROKE_NODE));

  sit_render_node_unref (self->child);
  sit_path_unref (self->path);
  sit_stroke_clear (&self->stroke);

  parent_class->finalize (node);
}

void
sit_cairo_stroke_path (cairo_t   *cr,
                       SitPath   *path,
                       SitStroke *stroke)
{
  sit_stroke_to_cairo (stroke, cr);
  sit_path_to_cairo (path, cr);
  cairo_stroke (cr);

  /* Cairo draws caps for zero-length subpaths with round caps,
   * but not square. So we do it ourselves.
   */
  if (sit_stroke_get_line_cap (stroke) == SIT_LINE_CAP_SQUARE)
    {
      double width = sit_stroke_get_line_width (stroke);

      for (size_t i = 0; i < sit_path_get_n_contours (path); i++)
        {
          const SitContour *c = sit_path_get_contour (path, i);

          if ((sit_contour_get_flags (c) & SIT_PATH_ZERO_LENGTH) != 0)
            {
              SitPathPoint point = { .contour = i, .idx = 0, .t = 0 };
              graphene_point_t p;

              sit_contour_get_position (c, &point, &p);
              cairo_rectangle (cr,
                               p.x - width / 2,
                               p.y - width / 2,
                               width,
                               width);
              cairo_fill (cr);
            }
        }
    }
}

static void
sit_stroke_node_draw (SitRenderNode *node,
                      cairo_t       *cr,
                      SitCairoData  *data)
{
  SitStrokeNode *self = (SitStrokeNode *) node;

  if (sit_render_node_get_node_type (self->child) == SIT_COLOR_NODE &&
      sit_rect_contains_rect (&self->child->bounds, &node->bounds))
    {
      sit_cairo_set_source_rgba_ccs (cr, data->ccs, sit_color_node_get_color (self->child));
    }
  else
    {
      sit_cairo_rectangle_snap_to_grid (cr, &self->child->bounds);
      cairo_clip (cr);
      if (sit_cairo_is_all_clipped (cr))
        return;

      cairo_push_group (cr);
      sit_render_node_draw_full (self->child, cr, data);
      cairo_pop_group_to_source (cr);
    }

  sit_cairo_stroke_path (cr, self->path, &self->stroke);
}

static void
sit_stroke_node_diff (SitRenderNode *node1,
                      SitRenderNode *node2,
                      SitDiffData   *data)
{
  SitStrokeNode *self1 = (SitStrokeNode *) node1;
  SitStrokeNode *self2 = (SitStrokeNode *) node2;

  if (self1->path == self2->path &&
      sit_stroke_equal (&self1->stroke, &self2->stroke))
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
sit_stroke_node_get_children (SitRenderNode *node,
                              gsize         *n_children)
{
  SitStrokeNode *self = (SitStrokeNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static SitRenderNode *
sit_stroke_node_replay (SitRenderNode   *node,
                        SitRenderReplay *replay)
{
  SitStrokeNode *self = (SitStrokeNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_stroke_node_new (child, self->path, &self->stroke);

  sit_render_node_unref (child);

  return result;
}

static void
sit_stroke_node_class_init (gpointer g_class,
                            gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_STROKE_NODE;

  node_class->finalize = sit_stroke_node_finalize;
  node_class->draw = sit_stroke_node_draw;
  node_class->diff = sit_stroke_node_diff;
  node_class->get_children = sit_stroke_node_get_children;
  node_class->replay = sit_stroke_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitStrokeNode, sit_stroke_node)

/**
 * sit_stroke_node_new:
 * @child: The node to stroke the area with
 * @path: (transfer none): The path describing the area to stroke
 * @stroke: (transfer none): The stroke attributes to use
 *
 * Creates a #SitRenderNode that will fill the outline generated by stroking
 * the given @path using the attributes defined in @stroke.
 *
 * The area is filled with @child.
 *
 * SIT aims to follow the SVG semantics for stroking paths.
 * E.g. zero-length contours will get round or square line
 * caps drawn, regardless whether they are closed or not.
 *
 * Returns: (transfer none) (type SitStrokeNode): A new #SitRenderNode
 *
 * Since: 4.14
 */
SitRenderNode *
sit_stroke_node_new (SitRenderNode   *child,
                     SitPath         *path,
                     const SitStroke *stroke)
{
  SitStrokeNode *self;
  SitRenderNode *node;
  graphene_rect_t stroke_bounds;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (path != NULL, NULL);
  g_return_val_if_fail (stroke != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_STROKE_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);

  self->child = sit_render_node_ref (child);
  self->path = sit_path_ref (path);
  self->stroke = SIT_STROKE_INIT_COPY (stroke);

  if (!sit_path_get_stroke_bounds (self->path, &self->stroke, &stroke_bounds) ||
      !sit_rect_intersection (&stroke_bounds, &child->bounds, &node->bounds))
    node->bounds = GRAPHENE_RECT_INIT (0, 0, 0, 0);

  return node;
}

/**
 * sit_stroke_node_get_child:
 * @node: (type SitStrokeNode): a stroke #SitRenderNode
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): The child that is getting drawn
 *
 * Since: 4.14
 */
SitRenderNode *
sit_stroke_node_get_child (const SitRenderNode *node)
{
  const SitStrokeNode *self = (const SitStrokeNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_STROKE_NODE), NULL);

  return self->child;
}

/**
 * sit_stroke_node_get_path:
 * @node: (type SitStrokeNode): a stroke #SitRenderNode
 *
 * Retrieves the path that will be stroked with the contents of
 * the @node.
 *
 * Returns: (transfer none): a #SitPath
 *
 * Since: 4.14
 */
SitPath *
sit_stroke_node_get_path (const SitRenderNode *node)
{
  const SitStrokeNode *self = (const SitStrokeNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_STROKE_NODE), NULL);

  return self->path;
}

/**
 * sit_stroke_node_get_stroke:
 * @node: (type SitStrokeNode): a stroke #SitRenderNode
 *
 * Retrieves the stroke attributes used in this @node.
 *
 * Returns: a #SitStroke
 *
 * Since: 4.14
 */
const SitStroke *
sit_stroke_node_get_stroke (const SitRenderNode *node)
{
  const SitStrokeNode *self = (const SitStrokeNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_STROKE_NODE), NULL);

  return &self->stroke;
}

