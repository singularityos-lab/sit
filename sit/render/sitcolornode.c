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

#include "sitcolornodeprivate.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"

#include "sit/display/sitcairoprivate.h"
#include "sit/display/sitcolorprivate.h"

/**
 * SitColorNode:
 *
 * A render node for a solid color.
 */
struct _SitColorNode
{
  SitRenderNode render_node;
  SitColor color;
};

static void
sit_color_node_finalize (SitRenderNode *node)
{
  SitColorNode *self = (SitColorNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_COLOR_NODE));

  sit_color_finish (&self->color);

  parent_class->finalize (node);
}

static void
sit_color_node_draw (SitRenderNode *node,
                     cairo_t       *cr,
                     SitCairoData  *data)
{
  SitColorNode *self = (SitColorNode *) node;

  sit_cairo_set_source_color (cr, data->ccs, &self->color);
  sit_cairo_rect (cr, &node->bounds);
  cairo_fill (cr);
}

static void
sit_color_node_diff (SitRenderNode *node1,
                     SitRenderNode *node2,
                     SitDiffData   *data)
{
  SitColorNode *self1 = (SitColorNode *) node1;
  SitColorNode *self2 = (SitColorNode *) node2;

  if (sit_rect_equal (&node1->bounds, &node2->bounds) &&
      sit_color_equal (&self1->color, &self2->color))
    return;

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode *
sit_color_node_replay (SitRenderNode   *node,
                       SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

static void
sit_color_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_COLOR_NODE;

  node_class->finalize = sit_color_node_finalize;
  node_class->draw = sit_color_node_draw;
  node_class->diff = sit_color_node_diff;
  node_class->replay = sit_color_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitColorNode, sit_color_node)

/**
 * sit_color_node_get_color:
 * @node: (type SitColorNode): a `SitRenderNode`
 *
 * Retrieves the color of the given @node.
 *
 * The value returned by this function will not be correct
 * if the render node was created for a non-sRGB color.
 *
 * Returns: (transfer none): the color of the node
 */
const SitRGBA *
sit_color_node_get_color (const SitRenderNode *node)
{
  SitColorNode *self = (SitColorNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_COLOR_NODE), NULL);

  /* NOTE: This is only correct for nodes with sRGB colors */
  return (const SitRGBA *) &self->color.values;
}

/*< private >
 * sit_color_node_get_sit_color:
 * @node: (type SitColorNode): a `SitRenderNode`
 *
 * Retrieves the color of the given @node.
 *
 * Returns: (transfer none): the color of the node
 */
const SitColor *
sit_color_node_get_sit_color (const SitRenderNode *node)
{
  SitColorNode *self = (SitColorNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_COLOR_NODE), NULL);

  return &self->color;
}

/**
 * sit_color_node_new:
 * @rgba: a `SitRGBA` specifying a color
 * @bounds: the rectangle to render the color into
 *
 * Creates a `SitRenderNode` that will render the color specified by @rgba into
 * the area given by @bounds.
 *
 * Returns: (transfer full) (type SitColorNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_color_node_new (const SitRGBA         *rgba,
                    const graphene_rect_t *bounds)
{
  SitColor color;
  SitRenderNode *node;

  sit_color_init_from_rgba (&color, rgba);
  node = sit_color_node_new2 (&color, bounds);
  sit_color_finish (&color);

  return node;
}

/*< private >
 * sit_color_node_new2:
 * @color: a `SitColor` specifying a color
 * @bounds: the rectangle to render the color into
 *
 * Creates a `SitRenderNode` that will render the color specified by @color
 * into the area given by @bounds.
 *
 * Returns: (transfer full) (type SitColorNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_color_node_new2 (const SitColor        *color,
                     const graphene_rect_t *bounds)
{
  SitColorNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (color != NULL, NULL);
  g_return_val_if_fail (bounds != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_COLOR_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = sit_color_is_opaque (color);
  node->preferred_depth = SIT_MEMORY_NONE;
  node->is_hdr = !sit_color_is_srgb (color);

  sit_color_init_copy (&self->color, color);

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);

  return node;
}

