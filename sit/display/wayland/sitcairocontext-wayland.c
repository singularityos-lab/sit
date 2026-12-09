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

#include "sitcairocontext-wayland.h"

#include "sitsurface-wayland-private.h"
#include "sitshm-private.h"

#include "sitprofilerprivate.h"

static const cairo_user_data_key_t sit_wayland_cairo_context_key;
static const cairo_user_data_key_t sit_wayland_cairo_region_key;

G_DEFINE_TYPE (SitWaylandCairoContext, sit_wayland_cairo_context, SIT_TYPE_CAIRO_CONTEXT)

static void
sit_wayland_cairo_context_surface_add_region (cairo_surface_t      *surface,
                                              const cairo_region_t *region)
{
  cairo_region_t *surface_region;

  surface_region = cairo_surface_get_user_data (surface, &sit_wayland_cairo_region_key);
  if (surface_region == NULL)
    {
      surface_region = cairo_region_copy (region);
      cairo_surface_set_user_data (surface,
                                   &sit_wayland_cairo_region_key,
                                   surface_region,
                                   (cairo_destroy_func_t) cairo_region_destroy);
    }
  else
    {
      cairo_region_union (surface_region, region);
    }
}

static void
sit_wayland_cairo_context_surface_clear_region (cairo_surface_t *surface)
{
  cairo_surface_set_user_data (surface, &sit_wayland_cairo_region_key, NULL, NULL);
}

static const cairo_region_t *
sit_wayland_cairo_context_surface_get_region (cairo_surface_t *surface)
{
  return cairo_surface_get_user_data (surface, &sit_wayland_cairo_region_key);
}

static SitWaylandCairoContext *
sit_wayland_cairo_context_get_from_surface (cairo_surface_t *surface)
{
  return cairo_surface_get_user_data (surface, &sit_wayland_cairo_context_key);
}

static void
sit_wayland_cairo_context_add_surface (SitWaylandCairoContext *self,
                                       cairo_surface_t        *surface)
{
  cairo_surface_reference (surface);
  cairo_surface_set_user_data (surface, &sit_wayland_cairo_context_key, self, NULL);

  self->surfaces = g_slist_prepend (self->surfaces, surface);
}

static void
sit_wayland_cairo_context_remove_surface (SitWaylandCairoContext *self,
                                          cairo_surface_t        *surface)
{
  self->surfaces = g_slist_remove (self->surfaces, surface);

  cairo_surface_set_user_data (surface, &sit_wayland_cairo_context_key, NULL, NULL);
  cairo_surface_destroy (surface);
}

static void
sit_wayland_cairo_context_buffer_release (void             *_data,
                                          struct wl_buffer *wl_buffer)
{
  cairo_surface_t *cairo_surface = _data;
  SitWaylandCairoContext *self = sit_wayland_cairo_context_get_from_surface (cairo_surface);

  /* context was destroyed before compositor released this buffer */
  if (self == NULL)
    {
      cairo_surface_destroy (cairo_surface);
      return;
    }

  /* Cache one surface for reuse when drawing */
  if (self->cached_surface == NULL)
    {
      self->cached_surface = cairo_surface;
      return;
    }

  /* Get rid of all the extra ones */
  sit_wayland_cairo_context_remove_surface (self, cairo_surface);
  /* Release the reference the compositor held to this surface */
  cairo_surface_destroy (cairo_surface);
}

static const struct wl_buffer_listener buffer_listener = {
  sit_wayland_cairo_context_buffer_release
};

static cairo_surface_t *
sit_wayland_cairo_context_create_surface (SitWaylandCairoContext *self)
{
  SitDrawContext *draw_context = SIT_DRAW_CONTEXT (self);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_draw_context_get_display (draw_context));
  cairo_surface_t *cairo_surface;
  struct wl_buffer *buffer;
  cairo_region_t *region;
  guint width, height;

  sit_draw_context_get_buffer_size (draw_context, &width, &height);
  cairo_surface = sit_wayland_display_create_shm_surface (display_wayland,
                                                          width, height);
  buffer = _sit_wayland_shm_surface_get_wl_buffer (cairo_surface);
  wl_buffer_add_listener (buffer, &buffer_listener, cairo_surface);
  sit_wayland_cairo_context_add_surface (self, cairo_surface);

  region = cairo_region_create_rectangle (&(cairo_rectangle_int_t) { 0, 0, width, height });
  sit_wayland_cairo_context_surface_add_region (cairo_surface, region);
  cairo_region_destroy (region);

  return cairo_surface;
}

static void
sit_wayland_cairo_context_begin_frame (SitDrawContext  *draw_context,
                                       gpointer         context_data,
                                       SitMemoryDepth   depth,
                                       cairo_region_t  *region,
                                       SitColorState  **out_color_state,
                                       SitMemoryDepth  *out_depth)
{
  SitWaylandCairoContext *self = SIT_WAYLAND_CAIRO_CONTEXT (draw_context);
  const cairo_region_t *surface_region;
  GSList *l;
  cairo_t *cr;
  SitSurface *surface = sit_draw_context_get_surface (draw_context);

  if (self->cached_surface)
    self->paint_surface = g_steal_pointer (&self->cached_surface);
  else
    self->paint_surface = sit_wayland_cairo_context_create_surface (self);

  surface_region = sit_wayland_cairo_context_surface_get_region (self->paint_surface);
  if (surface_region)
    cairo_region_union (region, surface_region);

  for (l = self->surfaces; l; l = l->next)
    {
      sit_wayland_cairo_context_surface_add_region (l->data, region);
    }

  /* clear the repaint area */
  cr = cairo_create (self->paint_surface);
  cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
  sit_cairo_region (cr, region);
  cairo_fill (cr);
  cairo_destroy (cr);

  *out_color_state = sit_surface_get_color_state (surface);
  *out_depth = SIT_MEMORY_U8;
}

static void
sit_wayland_cairo_context_end_frame (SitDrawContext *draw_context,
                                     gpointer        context_data,
                                     cairo_region_t *painted)
{
  SitWaylandCairoContext *self = SIT_WAYLAND_CAIRO_CONTEXT (draw_context);
  SitSurface *surface = sit_draw_context_get_surface (draw_context);

  sit_wayland_surface_sync (surface);
  sit_wayland_surface_attach_image (surface, self->paint_surface, painted);
  sit_wayland_surface_request_frame (surface);

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
  sit_wayland_surface_commit (surface);
  sit_wayland_surface_notify_committed (surface);

  sit_wayland_cairo_context_surface_clear_region (self->paint_surface);
  self->paint_surface = NULL;
}

static void
sit_wayland_cairo_context_empty_frame (SitDrawContext *draw_context)
{
  SitSurface *surface = sit_draw_context_get_surface (draw_context);

  sit_wayland_surface_handle_empty_frame (surface);
}

static void
sit_wayland_cairo_context_clear_all_cairo_surfaces (SitWaylandCairoContext *self)
{
  g_clear_pointer (&self->cached_surface, cairo_surface_destroy);
  while (self->surfaces)
    sit_wayland_cairo_context_remove_surface (self, self->surfaces->data);
}

static void
sit_wayland_cairo_context_surface_resized (SitDrawContext *draw_context)
{
  SitWaylandCairoContext *self = SIT_WAYLAND_CAIRO_CONTEXT (draw_context);

  sit_wayland_cairo_context_clear_all_cairo_surfaces (self);
}

static cairo_t *
sit_wayland_cairo_context_cairo_create (SitCairoContext *context)
{
  SitWaylandCairoContext *self = SIT_WAYLAND_CAIRO_CONTEXT (context);

  return cairo_create (self->paint_surface);
}

static void
sit_wayland_cairo_context_dispose (GObject *object)
{
  SitWaylandCairoContext *self = SIT_WAYLAND_CAIRO_CONTEXT (object);

  sit_wayland_cairo_context_clear_all_cairo_surfaces (self);
  g_assert (self->cached_surface == NULL);
  g_assert (self->paint_surface == NULL);

  G_OBJECT_CLASS (sit_wayland_cairo_context_parent_class)->dispose (object);
}

static void
sit_wayland_cairo_context_class_init (SitWaylandCairoContextClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitDrawContextClass *draw_context_class = SIT_DRAW_CONTEXT_CLASS (klass);
  SitCairoContextClass *cairo_context_class = SIT_CAIRO_CONTEXT_CLASS (klass);

  gobject_class->dispose = sit_wayland_cairo_context_dispose;

  draw_context_class->begin_frame = sit_wayland_cairo_context_begin_frame;
  draw_context_class->end_frame = sit_wayland_cairo_context_end_frame;
  draw_context_class->empty_frame = sit_wayland_cairo_context_empty_frame;
  draw_context_class->surface_resized = sit_wayland_cairo_context_surface_resized;

  cairo_context_class->cairo_create = sit_wayland_cairo_context_cairo_create;
}

static void
sit_wayland_cairo_context_init (SitWaylandCairoContext *self)
{
}

