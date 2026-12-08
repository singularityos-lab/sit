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

#include "sitcaironodeprivate.h"

#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitCairoNode:
 *
 * A render node for a Cairo surface.
 */
struct _SitCairoNode
{
  SitRenderNode render_node;

  cairo_surface_t *surface;
};

static void
sit_cairo_node_finalize (SitRenderNode *node)
{
  SitCairoNode *self = (SitCairoNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_CAIRO_NODE));

  if (self->surface)
    cairo_surface_destroy (self->surface);

  parent_class->finalize (node);
}

static void
sit_cairo_node_draw (SitRenderNode *node,
                     cairo_t       *cr,
                     SitCairoData  *data)
{
  SitCairoNode *self = (SitCairoNode *) node;

  if (self->surface == NULL)
    return;

  if (sit_color_state_equal (data->ccs, SIT_COLOR_STATE_SRGB))
    {
      cairo_set_source_surface (cr, self->surface, 0, 0);
      cairo_paint (cr);
    }
  else
    {
      cairo_save (cr);
      sit_cairo_rect (cr, &node->bounds);
      cairo_clip (cr);
      cairo_push_group (cr);

      cairo_set_source_surface (cr, self->surface, 0, 0);
      cairo_paint (cr);
      sit_cairo_surface_convert_color_state (cairo_get_group_target (cr),
                                             SIT_COLOR_STATE_SRGB,
                                             data->ccs);
      cairo_pop_group_to_source (cr);
      cairo_paint (cr);
      cairo_restore (cr);
    }
}

static SitRenderNode *
sit_cairo_node_replay (SitRenderNode   *node,
                       SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

static void
sit_cairo_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_CAIRO_NODE;

  node_class->finalize = sit_cairo_node_finalize;
  node_class->draw = sit_cairo_node_draw;
  node_class->replay = sit_cairo_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitCairoNode, sit_cairo_node)

/**
 * sit_cairo_node_get_surface:
 * @node: (type SitCairoNode): a `SitRenderNode` for a Cairo surface
 *
 * Retrieves the Cairo surface used by the render node.
 *
 * Returns: (transfer none): a Cairo surface
 */
cairo_surface_t *
sit_cairo_node_get_surface (SitRenderNode *node)
{
  SitCairoNode *self = (SitCairoNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_CAIRO_NODE), NULL);

  return self->surface;
}

void
sit_cairo_node_set_surface (SitRenderNode   *node,
                            cairo_surface_t *surface)
{
  SitCairoNode *self = (SitCairoNode *) node;

  g_return_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_CAIRO_NODE));
  g_return_if_fail (self->surface == NULL);

  self->surface = cairo_surface_reference (surface);
}

/**
 * sit_cairo_node_new:
 * @bounds: the rectangle to render to
 *
 * Creates a `SitRenderNode` that will render a cairo surface
 * into the area given by @bounds.
 *
 * You can draw to the cairo surface using [method@Sit.CairoNode.get_draw_context].
 *
 * Returns: (transfer full) (type SitCairoNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_cairo_node_new (const graphene_rect_t *bounds)
{
  SitCairoNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_CAIRO_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = sit_color_state_get_depth (SIT_COLOR_STATE_SRGB);

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);

  return node;
}

/**
 * sit_cairo_node_get_draw_context:
 * @node: (type SitCairoNode): a `SitRenderNode` for a Cairo surface
 *
 * Creates a Cairo context for drawing using the surface associated
 * to the render node.
 *
 * If no surface exists yet, a surface will be created optimized for
 * rendering to @renderer.
 *
 * Returns: (transfer full): a Cairo context used for drawing; use
 *   cairo_destroy() when done drawing
 */
cairo_t *
sit_cairo_node_get_draw_context (SitRenderNode *node)
{
  SitCairoNode *self = (SitCairoNode *) node;
  int width, height;
  cairo_t *res;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_CAIRO_NODE), NULL);

  width = ceilf (node->bounds.size.width);
  height = ceilf (node->bounds.size.height);

  if (width <= 0 || height <= 0)
    {
      cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 0, 0);
      res = cairo_create (surface);
      cairo_surface_destroy (surface);
    }
  else if (self->surface == NULL)
    {
      self->surface = cairo_recording_surface_create (CAIRO_CONTENT_COLOR_ALPHA,
                                                      &(cairo_rectangle_t) {
                                                          node->bounds.origin.x,
                                                          node->bounds.origin.y,
                                                          node->bounds.size.width,
                                                          node->bounds.size.height
                                                      });
      res = cairo_create (self->surface);
    }
  else
    {
      res = cairo_create (self->surface);
    }

  sit_cairo_rect (res, &node->bounds);
  cairo_clip (res);

  return res;
}

