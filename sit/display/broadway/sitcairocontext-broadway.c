/* SIT - The GIMP Drawing Kit
 *
 * Copyright © 2018  Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitdisplayconfig.h"

#include "sitcairocontext-broadway.h"
#include "sittextureprivate.h"
#include "sitdisplayprivate-broadway.h"

G_DEFINE_TYPE (SitBroadwayCairoContext, sit_broadway_cairo_context, SIT_TYPE_CAIRO_CONTEXT)

static void
sit_broadway_cairo_context_dispose (GObject *object)
{
  G_OBJECT_CLASS (sit_broadway_cairo_context_parent_class)->dispose (object);
}

static void
sit_broadway_cairo_context_begin_frame (SitDrawContext  *draw_context,
                                        gpointer         context_data,
                                        SitMemoryDepth   depth,
                                        cairo_region_t  *region,
                                        SitColorState  **out_color_state,
                                        SitMemoryDepth  *out_depth)
{
  SitBroadwayCairoContext *self = SIT_BROADWAY_CAIRO_CONTEXT (draw_context);
  cairo_t *cr;
  cairo_region_t *repaint_region;
  guint width, height;

  sit_draw_context_get_buffer_size (draw_context, &width, &height);
  self->paint_surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  repaint_region = cairo_region_create_rectangle (&(cairo_rectangle_int_t) { 0, 0, width, height });
  cairo_region_union (region, repaint_region);
  cairo_region_destroy (repaint_region);

  /* clear the repaint area */
  cr = cairo_create (self->paint_surface);
  cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
  cairo_fill (cr);
  cairo_destroy (cr);

  *out_color_state = SIT_COLOR_STATE_SRGB;
  *out_depth = sit_color_state_get_depth (SIT_COLOR_STATE_SRGB);
}

static void
add_uint32 (GArray *nodes, guint32 v)
{
  g_array_append_val (nodes, v);
}

static void
add_float (GArray *nodes, float f)
{
  gint32 i = (gint32) (f * 256.0f);
  guint u = (guint32) i;
  g_array_append_val (nodes, u);
}

static void
sit_broadway_cairo_context_end_frame (SitDrawContext *draw_context,
                                      gpointer        context_data,
                                      cairo_region_t *painted)
{
  SitBroadwayCairoContext *self = SIT_BROADWAY_CAIRO_CONTEXT (draw_context);
  SitDisplay *display = sit_draw_context_get_display (draw_context);
  SitSurface *surface = sit_draw_context_get_surface (draw_context);
  SitTexture *texture;
  GPtrArray *node_textures;
  GArray *nodes;
  guint32 texture_id;

  nodes = g_array_new (FALSE, FALSE, sizeof(guint32));
  node_textures = g_ptr_array_new_with_free_func (g_object_unref);

  texture = sit_texture_new_for_surface ((cairo_surface_t *)self->paint_surface);
  g_ptr_array_add (node_textures, g_object_ref (texture)); /* Transfers ownership to node_textures */
  texture_id = sit_broadway_display_ensure_texture (display, texture);

  add_uint32 (nodes, BROADWAY_NODE_TEXTURE);
  add_float (nodes, 0);
  add_float (nodes, 0);
  add_float (nodes, cairo_image_surface_get_width (self->paint_surface));
  add_float (nodes, cairo_image_surface_get_height (self->paint_surface));
  add_uint32 (nodes, texture_id);

  sit_broadway_surface_set_nodes (surface, nodes, node_textures);
  g_array_unref (nodes);
  g_ptr_array_unref (node_textures);

  cairo_surface_destroy (self->paint_surface);
  self->paint_surface = NULL;
}

static void
sit_broadway_cairo_context_surface_resized (SitDrawContext *draw_context)
{
}

static cairo_t *
sit_broadway_cairo_context_cairo_create (SitCairoContext *context)
{
  SitBroadwayCairoContext *self = SIT_BROADWAY_CAIRO_CONTEXT (context);

  return cairo_create (self->paint_surface);
}

static void
sit_broadway_cairo_context_class_init (SitBroadwayCairoContextClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitDrawContextClass *draw_context_class = SIT_DRAW_CONTEXT_CLASS (klass);
  SitCairoContextClass *cairo_context_class = SIT_CAIRO_CONTEXT_CLASS (klass);

  gobject_class->dispose = sit_broadway_cairo_context_dispose;

  draw_context_class->begin_frame = sit_broadway_cairo_context_begin_frame;
  draw_context_class->end_frame = sit_broadway_cairo_context_end_frame;
  draw_context_class->surface_resized = sit_broadway_cairo_context_surface_resized;

  cairo_context_class->cairo_create = sit_broadway_cairo_context_cairo_create;
}

static void
sit_broadway_cairo_context_init (SitBroadwayCairoContext *self)
{
}
