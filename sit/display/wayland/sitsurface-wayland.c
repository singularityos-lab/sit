/*
 * Copyright © 2010 Intel Corporation
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitsubsurface-wayland-private.h"

#include "sitwaylandtoplevel.h"
#include "sitdeviceprivate.h"
#include "sitdisplay-wayland.h"
#include "sitdragsurfaceprivate.h"
#include "siteventsprivate.h"
#include "sitframeclockidleprivate.h"
#include "sitglcontext-wayland.h"
#include "sitmonitor-wayland.h"
#include "sitpopupprivate.h"
#include "sitrectangleprivate.h"
#include "sitseat-wayland.h"
#include "sitsurfaceprivate.h"
#include "sittoplevelprivate.h"
#include "sitdevice-wayland-private.h"
#include "sitdmabuftextureprivate.h"
#include "sitsubsurfaceprivate.h"
#include "sitshm-private.h"

#include <wayland/xdg-shell-unstable-v6-client-protocol.h>
#include <wayland/xdg-foreign-unstable-v2-client-protocol.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <netinet/in.h>
#include <unistd.h>

#include "sitsurface-wayland-private.h"
#include "sittoplevel-wayland-private.h"

#include "linux-dmabuf-unstable-v1-client-protocol.h"
#include "presentation-time-client-protocol.h"

#include "sitdmabuffourccprivate.h"

#include "sit/render/sitrectprivate.h"

/**
 * SitWaylandSurface:
 *
 * The Wayland implementation of `SitSurface`.
 *
 * Beyond the [class@Sit.Surface] API, the Wayland implementation offers
 * access to the Wayland `wl_surface` object with
 * [method@SitWayland.WaylandSurface.get_wl_surface].
 */

G_DEFINE_TYPE (SitWaylandSurface, sit_wayland_surface, SIT_TYPE_SURFACE)

static void sit_wayland_surface_configure (SitSurface *surface);

/* {{{ Utilities */

static void
fill_presentation_time_from_frame_time (SitFrameTimings *timings,
                                        uint32_t         frame_time)
{
  /* The timestamp in a wayland frame is a msec time value that in some
   * way reflects the time at which the server started drawing the frame.
   * This is not useful from our perspective.
   *
   * However, for the DRM backend of Weston, on reasonably recent
   * Linux, we know that the time is the
   * clock_gettime (CLOCK_MONOTONIC) value at the vblank, and that
   * backend starts drawing immediately after receiving the vblank
   * notification. If we detect this, and make the assumption that the
   * compositor will finish drawing before the next vblank, we can
   * then determine the presentation time as the frame time we
   * received plus one refresh interval.
   *
   * If a backend is using clock_gettime(CLOCK_MONOTONIC), but not
   * picking values right at the vblank, then the presentation times
   * we compute won't be accurate, but not really worse than then
   * the alternative of not providing presentation times at all.
   *
   * The complexity here is dealing with the fact that we receive
   * only the low 32 bits of the CLOCK_MONOTONIC value in milliseconds.
   */
  gint64 now_monotonic = g_get_monotonic_time ();
  gint64 now_monotonic_msec = now_monotonic / 1000;
  uint32_t now_monotonic_low = (uint32_t)now_monotonic_msec;

  if (frame_time - now_monotonic_low < 1000 ||
      frame_time - now_monotonic_low > (uint32_t)-1000)
    {
      /* Timestamp we received is within one second of the current time.
       */
      gint64 last_frame_time = now_monotonic + (gint64)1000 * (gint32)(frame_time - now_monotonic_low);
      if ((gint32)now_monotonic_low < 0 && (gint32)frame_time > 0)
        last_frame_time += (gint64)1000 * G_GINT64_CONSTANT(0x100000000);
      else if ((gint32)now_monotonic_low > 0 && (gint32)frame_time < 0)
        last_frame_time -= (gint64)1000 * G_GINT64_CONSTANT(0x100000000);

      timings->presentation_time = last_frame_time + timings->refresh_interval;
    }
}

static gboolean
is_realized_shell_surface (SitWaylandSurface *impl)
{
  return (impl->display_server.xdg_surface ||
          impl->display_server.zxdg_surface_v6);
}

void
sit_wayland_surface_get_window_geometry (SitSurface   *surface,
                                         SitRectangle *geometry)
{     
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
      
  *geometry = (SitRectangle) {
    .x = impl->shadow_left,
    .y = impl->shadow_top,
    .width = surface->width - (impl->shadow_left + impl->shadow_right),
    .height = surface->height - (impl->shadow_top + impl->shadow_bottom)
  };
}

static struct wl_region *
wl_region_from_cairo_region (SitWaylandDisplay *display,
                             cairo_region_t    *region)
{     
  struct wl_region *wl_region;
  int i, n_rects;
  
  wl_region = wl_compositor_create_region (display->compositor);
  if (wl_region == NULL)
    return NULL;

  n_rects = cairo_region_num_rectangles (region);
  for (i = 0; i < n_rects; i++)
    {
      cairo_rectangle_int_t rect;
      cairo_region_get_rectangle (region, i, &rect);
      wl_region_add (wl_region, rect.x, rect.y, rect.width, rect.height);
    }

  return wl_region;
}

/* }}} */
 /* {{{ Surface implementation */

static void
sit_wayland_surface_init (SitWaylandSurface *impl)
{
  impl->scale = SIT_FRACTIONAL_SCALE_INIT_INT (1);
  impl->viewport_dirty = TRUE;
}

void
sit_wayland_surface_freeze_state (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  impl->state_freeze_count++;
}

void
sit_wayland_surface_thaw_state (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  g_assert (impl->state_freeze_count > 0);

  impl->state_freeze_count--;

  if (impl->state_freeze_count > 0)
    return;

  if (impl->pending.is_dirty)
    sit_wayland_surface_configure (surface);
}

static void
sit_wayland_surface_get_buffer_size (SitSurface      *surface,
                                     SitDrawContext  *context,
                                     uint32_t        *out_width,
                                     uint32_t        *out_height)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);

  *out_width = sit_fractional_scale_scale (&self->scale, surface->width),
  *out_height = sit_fractional_scale_scale (&self->scale, surface->height);
}

void
sit_wayland_surface_update_size (SitSurface               *surface,
                                 int32_t                   width,
                                 int32_t                   height,
                                 const SitFractionalScale *scale)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  gboolean width_changed, height_changed, scale_changed, scale_factor_changed;

  width_changed = surface->width != width;
  height_changed = surface->height != height;
  scale_changed = !sit_fractional_scale_equal (&impl->scale, scale);
  scale_factor_changed = sit_fractional_scale_to_int (&impl->scale) != sit_fractional_scale_to_int (scale);

  if (!width_changed && !height_changed && !scale_changed)
    return;

  surface->width = width;
  surface->height = height;
  if (scale_changed)
    {
      impl->scale = *scale;
      impl->buffer_scale_dirty = TRUE;
      impl->viewport_dirty = TRUE;
    }
  if (width_changed || height_changed)
    impl->viewport_dirty = TRUE;

  sit_surface_invalidate_rect (surface, NULL);

  if (width_changed)
    g_object_notify (G_OBJECT (surface), "width");
  if (height_changed)
    g_object_notify (G_OBJECT (surface), "height");
  if (scale_changed)
    g_object_notify (G_OBJECT (surface), "scale");
  if (scale_factor_changed)
    g_object_notify (G_OBJECT (surface), "scale-factor");

  _sit_surface_update_size (surface);
}

static void
sit_wayland_surface_clear_frame_callback (SitWaylandSurface *self)
{
  SitSurface *surface = SIT_SURFACE (self);

  g_clear_pointer (&self->frame_callback, wl_callback_destroy);

  for (gsize i = 0; i < sit_surface_get_n_subsurfaces (surface); i++)
    {
      SitSubsurface *subsurface = sit_surface_get_subsurface (surface, i);
      sit_wayland_subsurface_clear_frame_callback (subsurface);
    }
}

void
sit_wayland_surface_frame_callback (SitSurface *surface,
                                    uint32_t    time)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitWaylandDisplay *display_wayland =
    SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitFrameClock *clock = sit_surface_get_frame_clock (surface);
  SitFrameTimings *timings;

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland frame event", NULL);
  SIT_DISPLAY_NOTE_FOR (SIT_DISPLAY (display_wayland), EVENTS, "frame %p", surface);

  sit_wayland_surface_clear_frame_callback (impl);

  SIT_WAYLAND_SURFACE_GET_CLASS (impl)->handle_frame (impl);

  if (impl->awaiting_frame_frozen)
    {
      impl->awaiting_frame_frozen = FALSE;
      sit_surface_thaw_updates (surface);
    }

  timings = sit_frame_clock_get_timings (clock, impl->pending_frame_counter);
  impl->pending_frame_counter = 0;

  if (timings == NULL)
    return;

  timings->refresh_interval = 16667; /* default to 1/60th of a second */
  if (impl->display_server.outputs)
    {
      /* We pick a random output out of the outputs that the surface touches
       * The rate here is in milli-hertz
       */
      SitMonitor *monitor =
         sit_wayland_display_get_monitor (display_wayland,
                                          impl->display_server.outputs->data);
      int refresh_rate = monitor ? sit_monitor_get_refresh_rate (monitor) : 0;
      if (refresh_rate != 0)
        timings->refresh_interval = G_GINT64_CONSTANT(1000000000) / refresh_rate;
    }

  fill_presentation_time_from_frame_time (timings, time);

  timings->complete = TRUE;

  if ((_sit_debug_flags & SIT_DISPLAY_DEBUG_FRAMES) != 0)
    _sit_frame_clock_debug_print_timings (clock, timings);

  if (SIT_PROFILER_IS_RUNNING)
    _sit_frame_clock_add_timings_to_profiler (clock, timings);
}

static void
frame_callback (void               *data,
                struct wl_callback *callback,
                uint32_t            time)
{
  SitSurface *surface = data;

  g_assert (SIT_WAYLAND_SURFACE (surface)->frame_callback == callback);
  g_assert (!SIT_SURFACE_DESTROYED (surface));

  sit_wayland_surface_frame_callback (surface, time);
}

static const struct wl_callback_listener frame_listener = {
  frame_callback
};

static void
on_frame_clock_before_paint (SitFrameClock *clock,
                             SitSurface     *surface)
{
  SitFrameTimings *timings = sit_frame_clock_get_current_timings (clock);
  gint64 presentation_time;
  gint64 refresh_interval;

  if (surface->update_freeze_count > 0)
    return;

  sit_frame_clock_get_refresh_info (clock,
                                    timings->frame_time,
                                    &refresh_interval, &presentation_time);

  if (presentation_time != 0)
    {
      /* Assume the algorithm used by the DRM backend of Weston - it
       * starts drawing at the next vblank after receiving the commit
       * for this frame, and presentation occurs at the vblank
       * after that.
       */
      timings->predicted_presentation_time = presentation_time + refresh_interval;
    }
  else
    {
      /* As above, but we don't actually know the phase of the vblank,
       * so just assume that we're half way through a refresh cycle.
       */
      timings->predicted_presentation_time = timings->frame_time + refresh_interval / 2 + refresh_interval;
    }

  sit_surface_apply_state_change (surface);
}

static void
sit_wayland_surface_request_layout (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  impl->next_layout.surface_geometry_dirty = TRUE;
}

void
sit_wayland_surface_request_frame (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);
  SitFrameClock *clock;

  if (self->frame_callback != NULL)
    return;

  clock = sit_surface_get_frame_clock (surface);

  self->frame_callback = wl_surface_frame (self->display_server.wl_surface);
  wl_proxy_set_queue ((struct wl_proxy *) self->frame_callback, NULL);
  wl_callback_add_listener (self->frame_callback, &frame_listener, surface);

  if (self->presentation_time == NULL)
    {
      SitWaylandDisplay *wayland_display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
      self->presentation_time = sit_wayland_presentation_time_new (wayland_display);
    }

  sit_wayland_presentation_time_track (self->presentation_time,
                                       clock,
                                       self->display_server.wl_surface,
                                       sit_frame_clock_get_frame_counter (clock));

  for (gsize i = 0; i < sit_surface_get_n_subsurfaces (surface); i++)
    {
      SitSubsurface *subsurface = sit_surface_get_subsurface (surface, i);
      sit_wayland_subsurface_request_frame (subsurface);
    }

  self->pending_frame_counter = sit_frame_clock_get_frame_counter (clock);
}

gboolean
sit_wayland_surface_has_surface (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  return !!impl->display_server.wl_surface;
}

void
sit_wayland_surface_commit (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  wl_surface_commit (impl->display_server.wl_surface);
}

/**
 * sit_wayland_surface_force_next_commit:
 * @surface: (type SitWaylandSurface): a `SitSurface`
 *
 * Forces next commit.
 *
 * Since: 4.18
 */
void
sit_wayland_surface_force_next_commit (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  impl->has_pending_subsurface_commits = TRUE;
}

void
sit_wayland_surface_notify_committed (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  impl->has_uncommitted_ack_configure = FALSE;
  impl->has_pending_subsurface_commits = FALSE;
}

static void
on_frame_clock_after_paint (SitFrameClock *clock,
                            SitSurface    *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (surface->update_freeze_count == 0 &&
      (impl->has_uncommitted_ack_configure ||
       impl->has_pending_subsurface_commits))
    {
      sit_wayland_surface_commit (surface);
      sit_wayland_surface_notify_committed (surface);
    }

  if (impl->frame_callback &&
      impl->pending_frame_counter == sit_frame_clock_get_frame_counter (clock))
    {
      g_assert (!impl->awaiting_frame_frozen);
      impl->awaiting_frame_frozen = TRUE;
      sit_surface_freeze_updates (surface);
    }
}

void
sit_wayland_surface_attach_image (SitSurface           *surface,
                                  cairo_surface_t      *cairo_surface,
                                  const cairo_region_t *damage)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  cairo_rectangle_int_t rect;
  uint32_t wl_surface_version;
  int i, n;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  g_assert (_sit_wayland_is_shm_surface (cairo_surface));

  wl_surface_version = wl_surface_get_version (impl->display_server.wl_surface);

  /* Attach this new buffer to the surface */
  wl_surface_attach (impl->display_server.wl_surface,
                     _sit_wayland_shm_surface_get_wl_buffer (cairo_surface),
                     0, 0);

  if ((impl->pending_buffer_offset_x || impl->pending_buffer_offset_y) &&
      wl_surface_version >= WL_SURFACE_OFFSET_SINCE_VERSION)
    wl_surface_offset (impl->display_server.wl_surface,
                       impl->pending_buffer_offset_x,
                       impl->pending_buffer_offset_y);
  impl->pending_buffer_offset_x = 0;
  impl->pending_buffer_offset_y = 0;

  if (wl_surface_version >= WL_SURFACE_DAMAGE_BUFFER_SINCE_VERSION)
    {
      n = cairo_region_num_rectangles (damage);
      for (i = 0; i < n; i++)
        {
          cairo_region_get_rectangle (damage, i, &rect);
          wl_surface_damage_buffer (impl->display_server.wl_surface, rect.x, rect.y, rect.width, rect.height);
        }
    }
  else
    {
      wl_surface_damage (impl->display_server.wl_surface,
                         0, 0,
                         sit_surface_get_width (surface),
                         sit_surface_get_height (surface));
    }
}

static gboolean
sit_wayland_surface_beep (SitSurface *surface)
{
  sit_wayland_display_system_bell (sit_surface_get_display (surface), surface);

  return TRUE;
}

static void
sit_wayland_surface_dispose (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitWaylandSurface *impl;

  g_return_if_fail (SIT_IS_WAYLAND_SURFACE (surface));

  impl = SIT_WAYLAND_SURFACE (surface);

  if (impl->event_queue)
    {
      SitWaylandDisplay *display_wayland =
        SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));

      display_wayland->event_queues =
        g_list_remove (display_wayland->event_queues, impl->event_queue);
      g_clear_pointer (&impl->event_queue, wl_event_queue_destroy);
    }

  G_OBJECT_CLASS (sit_wayland_surface_parent_class)->dispose (object);
}

static void
sit_wayland_surface_finalize (GObject *object)
{
  SitWaylandSurface *impl;

  g_return_if_fail (SIT_IS_WAYLAND_SURFACE (object));

  impl = SIT_WAYLAND_SURFACE (object);

  g_clear_pointer (&impl->opaque_region, cairo_region_destroy);
  g_clear_pointer (&impl->input_region, cairo_region_destroy);
  sit_wayland_surface_destroy_background_effect (impl);

  G_OBJECT_CLASS (sit_wayland_surface_parent_class)->finalize (object);
}

static void
sit_wayland_surface_sync_shadow (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitRectangle geometry;

  if (!is_realized_shell_surface (impl))
    return;

  sit_wayland_surface_get_window_geometry (surface, &geometry);
  if (SIT_IS_WAYLAND_TOPLEVEL (impl))
    {
      SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (impl);
      sit_wayland_toplevel_set_geometry_hints (toplevel, NULL, 0);
    }

  if (sit_rectangle_equal (&geometry, &impl->last_sent_window_geometry))
    return;

  XDG_SHELL_CALL (xdg_surface, set_window_geometry, impl, geometry.x, geometry.y, geometry.width, geometry.height);

  impl->last_sent_window_geometry = geometry;
}

static void
sit_wayland_surface_sync_opaque_region (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  struct wl_region *wl_region = NULL;

  if (!impl->display_server.wl_surface)
    return;

  if (!impl->opaque_region_dirty)
    return;

  if (impl->opaque_region != NULL)
    {
      if (sit_surface_get_n_subsurfaces (surface) > 0)
        {
          cairo_region_t *region = cairo_region_copy (impl->opaque_region);
          for (gsize i = 0; i < sit_surface_get_n_subsurfaces (surface); i++)
            {
              SitSubsurface *subsurface = sit_surface_get_subsurface (surface, i);
              SitWaylandSubsurface *sub = (SitWaylandSubsurface *) subsurface;

              if (subsurface->above_parent)
                continue;

              if (sub->texture != NULL)
                {
                  graphene_rect_t bounds;
                  cairo_rectangle_int_t rect;

                  sit_subsurface_get_bounds (subsurface, &bounds);
                  sit_rect_to_cairo_grow (&bounds, &rect);
                  cairo_region_subtract_rectangle (region, &rect);
                }
            }

          wl_region = wl_region_from_cairo_region (display, region);
          cairo_region_destroy (region);
        }
      else
        wl_region = wl_region_from_cairo_region (display, impl->opaque_region);
    }

  wl_surface_set_opaque_region (impl->display_server.wl_surface, wl_region);

  if (wl_region != NULL)
    wl_region_destroy (wl_region);

  impl->opaque_region_dirty = FALSE;
}

static void
sit_wayland_surface_sync_input_region (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  struct wl_region *wl_region = NULL;

  if (!impl->display_server.wl_surface)
    return;

  if (!impl->input_region_dirty)
    return;

  if (impl->input_region != NULL)
    wl_region = wl_region_from_cairo_region (SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface)),
                                             impl->input_region);

  wl_surface_set_input_region (impl->display_server.wl_surface, wl_region);

  if (wl_region != NULL)
    wl_region_destroy (wl_region);

  impl->input_region_dirty = FALSE;
}

static void
sit_wayland_surface_sync_buffer_scale (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);

  if (!self->display_server.wl_surface)
    return;

  if (!self->buffer_scale_dirty)
    return;

  if (self->display_server.viewport)
    {
      /* The viewport takes care of buffer scale */
    }
  else if (wl_surface_get_version (self->display_server.wl_surface) >= WL_SURFACE_SET_BUFFER_SCALE_SINCE_VERSION)
    {
      wl_surface_set_buffer_scale (self->display_server.wl_surface,
                                   sit_fractional_scale_to_int (&self->scale));
    }

  self->buffer_scale_dirty = FALSE;
}

static void
sit_wayland_surface_sync_viewport (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);

  if (!self->display_server.viewport)
    return;

  if (!self->viewport_dirty)
    return;

  wp_viewport_set_destination (self->display_server.viewport,
                               surface->width,
                               surface->height);

  self->viewport_dirty = FALSE;
}

static void
sit_wayland_surface_sync_color_state (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);

  if (!self->color_state_changed)
    return;

  /* Note that we don't have the actual fourcc here (since thats up
   * up to mesa) so we just pass DRM_FORMAT_RGBA8888.
   */
  if (sit_wayland_color_surface_can_set_color_state (self->display_server.color,
                                                     sit_surface_get_color_state (surface),
                                                     DRM_FORMAT_RGBA8888,
                                                     TRUE,
                                                     NULL))
    {
      sit_wayland_color_surface_set_color_state (self->display_server.color,
                                                 sit_surface_get_color_state (surface),
                                                 DRM_FORMAT_RGBA8888,
                                                 TRUE);
    }
  else
    {
      sit_wayland_color_surface_unset_color_state (self->display_server.color);
    }

  self->color_state_changed = FALSE;
}

void
sit_wayland_surface_sync (SitSurface *surface)
{
  sit_wayland_surface_sync_shadow (surface);
  sit_wayland_surface_sync_opaque_region (surface);
  sit_wayland_surface_sync_input_region (surface);
  sit_wayland_surface_sync_buffer_scale (surface);
  sit_wayland_surface_sync_color_state (surface);
  sit_wayland_surface_sync_viewport (surface);
  sit_wayland_surface_sync_background_effect (SIT_WAYLAND_SURFACE (surface));
}

static gboolean
sit_wayland_surface_needs_commit (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);

  return sit_wayland_surface_background_effect_needs_commit (self) ||
         self->has_pending_subsurface_commits ||
         self->opaque_region_dirty ||
         self->input_region_dirty ||
         self->buffer_scale_dirty ||
         self->color_state_changed ||
         self->viewport_dirty;
}

void
sit_wayland_surface_handle_empty_frame (SitSurface *surface)
{
  if (!sit_wayland_surface_needs_commit (surface))
    return;

  sit_wayland_surface_sync (surface);
  sit_wayland_surface_request_frame (surface);

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
  sit_wayland_surface_commit (surface);
  sit_wayland_surface_notify_committed (surface);
}

static void
sit_wayland_surface_fractional_scale_preferred_scale_cb (void *data,
                                                         struct wp_fractional_scale_v1 *fractional_scale,
                                                         uint32_t scale)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (data);
  SitSurface *surface = SIT_SURFACE (self);

  /* Notify app that scale changed */
  sit_wayland_surface_update_size (surface,
                                   surface->width, surface->height,
                                   &SIT_FRACTIONAL_SCALE_INIT (scale));

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "preferred fractional scale, surface %p scale %f",
                     surface,
                     sit_fractional_scale_to_double (&SIT_FRACTIONAL_SCALE_INIT (scale)));
}

static const struct wp_fractional_scale_v1_listener fractional_scale_listener = {
  sit_wayland_surface_fractional_scale_preferred_scale_cb,
};

static void
surface_enter (void              *data,
               struct wl_surface *wl_surface,
               struct wl_output  *output)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitDisplay *display = sit_surface_get_display (surface);
  SitMonitor *monitor;

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "surface enter, surface %p output %p", surface, output);

  impl->display_server.outputs = g_slist_prepend (impl->display_server.outputs, output);

  monitor = sit_wayland_display_get_monitor (SIT_WAYLAND_DISPLAY (display), output);
  sit_surface_enter_monitor (surface, monitor);
}

static void
surface_leave (void              *data,
               struct wl_surface *wl_surface,
               struct wl_output  *output)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitDisplay *display = sit_surface_get_display (surface);
  SitMonitor *monitor;

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "surface leave, surface %p output %p", surface, output);

  impl->display_server.outputs = g_slist_remove (impl->display_server.outputs, output);

  monitor = sit_wayland_display_get_monitor (SIT_WAYLAND_DISPLAY (display), output);
  sit_surface_leave_monitor (surface, monitor);
}

static void
surface_preferred_buffer_scale (void              *data,
                                struct wl_surface *wl_surface,
                                int32_t            factor)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "preferred buffer scale, surface %p scale %d",
                     surface, factor);

  if (impl->display_server.fractional_scale != NULL)
    return;

  /* Notify app that scale changed */
  sit_wayland_surface_update_size (surface,
                                   surface->width, surface->height,
                                   &SIT_FRACTIONAL_SCALE_INIT_INT (factor));
}

static void
surface_preferred_buffer_transform (void              *data,
                                    struct wl_surface *wl_surface,
                                    uint32_t           transform)
{
  SitSurface *surface = SIT_SURFACE (data);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "preferred buffer transform, surface %p transform %s",
                     surface, sit_dihedral_get_name ((SitDihedral) transform));
}

static const struct wl_surface_listener surface_listener = {
  surface_enter,
  surface_leave,
  surface_preferred_buffer_scale,
  surface_preferred_buffer_transform,
};

static void
preferred_changed (SitWaylandColorSurface *color,
                   SitColorState          *color_state,
                   gpointer                data)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (data);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (SIT_SURFACE (self)), EVENTS,
                     "preferred color state, surface %p color state %s",
                     self, sit_color_state_get_name (color_state));

  sit_surface_set_color_state (SIT_SURFACE (self), color_state);

  self->color_state_changed = TRUE;
}

static void
sit_wayland_surface_create_wl_surface (SitSurface *surface)
{
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  struct wl_surface *wl_surface;

  wl_surface = wl_compositor_create_surface (display_wayland->compositor);
  wl_proxy_set_queue ((struct wl_proxy *) wl_surface, self->event_queue);
  wl_surface_add_listener (wl_surface, &surface_listener, self);
  if (display_wayland->fractional_scale)
    {
      self->display_server.fractional_scale =
          wp_fractional_scale_manager_v1_get_fractional_scale (display_wayland->fractional_scale,
                                                               wl_surface);
      wp_fractional_scale_v1_add_listener (self->display_server.fractional_scale,
                                           &fractional_scale_listener, self);
    }
  if (display_wayland->viewporter)
    {
      self->display_server.viewport =
          wp_viewporter_get_viewport (display_wayland->viewporter, wl_surface);
    }

  self->display_server.color = sit_wayland_color_surface_new (display_wayland->color,
                                                              wl_surface,
                                                              preferred_changed,
                                                              self);

  self->display_server.wl_surface = wl_surface;
}

static void
sit_wayland_surface_constructed (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitWaylandSurface *self = SIT_WAYLAND_SURFACE (surface);
  SitDisplay *display = sit_surface_get_display (surface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  SitFrameClock *frame_clock = sit_surface_get_frame_clock (surface);
  int scale_factor = sit_display_guess_scale_factor (display);

  self->event_queue = wl_display_create_queue (display_wayland->wl_display);
  display_wayland->event_queues = g_list_prepend (display_wayland->event_queues,
                                                  self->event_queue);

  self->scale = SIT_FRACTIONAL_SCALE_INIT_INT (scale_factor);
  self->buffer_scale_dirty = scale_factor != 1;

  sit_wayland_surface_create_wl_surface (surface);

  g_signal_connect (frame_clock, "before-paint", G_CALLBACK (on_frame_clock_before_paint), surface);
  g_signal_connect (frame_clock, "after-paint", G_CALLBACK (on_frame_clock_after_paint), surface);

  G_OBJECT_CLASS (sit_wayland_surface_parent_class)->constructed (object);
}

static void
sit_wayland_surface_destroy_wl_surface (SitWaylandSurface *self)
{
  sit_wayland_surface_clear_background_effect (self);
  g_clear_pointer (&self->display_server.viewport, wp_viewport_destroy);
  g_clear_pointer (&self->display_server.fractional_scale, wp_fractional_scale_v1_destroy);
  g_clear_pointer (&self->display_server.color, sit_wayland_color_surface_free);

  g_clear_pointer (&self->display_server.wl_surface, wl_surface_destroy);

  g_clear_pointer (&self->display_server.outputs, g_slist_free);
}

static void
maybe_notify_mapped (SitSurface *surface)
{
  if (surface->destroyed)
    return;

  if (!SIT_SURFACE_IS_MAPPED (surface))
    sit_surface_set_is_mapped (surface, TRUE);
}

static void
sit_wayland_surface_configure (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (!impl->initial_configure_received)
    {
      sit_surface_thaw_updates (surface);
      impl->initial_configure_received = TRUE;
      impl->pending.is_initial_configure = TRUE;
      maybe_notify_mapped (surface);
    }

  impl->has_uncommitted_ack_configure = TRUE;

  SIT_WAYLAND_SURFACE_GET_CLASS (impl)->handle_configure (impl);

  impl->last_configure_serial = impl->pending.serial;

  memset (&impl->pending, 0, sizeof (impl->pending));
}

void
sit_wayland_surface_handle_configure (SitWaylandSurface *impl,
                                      uint32_t           serial)
{
  impl->pending.is_dirty = TRUE;
  impl->pending.serial = serial;

  if (impl->state_freeze_count > 0)
    return;

  sit_wayland_surface_configure (SIT_SURFACE (impl));
}

static void
xdg_surface_configure (void               *data,
                       struct xdg_surface *xdg_surface,
                       uint32_t            serial)
{
  sit_wayland_surface_handle_configure (SIT_WAYLAND_SURFACE (data), serial);
}

static const struct xdg_surface_listener xdg_surface_listener = {
  xdg_surface_configure,
};

static void
xdg_surface_create_resources (gpointer unused,
                              SitWaylandSurface *impl)
{
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (impl)));

  impl->display_server.xdg_surface =
    xdg_wm_base_get_xdg_surface (display->xdg_wm_base,
                                 impl->display_server.wl_surface);
  wl_proxy_set_queue ((struct wl_proxy *) impl->display_server.xdg_surface,
                      impl->event_queue);
  xdg_surface_add_listener (impl->display_server.xdg_surface,
                            &xdg_surface_listener,
                            impl);
}

static void
zxdg_surface_v6_configure (void                   *data,
                           struct zxdg_surface_v6 *xdg_surface,
                           uint32_t                serial)
{
  sit_wayland_surface_handle_configure (SIT_WAYLAND_SURFACE (data), serial);
}

static const struct zxdg_surface_v6_listener zxdg_surface_v6_listener = {
  zxdg_surface_v6_configure,
};

static void
zxdg_surface_v6_create_resources (gpointer unused,
                                  SitWaylandSurface *impl)
{
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (impl)));

  impl->display_server.zxdg_surface_v6 =
    zxdg_shell_v6_get_xdg_surface (display->zxdg_shell_v6,
                                   impl->display_server.wl_surface);
  zxdg_surface_v6_add_listener (impl->display_server.zxdg_surface_v6,
                                &zxdg_surface_v6_listener,
                                impl);
}

void
sit_wayland_surface_create_xdg_surface_resources (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  XDG_SHELL_CALL (xdg_surface, create_resources, impl, impl);
}

static void
unmap_popups_for_surface (SitSurface *surface)
{
  SitWaylandDisplay *display_wayland;
  GList *l;

  display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  for (l = display_wayland->current_popups; l; l = l->next)
    {
       SitSurface *popup = l->data;

       if (popup->parent == surface)
         {
           g_warning ("Tried to unmap the parent of a popup");
           sit_surface_hide (popup);

           return;
         }
    }
}

void
sit_wayland_surface_hide_surface (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (!impl->mapped)
    return;

  unmap_popups_for_surface (surface);

  g_clear_pointer (&impl->presentation_time, sit_wayland_presentation_time_free);
  sit_wayland_surface_clear_frame_callback (impl);
  if (impl->awaiting_frame_frozen)
    {
      impl->awaiting_frame_frozen = FALSE;
      sit_surface_thaw_updates (surface);
    }

  SIT_WAYLAND_SURFACE_GET_CLASS (impl)->hide_surface (impl);

  if (impl->display_server.xdg_surface)
    {
      xdg_surface_destroy (impl->display_server.xdg_surface);
      impl->display_server.xdg_surface = NULL;
      if (!impl->initial_configure_received)
        sit_surface_thaw_updates (surface);
      else
        impl->initial_configure_received = FALSE;
    }
  if (impl->display_server.zxdg_surface_v6)
    {
      g_clear_pointer (&impl->display_server.zxdg_surface_v6, zxdg_surface_v6_destroy);
      if (!impl->initial_configure_received)
        sit_surface_thaw_updates (surface);
      else
        impl->initial_configure_received = FALSE;
    }

  wl_surface_attach (impl->display_server.wl_surface, NULL, 0, 0);
  wl_surface_commit (impl->display_server.wl_surface);

  impl->has_uncommitted_ack_configure = FALSE;
  impl->has_pending_subsurface_commits = FALSE;

  impl->last_sent_window_geometry = (SitRectangle) { 0 };
  impl->mapped = FALSE;
}

static void
sit_wayland_surface_hide (SitSurface *surface)
{
  SitSeat *seat;

  seat = sit_display_get_default_seat (surface->display);
  if (seat)
    {
      if (surface->autohide)
        sit_seat_ungrab (seat);

      sit_wayland_seat_clear_touchpoints (SIT_WAYLAND_SEAT (seat), surface);
    }
  sit_wayland_surface_hide_surface (surface);
  _sit_surface_clear_update_area (surface);
}

void
sit_wayland_surface_move_resize (SitSurface *surface,
                                 int         x,
                                 int         y,
                                 int         width,
                                 int         height)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  surface->x = x;
  surface->y = y;
  sit_wayland_surface_update_size (surface, width, height, &impl->scale);
}

static void
sit_wayland_surface_get_geometry (SitSurface *surface,
                                  int        *x,
                                  int        *y,
                                  int        *width,
                                  int        *height)
{
  if (!SIT_SURFACE_DESTROYED (surface))
    {
      if (x)
        *x = surface->x;
      if (y)
        *y = surface->y;
      if (width)
        *width = surface->width;
      if (height)
        *height = surface->height;
    }
}

static void
sit_wayland_surface_get_root_coords (SitSurface *surface,
                                     int         x,
                                     int         y,
                                     int        *root_x,
                                     int        *root_y)
{
  /*
   * Wayland does not have a global coordinate space shared between surfaces. In
   * fact, for regular toplevels, we have no idea where our surfaces are
   * positioned, relatively.
   *
   * However, there are some cases like popups and subsurfaces where we do have
   * some amount of control over the placement of our surface, and we can
   * semi-accurately control the x/y position of these surfaces, if they are
   * relative to another surface.
   *
   * To pretend we have something called a root coordinate space, assume all
   * parent-less surfaces are positioned in (0, 0), and all relative positioned
   * popups and subsurfaces are placed within this fake root coordinate space.
   *
   * For example a 200x200 large toplevel surface will have the position (0, 0).
   * If a popup positioned in the middle of the toplevel will have the fake
   * position (100,100). Furthermore, if a positioned is placed in the middle
   * that popup, will have the fake position (150,150), even though it has the
   * relative position (50,50). These three surfaces would make up one single
   * fake root coordinate space.
   */

  if (root_x)
    *root_x = surface->x + x;

  if (root_y)
    *root_y = surface->y + y;
}

static gboolean
sit_wayland_surface_get_device_state (SitSurface       *surface,
                                      SitDevice        *device,
                                      double           *x,
                                      double           *y,
                                      SitModifierType  *mask)
{
  if (SIT_SURFACE_DESTROYED (surface))
    return FALSE;

  sit_wayland_device_query_state (device, surface, x, y, mask);

  return *x >= 0 && *y >= 0 && *x < surface->width && *y < surface->height;
}

static void
sit_wayland_surface_set_input_region (SitSurface     *surface,
                                      cairo_region_t *input_region)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  g_clear_pointer (&impl->input_region, cairo_region_destroy);

  if (input_region)
    impl->input_region = cairo_region_copy (input_region);

  impl->input_region_dirty = TRUE;
}

static void
sit_wayland_surface_destroy (SitSurface *surface,
                             gboolean    foreign_destroy)
{
  SitFrameClock *frame_clock;

  /* Wayland surfaces can't be externally destroyed; we may possibly
   * eventually want to use this path at display close-down
   */
  g_return_if_fail (!foreign_destroy);

  sit_wayland_surface_hide_surface (surface);

  if (SIT_IS_TOPLEVEL (surface))
    sit_wayland_toplevel_destroy (SIT_TOPLEVEL (surface));

  sit_wayland_surface_destroy_wl_surface (SIT_WAYLAND_SURFACE (surface));

  frame_clock = sit_surface_get_frame_clock (surface);
  g_signal_handlers_disconnect_by_func (frame_clock, on_frame_clock_before_paint, surface);
  g_signal_handlers_disconnect_by_func (frame_clock, on_frame_clock_after_paint, surface);
}

static void
sit_wayland_surface_destroy_notify (SitSurface *surface)
{
  if (!SIT_SURFACE_DESTROYED (surface))
    {
      g_warning ("SitSurface %p unexpectedly destroyed", surface);
      _sit_surface_destroy (surface, TRUE);
    }

  g_object_unref (surface);
}

static double
sit_wayland_surface_get_scale (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  return sit_fractional_scale_to_double (&impl->scale);
}

static void
sit_wayland_surface_set_opaque_region (SitSurface     *surface,
                                       cairo_region_t *region)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  g_clear_pointer (&impl->opaque_region, cairo_region_destroy);
  impl->opaque_region = cairo_region_reference (region);
  impl->opaque_region_dirty = TRUE;
}

static void
sit_wayland_surface_default_handle_configure (SitWaylandSurface *surface)
{
}

static void
sit_wayland_surface_default_handle_frame (SitWaylandSurface *surface)
{
}

static void
sit_wayland_surface_default_hide_surface (SitWaylandSurface *surface)
{
}

static void
sit_wayland_surface_class_init (SitWaylandSurfaceClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitSurfaceClass *surface_class = SIT_SURFACE_CLASS (klass);

  object_class->constructed = sit_wayland_surface_constructed;
  object_class->dispose = sit_wayland_surface_dispose;
  object_class->finalize = sit_wayland_surface_finalize;

  surface_class->hide = sit_wayland_surface_hide;
  surface_class->get_geometry = sit_wayland_surface_get_geometry;
  surface_class->get_root_coords = sit_wayland_surface_get_root_coords;
  surface_class->get_device_state = sit_wayland_surface_get_device_state;
  surface_class->set_input_region = sit_wayland_surface_set_input_region;
  surface_class->destroy = sit_wayland_surface_destroy;
  surface_class->beep = sit_wayland_surface_beep;

  surface_class->destroy_notify = sit_wayland_surface_destroy_notify;
  surface_class->drag_begin = _sit_wayland_surface_drag_begin;
  surface_class->get_scale = sit_wayland_surface_get_scale;
  surface_class->get_buffer_size = sit_wayland_surface_get_buffer_size;
  surface_class->set_opaque_region = sit_wayland_surface_set_opaque_region;
  surface_class->request_layout = sit_wayland_surface_request_layout;
  surface_class->create_subsurface = sit_wayland_surface_create_subsurface;

  klass->handle_configure = sit_wayland_surface_default_handle_configure;
  klass->handle_frame = sit_wayland_surface_default_handle_frame;
  klass->hide_surface = sit_wayland_surface_default_hide_surface;
}

/* }}} */
/* {{{ Private Surface API */

struct wl_output *
sit_wayland_surface_get_wl_output (SitSurface *surface)
{
  SitWaylandSurface *impl;

  g_return_val_if_fail (SIT_IS_WAYLAND_SURFACE (surface), NULL);

  impl = SIT_WAYLAND_SURFACE (surface);
  /* We pick the head of the list as this is the last entered output */
  if (impl->display_server.outputs)
    return (struct wl_output *) impl->display_server.outputs->data;

  return NULL;
}

void
_sit_wayland_surface_offset_next_wl_buffer (SitSurface *surface,
                                            int         x,
                                            int         y)
{
  SitWaylandSurface *impl;

  g_return_if_fail (SIT_IS_WAYLAND_SURFACE (surface));

  impl = SIT_WAYLAND_SURFACE (surface);

  impl->pending_buffer_offset_x = x;
  impl->pending_buffer_offset_y = y;
}

/* }}} */
/* {{{ Surface API */

/**
 * sit_wayland_surface_get_wl_surface: (skip)
 * @surface: (type SitWaylandSurface): a `SitSurface`
 *
 * Returns the Wayland `wl_surface` of a `SitSurface`.
 *
 * Returns: (transfer none): a Wayland `wl_surface`
 */
struct wl_surface *
sit_wayland_surface_get_wl_surface (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_WAYLAND_SURFACE (surface), NULL);

  return SIT_WAYLAND_SURFACE (surface)->display_server.wl_surface;
}

/* }}}} */
/* vim:set foldmethod=marker: */
