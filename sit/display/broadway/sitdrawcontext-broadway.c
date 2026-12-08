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

#include "sitdrawcontext-broadway.h"
#include "sittextureprivate.h"
#include "sitdisplayprivate-broadway.h"

G_DEFINE_TYPE (SitBroadwayDrawContext, sit_broadway_draw_context, SIT_TYPE_DRAW_CONTEXT)

static void
sit_broadway_draw_context_dispose (GObject *object)
{
  G_OBJECT_CLASS (sit_broadway_draw_context_parent_class)->dispose (object);
}

static void
sit_broadway_draw_context_begin_frame (SitDrawContext  *draw_context,
                                       gpointer         context_data,
                                       SitMemoryDepth   depth,
                                       cairo_region_t  *region,
                                       SitColorState  **out_color_state,
                                       SitMemoryDepth  *out_depth)
{
  SitBroadwayDrawContext *self = SIT_BROADWAY_DRAW_CONTEXT (draw_context);
  SitSurface *surface = sit_draw_context_get_surface (SIT_DRAW_CONTEXT (self));

  cairo_region_union_rectangle (region,
                                &(cairo_rectangle_int_t) {
                                    0, 0,
                                    sit_surface_get_width (surface),
                                    sit_surface_get_height (surface)
                                 });

  g_assert (self->nodes == NULL);
  g_assert (self->node_textures == NULL);

  self->nodes = g_array_new (FALSE, FALSE, sizeof(guint32));
  self->node_textures = g_ptr_array_new_with_free_func (g_object_unref);

  *out_color_state = SIT_COLOR_STATE_SRGB;
  *out_depth = sit_color_state_get_depth (SIT_COLOR_STATE_SRGB);
}

static void
sit_broadway_draw_context_end_frame (SitDrawContext *draw_context,
                                     gpointer        context_data,
                                     cairo_region_t *painted)
{
  SitBroadwayDrawContext *self = SIT_BROADWAY_DRAW_CONTEXT (draw_context);
  SitSurface *surface = sit_draw_context_get_surface (draw_context);

  sit_broadway_surface_set_nodes (surface, self->nodes, self->node_textures);

  g_array_unref (self->nodes);
  self->nodes = NULL;

  /* We now sent all new texture refs to the daemon via the nodes, so we can drop them here */
  g_ptr_array_unref (self->node_textures);
  self->node_textures = NULL;
}

static void
sit_broadway_draw_context_surface_resized (SitDrawContext *draw_context)
{
}

static void
sit_broadway_draw_context_class_init (SitBroadwayDrawContextClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitDrawContextClass *draw_context_class = SIT_DRAW_CONTEXT_CLASS (klass);

  gobject_class->dispose = sit_broadway_draw_context_dispose;

  draw_context_class->begin_frame = sit_broadway_draw_context_begin_frame;
  draw_context_class->end_frame = sit_broadway_draw_context_end_frame;
  draw_context_class->surface_resized = sit_broadway_draw_context_surface_resized;
}

static void
sit_broadway_draw_context_init (SitBroadwayDrawContext *self)
{
}

SitBroadwayDrawContext *
sit_broadway_draw_context_context (SitSurface *surface)
{
  return g_object_new (SIT_TYPE_BROADWAY_DRAW_CONTEXT,
                       "surface", surface,
                       NULL);
}
