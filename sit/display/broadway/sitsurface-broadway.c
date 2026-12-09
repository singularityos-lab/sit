/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-2007 Peter Mattis, Spencer Kimball,
 * Josh MacDonald, Ryan Lortie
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/. 
 */

#include "config.h"

#include "sitsurface-broadway.h"

#include "sitbroadwaydisplay.h"
#include "sitdeviceprivate.h"
#include "sitdisplay-broadway.h"
#include "sitdevice-broadway.h"
#include "sitdisplay.h"
#include "sitdragsurfaceprivate.h"
#include "sitbroadwayeventsource.h"
#include "sitframeclockidleprivate.h"
#include "sitpopupprivate.h"
#include "sitdisplayprivate-broadway.h"
#include "sitseatprivate.h"
#include "sitsurfaceprivate.h"
#include "sittextureprivate.h"
#include "sittoplevelprivate.h"

#include <graphene.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

G_DEFINE_TYPE (SitBroadwaySurface, sit_broadway_surface, SIT_TYPE_SURFACE)

static void
sit_broadway_surface_toplevel_resize (SitSurface *surface,
                                      int         width,
                                      int         height);

static void
sit_broadway_surface_set_geometry_hints (SitSurface        *surface,
                                         const SitGeometry *geometry,
                                         SitSurfaceHints    geom_mask);

static void
sit_broadway_surface_move_resize_internal (SitSurface *surface,
                                           gboolean    with_move,
                                           int         x,
                                           int         y,
                                           int         width,
                                           int         height);

static void
compute_toplevel_size (SitSurface *surface,
                       gboolean    resizible,
                       int        *width,
                       int        *height)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  SitDisplay *display = sit_surface_get_display (surface);
  SitMonitor *monitor;
  SitToplevelSize size;
  int bounds_width, bounds_height;
  SitGeometry geometry;
  SitSurfaceHints mask;

  monitor = sit_display_get_monitor_at_surface (display, surface);
  if (monitor)
    {
      SitRectangle monitor_geometry;

      sit_monitor_get_geometry (monitor, &monitor_geometry);
      bounds_width = monitor_geometry.width;
      bounds_height = monitor_geometry.height;
    }
  else
    {
      bounds_width = G_MAXINT;
      bounds_height = G_MAXINT;
    }

  sit_toplevel_size_init (&size, bounds_width, bounds_height);
  sit_toplevel_notify_compute_size (SIT_TOPLEVEL (surface), &size);
  g_warn_if_fail (size.width > 0);
  g_warn_if_fail (size.height > 0);
  *width = size.width;
  *height = size.height;
  impl->resizible = (impl->resizible && resizible);

  if (impl->resizible)
    {
      geometry.min_width = size.min_width;
      geometry.min_height = size.min_height;
      mask = SIT_HINT_MIN_SIZE;
    }
  else
    {
      geometry.max_width = geometry.min_width = size.width;
      geometry.max_height = geometry.min_height = size.height;
      mask = SIT_HINT_MIN_SIZE | SIT_HINT_MAX_SIZE;
    }
  sit_broadway_surface_set_geometry_hints (surface, &geometry, mask);

  if (!(surface->state & (SIT_TOPLEVEL_STATE_FULLSCREEN |
                          SIT_TOPLEVEL_STATE_MAXIMIZED |
                          SIT_TOPLEVEL_STATE_TILED |
                          SIT_TOPLEVEL_STATE_TOP_TILED |
                          SIT_TOPLEVEL_STATE_RIGHT_TILED |
                          SIT_TOPLEVEL_STATE_BOTTOM_TILED |
                          SIT_TOPLEVEL_STATE_LEFT_TILED |
                          SIT_TOPLEVEL_STATE_MINIMIZED)))
    {
      sit_surface_constrain_size (&geometry, mask,
				  size.width, size.height,
				  &size.width, &size.height);

      if (impl->last_computed_width != size.width ||
           impl->last_computed_height != size.height)
        {
          *width = size.width;
          *height = size.height;
          impl->last_computed_width = size.width;
          impl->last_computed_height = size.height;

	  sit_broadway_surface_toplevel_resize (surface, *width, *height);
        }
    }

  if (size.shadow.is_valid)
    {
      impl->shadow_left = size.shadow.left;
      impl->shadow_right = size.shadow.right;
      impl->shadow_top = size.shadow.top;
      impl->shadow_bottom = size.shadow.bottom;
    }
}

static gboolean
compute_size_idle (gpointer user_data)
{
  SitSurface *surface = user_data;
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  int width, height;

  impl->compute_size_source_id = 0;
  compute_toplevel_size (surface, TRUE, &width, &height);

  return G_SOURCE_REMOVE;
}

static void
on_frame_clock_after_update (SitFrameClock *clock,
                             SitSurface    *surface)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);

  if (impl->compute_size_source_id)
    {
      g_clear_handle_id (&impl->compute_size_source_id, g_source_remove);
      compute_size_idle (surface);
    }
}

/* We need to flush in an idle rather than AFTER_PAINT, as the clock
   is frozen during e.g. surface resizes so the paint will not happen
   and the surface resize request is never flushed. */
static void
queue_flush (SitSurface *surface)
{
  sit_broadway_display_flush_in_idle (sit_surface_get_display (surface));
}

static void
sit_broadway_surface_init (SitBroadwaySurface *impl)
{
}

static void
on_frame_clock_after_paint (SitFrameClock *clock,
                            SitSurface    *surface)
{
  SitDisplay *display = sit_surface_get_display (surface);
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  SitBroadwayDisplay *broadway_display;

  impl->pending_frame_counter = sit_frame_clock_get_frame_counter (clock);
  sit_surface_freeze_updates (surface);

  broadway_display = SIT_BROADWAY_DISPLAY (display);

  _sit_broadway_server_roundtrip (broadway_display->server, impl->id, _sit_display_get_next_serial (display));

  sit_display_flush (display);
}

static void
on_frame_clock_before_paint (SitFrameClock *clock,
                             SitSurface    *surface)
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
      timings->predicted_presentation_time = presentation_time + refresh_interval;
    }
  else
    {
      timings->predicted_presentation_time = timings->frame_time + refresh_interval / 2 + refresh_interval;
    }
}

static void
connect_frame_clock (SitSurface *surface)
{
  SitFrameClock *frame_clock = sit_surface_get_frame_clock (surface);

  g_signal_connect (frame_clock, "before-paint",
                    G_CALLBACK (on_frame_clock_before_paint), surface);
  g_signal_connect_after (frame_clock, "update",
			  G_CALLBACK (on_frame_clock_after_update), surface);
  g_signal_connect (frame_clock, "after-paint",
                    G_CALLBACK (on_frame_clock_after_paint), surface);
}

static void
disconnect_frame_clock (SitSurface *surface)
{
  SitFrameClock *frame_clock = sit_surface_get_frame_clock (surface);

  g_signal_handlers_disconnect_by_func (frame_clock,
                                        on_frame_clock_before_paint, surface);
  g_signal_handlers_disconnect_by_func (frame_clock,
                                        on_frame_clock_after_update, surface);
  g_signal_handlers_disconnect_by_func (frame_clock,
                                        on_frame_clock_after_paint, surface);
}

static void
sit_broadway_surface_constructed (GObject *object)
{
  SitBroadwaySurface *self = SIT_BROADWAY_SURFACE (object);
  SitSurface *surface = SIT_SURFACE (object);
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));

  if (!surface->parent)
    broadway_display->toplevels = g_list_prepend (broadway_display->toplevels, self);

  self->resizible = TRUE;
  self->id = _sit_broadway_server_new_surface (broadway_display->server,
                                               self->root_x,
                                               self->root_y,
                                               1, 1);
  g_hash_table_insert (broadway_display->id_ht, GINT_TO_POINTER (self->id), surface);

  g_object_ref (self);

  G_OBJECT_CLASS (sit_broadway_surface_parent_class)->constructed (object);

  connect_frame_clock (surface);
}

static void
sit_broadway_surface_finalize (GObject *object)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  g_return_if_fail (SIT_IS_BROADWAY_SURFACE (object));

  impl = SIT_BROADWAY_SURFACE (object);

  _sit_broadway_surface_grab_check_destroy (SIT_SURFACE (impl));

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (SIT_SURFACE (impl)));

  g_hash_table_remove (broadway_display->id_ht, GINT_TO_POINTER (impl->id));

  if (impl->cursor)
    g_object_unref (impl->cursor);

  broadway_display->toplevels = g_list_remove (broadway_display->toplevels, impl);

  G_OBJECT_CLASS (sit_broadway_surface_parent_class)->finalize (object);
}

static gboolean
thaw_updates_cb (SitSurface *surface)
{
  if (!SIT_SURFACE_DESTROYED (surface))
    sit_surface_thaw_updates (surface);
  g_object_unref (surface);
  return G_SOURCE_REMOVE;
}

void
_sit_broadway_roundtrip_notify (SitSurface  *surface,
                                guint32      tag,
                                gboolean     local_reply)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  SitFrameClock *clock = sit_surface_get_frame_clock (surface);
  SitFrameTimings *timings;

  timings = sit_frame_clock_get_timings (clock, impl->pending_frame_counter);
  impl->pending_frame_counter = 0;

  /* If there is no remote web client, rate limit update to once a second */
  if (local_reply)
    g_timeout_add_seconds (1, (GSourceFunc)thaw_updates_cb, g_object_ref (surface));
  else
    sit_surface_thaw_updates (surface);

  if (timings)
    {
      timings->refresh_interval = 33333; /* default to 1/30th of a second */
      // This isn't quite right, since we've done a roundtrip back too, can we do better?
      timings->presentation_time = g_get_monotonic_time ();
      timings->complete = TRUE;


      if ((_sit_debug_flags & SIT_DISPLAY_DEBUG_FRAMES) != 0)
        _sit_frame_clock_debug_print_timings (clock, timings);

  if (SIT_PROFILER_IS_RUNNING)
    _sit_frame_clock_add_timings_to_profiler (clock, timings);
    }
}

static void
_sit_broadway_surface_destroy (SitSurface *surface,
                               gboolean    foreign_destroy)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  impl = SIT_BROADWAY_SURFACE (surface);

  disconnect_frame_clock (surface);

  if (impl->node_data)
    g_array_unref (impl->node_data);
  if (impl->node_data_textures)
    g_ptr_array_unref (impl->node_data_textures);

  _sit_broadway_surface_grab_check_destroy (surface);

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));
  g_hash_table_remove (broadway_display->id_ht, GINT_TO_POINTER (impl->id));

  _sit_broadway_server_destroy_surface (broadway_display->server, impl->id);
}

void
sit_broadway_surface_set_nodes (SitSurface *surface,
                                GArray     *nodes,
                                GPtrArray  *node_textures)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  impl = SIT_BROADWAY_SURFACE (surface);

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));

  if (nodes)
    g_array_ref (nodes);
  if (impl->node_data)
    g_array_unref (impl->node_data);
  impl->node_data = nodes;

  if (node_textures)
    g_ptr_array_ref (node_textures);
  if (impl->node_data_textures)
    g_ptr_array_unref (impl->node_data_textures);
  impl->node_data_textures = node_textures;

  sit_broadway_server_surface_set_nodes (broadway_display->server, impl->id, impl->node_data);
}

/* This function is called when the XSurface is really gone.
 */
static void
sit_broadway_surface_destroy_notify (SitSurface *surface)
{
  if (!SIT_SURFACE_DESTROYED (surface))
    _sit_surface_destroy (surface, TRUE);

  g_object_unref (surface);
}

static void
sit_broadway_surface_show (SitSurface *surface,
                           gboolean    already_mapped)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  impl = SIT_BROADWAY_SURFACE (surface);
  impl->visible = TRUE;

  /* FIXME: update state ? */

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));
  if (_sit_broadway_server_surface_show (broadway_display->server, impl->id))
    queue_flush (surface);

}

static void
sit_broadway_surface_hide (SitSurface *surface)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  impl = SIT_BROADWAY_SURFACE (surface);
  impl->visible = FALSE;

  /* FIXME: update state ? */

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));

  _sit_broadway_surface_grab_check_unmap (surface,
                                         _sit_broadway_server_get_next_serial (broadway_display->server));
  g_clear_handle_id (&impl->compute_size_source_id, g_source_remove);

  if (_sit_broadway_server_surface_hide (broadway_display->server, impl->id))
    queue_flush (surface);

  _sit_surface_clear_update_area (surface);
}

static double
sit_broadway_surface_get_scale (SitSurface *surface)
{
  return SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface))->scale_factor;
}

static void
sync_child_root_pos (SitSurface *parent)
{
  SitBroadwaySurface *parent_impl = SIT_BROADWAY_SURFACE (parent);
  SitBroadwayDisplay *broadway_display;
  GList *l;

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (parent));

  for (l = parent->children; l; l = l->next)
    {
      SitBroadwaySurface *child_impl = l->data;
      SitSurface *child = SIT_SURFACE (child_impl);
      int root_x, root_y;

      root_x = child->x + parent_impl->root_x;
      root_y = child->y + parent_impl->root_y;

      if (root_x != child_impl->root_x ||
          root_y != child_impl->root_y)
        {
          child_impl->root_x = root_x;
          child_impl->root_y = root_y;

          _sit_broadway_server_surface_move_resize (broadway_display->server,
                                                    child_impl->id,
                                                    TRUE,
                                                    child_impl->root_x, child_impl->root_y,
                                                    child->width, child->height);
          sync_child_root_pos (child);
        }
    }
}

/* x, y is relative to parent */
static void
sit_broadway_surface_move_resize_internal (SitSurface *surface,
                                           gboolean    with_move,
                                           int         x,
                                           int         y,
                                           int         width,
                                           int         height)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  SitBroadwayDisplay *broadway_display;
  gboolean size_changed;

  if (with_move)
    {
      surface->x = x;
      surface->y = y;
      impl->root_x = x;
      impl->root_y = y;
      if (surface->parent)
        {
          SitBroadwaySurface *parent_impl = SIT_BROADWAY_SURFACE (surface->parent);
          impl->root_x += parent_impl->root_x;
          impl->root_y += parent_impl->root_y;
        }
    }

  size_changed = FALSE;

  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));

  if (width > 0 || height > 0)
    {
      if (width < 1)
        width = 1;

      if (height < 1)
        height = 1;

      if (width != surface->width ||
          height != surface->height)
        {
          size_changed = TRUE;

          /* Resize clears the content */
          impl->dirty = TRUE;
          impl->last_synced = FALSE;

          surface->width = width;
          surface->height = height;
        }
    }

  _sit_broadway_server_surface_move_resize (broadway_display->server,
                                            impl->id,
                                            with_move,
                                            impl->root_x, impl->root_y,
                                            surface->width, surface->height);
  sync_child_root_pos (surface);

  queue_flush (surface);
  if (size_changed)
    {
      surface->resize_count++;
      _sit_surface_update_size (surface);
    }
}

void
sit_broadway_surface_move_resize (SitSurface *surface,
                                  int         x,
                                  int         y,
                                  int         width,
                                  int         height)
{
  sit_broadway_surface_move_resize_internal (surface, TRUE,
                                             x, y,
                                             width, height);
}

static void
sit_broadway_surface_toplevel_resize (SitSurface *surface,
                                      int         width,
                                      int         height)
{
  sit_broadway_surface_move_resize_internal (surface, FALSE,
                                             0, 0,
                                             width, height);
}

static void
sit_broadway_surface_move (SitSurface *surface,
                           int         x,
                           int         y)
{
  sit_broadway_surface_move_resize_internal (surface, TRUE, x, y, -1, -1);
}

static void
sit_broadway_surface_layout_popup (SitSurface     *surface,
                                   int             width,
                                   int             height,
                                   SitPopupLayout *layout)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  SitMonitor *monitor;
  SitRectangle bounds;
  SitRectangle final_rect;
  int x, y;

  monitor = sit_surface_get_layout_monitor (surface, layout,
                                            sit_monitor_get_geometry);
  sit_monitor_get_geometry (monitor, &bounds);

  sit_surface_layout_popup_helper (surface,
                                   width,
                                   height,
                                   impl->shadow_left,
                                   impl->shadow_right,
                                   impl->shadow_top,
                                   impl->shadow_bottom,
                                   monitor,
                                   &bounds,
                                   layout,
                                   &final_rect);

  x = final_rect.x;
  y = final_rect.y;

  if (final_rect.width != surface->width ||
      final_rect.height != surface->height)
    {
      sit_broadway_surface_move_resize (surface,
                                        x,
                                        y,
                                        final_rect.width,
                                        final_rect.height);
    }
  else
    {
      sit_broadway_surface_move (surface, x, y);
    }
}

static void
show_popup (SitSurface *surface)
{
  sit_surface_set_is_mapped (surface, TRUE);
  sit_broadway_surface_show (surface, FALSE);
  sit_surface_invalidate_rect (surface, NULL);
}

static void
show_grabbing_popup (SitSeat    *seat,
                     SitSurface *surface,
                     gpointer    user_data)
{
  show_popup (surface);
}

static gboolean
sit_broadway_surface_present_popup (SitSurface     *surface,
                                    int             width,
                                    int             height,
                                    SitPopupLayout *layout)
{
  sit_broadway_surface_layout_popup (surface, width, height, layout);

  if (SIT_SURFACE_IS_MAPPED (surface))
    return TRUE;

  if (surface->autohide)
    {
      sit_seat_grab (sit_display_get_default_seat (surface->display),
                     surface,
                     SIT_SEAT_CAPABILITY_ALL,
                     TRUE,
                     NULL, NULL,
                     show_grabbing_popup, NULL);
    }
  else
    {
      show_popup (surface);
    }

  return SIT_SURFACE_IS_MAPPED (surface);
}

static void
sit_broadway_surface_focus (SitSurface *surface,
                            guint32    timestamp)
{
  SitBroadwaySurface *impl;
  SitBroadwayDisplay *broadway_display;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  impl = SIT_BROADWAY_SURFACE (surface);
  broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));
  _sit_broadway_server_surface_focus (broadway_display->server,
                                      impl->id);
}

static void
sit_broadway_surface_set_geometry_hints (SitSurface        *surface,
                                         const SitGeometry *geometry,
                                         SitSurfaceHints    geom_mask)
{
  SitBroadwaySurface *impl;

  impl = SIT_BROADWAY_SURFACE (surface);

  impl->geometry_hints = *geometry;
  impl->geometry_hints_mask = geom_mask;
}

static void
sit_broadway_surface_set_title (SitSurface  *surface,
                                const char *title)
{
}

static void
sit_broadway_surface_set_startup_id (SitSurface  *surface,
                                     const char *startup_id)
{
}

static void
sit_broadway_surface_set_transient_for (SitSurface *surface,
                                        SitSurface *parent)
{
  SitBroadwayDisplay *display;
  SitBroadwaySurface *impl;
  int parent_id;

  impl = SIT_BROADWAY_SURFACE (surface);

  /* We treat the real parent as a default transient for to get stacking right */
  if (parent == NULL)
    parent = surface->parent;

  parent_id = 0;
  if (parent)
    parent_id = SIT_BROADWAY_SURFACE (parent)->id;

  impl->transient_for = parent_id;

  display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));
  _sit_broadway_server_surface_set_transient_for (display->server, impl->id, impl->transient_for);
}

static void
sit_broadway_surface_set_modal_hint (SitSurface *surface,
                                     gboolean   modal)
 {
  SitBroadwayDisplay *display;
  SitBroadwaySurface *impl;

  impl = SIT_BROADWAY_SURFACE (surface);

  impl->modal_hint = modal;

  display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));
  _sit_broadway_server_surface_set_modal_hint (display->server, impl->id, impl->modal_hint);
 }

static void
sit_broadway_surface_get_geometry (SitSurface *surface,
                                   int        *x,
                                   int        *y,
                                   int        *width,
                                   int        *height)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  /* TODO: These should really roundtrip to the client to get the current data */

  if (x)
    *x = surface->x;
  if (y)
    *y = surface->y;
  if (width)
    *width = surface->width;
  if (height)
    *height = surface->height;

}

static void
sit_broadway_surface_get_root_coords (SitSurface *surface,
                                      int         x,
                                      int         y,
                                      int        *root_x,
                                      int        *root_y)
{
  SitBroadwaySurface *impl;

  impl = SIT_BROADWAY_SURFACE (surface);

  if (root_x)
    *root_x = x + impl->root_x;
  if (root_y)
    *root_y = y + impl->root_y;
}

static gboolean
sit_broadway_surface_get_device_state (SitSurface      *surface,
                                       SitDevice       *device,
                                       double          *x,
                                       double          *y,
                                       SitModifierType *mask)
{
  g_return_val_if_fail (surface == NULL || SIT_IS_SURFACE (surface), FALSE);

  if (SIT_SURFACE_DESTROYED (surface))
    return FALSE;

  sit_broadway_device_query_state (device, surface, x, y, mask);

  return *x >= 0 && *y >= 0 && *x < surface->width && *y < surface->height;
}

static void
sit_broadway_surface_set_input_region (SitSurface     *surface,
                                       cairo_region_t *shape_region)
{
}

static void
sit_broadway_surface_minimize (SitSurface *surface)
{
  if (SIT_SURFACE_DESTROYED (surface))
    return;
}

static void
sit_broadway_surface_unminimize (SitSurface *surface)
{
  if (SIT_SURFACE_DESTROYED (surface))
    return;
}

static void
sit_broadway_surface_maximize (SitSurface *surface)
{
  SitBroadwaySurface *impl;
  SitDisplay *display;
  SitRectangle geom;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  impl = SIT_BROADWAY_SURFACE (surface);

  if (impl->maximized)
    return;

  impl->maximized = TRUE;

  sit_synthesize_surface_state (surface, 0, SIT_TOPLEVEL_STATE_MAXIMIZED);

  impl->pre_maximize_x = surface->x;
  impl->pre_maximize_y = surface->y;
  impl->pre_maximize_width = surface->width;
  impl->pre_maximize_height = surface->height;

  display = sit_surface_get_display (surface);
  sit_monitor_get_geometry (SIT_BROADWAY_DISPLAY (display)->monitor, &geom);

  sit_broadway_surface_move_resize (surface,
                                    geom.x, geom.y,
                                    geom.width, geom.height);
}

static void
sit_broadway_surface_unmaximize (SitSurface *surface)
{
  SitBroadwaySurface *impl;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  impl = SIT_BROADWAY_SURFACE (surface);

  if (!impl->maximized)
    return;

  impl->maximized = FALSE;

  sit_synthesize_surface_state (surface, SIT_TOPLEVEL_STATE_MAXIMIZED, 0);

  sit_broadway_surface_move_resize (surface,
                                    impl->pre_maximize_x,
                                    impl->pre_maximize_y,
                                    impl->pre_maximize_width,
                                    impl->pre_maximize_height);
}

typedef struct _MoveResizeData MoveResizeData;

struct _MoveResizeData
{
  SitDisplay *display;

  SitSurface *moveresize_surface;
  SitSurface *moveresize_emulation_surface;
  gboolean is_resize;
  SitSurfaceEdge resize_edge;
  int moveresize_button;
  int moveresize_x;
  int moveresize_y;
  int moveresize_orig_x;
  int moveresize_orig_y;
  int moveresize_orig_width;
  int moveresize_orig_height;
  long moveresize_process_time;
  SitSurfaceHints moveresize_geom_mask;
  SitGeometry moveresize_geometry;
  BroadwayInputMsg *moveresize_pending_event;
};

static MoveResizeData *
get_move_resize_data (SitDisplay *display,
                      gboolean    create)
{
  SitBroadwayDisplay *broadway_display;
  MoveResizeData *mv_resize;

  broadway_display = SIT_BROADWAY_DISPLAY (display);

  mv_resize = broadway_display->move_resize_data;

  if (!mv_resize && create)
    {
      mv_resize = g_new0 (MoveResizeData, 1);
      mv_resize->display = display;

      broadway_display->move_resize_data = mv_resize;
    }

  return mv_resize;
}

static void
update_pos (MoveResizeData *mv_resize,
            int             new_root_x,
            int             new_root_y)
{
  int dx, dy;

  dx = new_root_x - mv_resize->moveresize_x;
  dy = new_root_y - mv_resize->moveresize_y;

  if (mv_resize->is_resize)
    {
      int x, y, w, h;

      x = mv_resize->moveresize_orig_x;
      y = mv_resize->moveresize_orig_y;

      w = mv_resize->moveresize_orig_width;
      h = mv_resize->moveresize_orig_height;

      switch (mv_resize->resize_edge)
        {
        case SIT_SURFACE_EDGE_NORTH_WEST:
          x += dx;
          y += dy;
          w -= dx;
          h -= dy;
          break;
        case SIT_SURFACE_EDGE_NORTH:
          y += dy;
          h -= dy;
          break;
        case SIT_SURFACE_EDGE_NORTH_EAST:
          y += dy;
          h -= dy;
          w += dx;
          break;
        case SIT_SURFACE_EDGE_SOUTH_WEST:
          h += dy;
          x += dx;
          w -= dx;
          break;
        case SIT_SURFACE_EDGE_SOUTH_EAST:
          w += dx;
          h += dy;
          break;
        case SIT_SURFACE_EDGE_SOUTH:
          h += dy;
          break;
        case SIT_SURFACE_EDGE_EAST:
          w += dx;
          break;
        case SIT_SURFACE_EDGE_WEST:
          x += dx;
          w -= dx;
          break;
        default:
          break;
        }

      x = MAX (x, 0);
      y = MAX (y, 0);
      w = MAX (w, 1);
      h = MAX (h, 1);

      if (mv_resize->moveresize_geom_mask)
        {
          sit_surface_constrain_size (&mv_resize->moveresize_geometry,
                                     mv_resize->moveresize_geom_mask,
                                     w, h, &w, &h);
        }

      sit_broadway_surface_move_resize (mv_resize->moveresize_surface,
                                        x, y, w, h);
    }
  else
    {
      int x, y;

      x = mv_resize->moveresize_orig_x + dx;
      y = mv_resize->moveresize_orig_y + dy;

      sit_broadway_surface_move (mv_resize->moveresize_surface, x, y);
    }
}

static void
finish_drag (MoveResizeData *mv_resize)
{
  sit_surface_destroy (mv_resize->moveresize_emulation_surface);
  mv_resize->moveresize_emulation_surface = NULL;
  g_object_unref (mv_resize->moveresize_surface);
  mv_resize->moveresize_surface = NULL;
  g_clear_pointer (&mv_resize->moveresize_pending_event, g_free);
}

static gboolean
moveresize_lookahead (SitDisplay *display,
                      MoveResizeData *mv_resize,
                      BroadwayInputMsg *event)
{
  SitBroadwayDisplay *broadway_display;

  broadway_display = SIT_BROADWAY_DISPLAY (display);

  return !_sit_broadway_server_lookahead_event (broadway_display->server, "mb");
}

gboolean
_sit_broadway_moveresize_handle_event (SitDisplay *display,
                                       BroadwayInputMsg *event)
{
  guint button_mask = 0;
  MoveResizeData *mv_resize = get_move_resize_data (display, FALSE);

  if (!mv_resize || !mv_resize->moveresize_surface)
    return FALSE;

  button_mask = SIT_BUTTON1_MASK << (mv_resize->moveresize_button - 1);

  switch (event->base.type)
    {
    case BROADWAY_EVENT_TOUCH:
      if (event->touch.touch_type == 2) /* END */
        {
          update_pos (mv_resize,
                      event->touch.root_x,
                      event->touch.root_y);

          finish_drag (mv_resize);
        }
      else if (event->touch.touch_type == 1) /* UPDATE */
        {
          if (mv_resize->moveresize_surface->resize_count > 0)
            {
              if (mv_resize->moveresize_pending_event)
                *mv_resize->moveresize_pending_event = *event;
              else
                mv_resize->moveresize_pending_event =
                  g_memdup2 (event, sizeof (BroadwayInputMsg));

              break;
            }
          update_pos (mv_resize,
                      event->touch.root_x,
                      event->touch.root_y);
        }

      break;

    case BROADWAY_EVENT_POINTER_MOVE:
      if (mv_resize->moveresize_surface->resize_count > 0)
        {
          if (mv_resize->moveresize_pending_event)
            *mv_resize->moveresize_pending_event = *event;
          else
            mv_resize->moveresize_pending_event =
              g_memdup2 (event, sizeof (BroadwayInputMsg));

          break;
        }
      if (!moveresize_lookahead (display, mv_resize, event))
        break;

      update_pos (mv_resize,
                  event->pointer.root_x,
                  event->pointer.root_y);

      /* This should never be triggered in normal cases, but in the
       * case where the drag started without an implicit grab being
       * in effect, we could miss the release if it occurs before
       * we grab the pointer; this ensures that we will never
       * get a permanently stuck grab.
       */
      if ((event->pointer.state & button_mask) == 0)
        finish_drag (mv_resize);
      break;

    case BROADWAY_EVENT_BUTTON_RELEASE:
      update_pos (mv_resize,
                  event->pointer.root_x,
                  event->pointer.root_y);

      if (event->button.button == mv_resize->moveresize_button)
        finish_drag (mv_resize);
      break;
    default:
      break;
    }
  return TRUE;
}

gboolean
_sit_broadway_moveresize_configure_done (SitDisplay *display,
                                         SitSurface  *surface)
{
  BroadwayInputMsg *tmp_event;
  MoveResizeData *mv_resize = get_move_resize_data (display, FALSE);

  sit_surface_request_layout (surface);

  if (!mv_resize || surface != mv_resize->moveresize_surface)
    return FALSE;

  if (mv_resize->moveresize_pending_event)
    {
      tmp_event = mv_resize->moveresize_pending_event;
      mv_resize->moveresize_pending_event = NULL;
      _sit_broadway_moveresize_handle_event (display, tmp_event);
      g_free (tmp_event);
    }

  return TRUE;
}

static SitSurface *
sit_broadway_drag_surface_new (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DRAG_SURFACE,
                       "display", display,
                       NULL);
}

static void
create_moveresize_surface (MoveResizeData *mv_resize,
                           guint32         timestamp)
{
  SitGrabStatus status;
  SitSeat *seat;
  SitDevice *pointer;

  g_assert (mv_resize->moveresize_emulation_surface == NULL);

  mv_resize->moveresize_emulation_surface =
      sit_broadway_drag_surface_new (mv_resize->display);

  sit_broadway_surface_move_resize_internal (mv_resize->moveresize_emulation_surface, TRUE, -100, -100, 1, 1);
  sit_broadway_surface_show (mv_resize->moveresize_emulation_surface, FALSE);

  seat = sit_display_get_default_seat (mv_resize->display);
  pointer = sit_seat_get_pointer (seat);

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS;
  status = sit_device_grab (pointer,
                            mv_resize->moveresize_emulation_surface,
                            FALSE,
                            SIT_BUTTON_RELEASE_MASK |
                            SIT_POINTER_MOTION_MASK,
                            NULL,
                            timestamp);
  G_GNUC_END_IGNORE_DEPRECATIONS;

  if (status != SIT_GRAB_SUCCESS)
    {
      /* If this fails, some other client has grabbed the surface
       * already.
       */
      finish_drag (mv_resize);
    }

  mv_resize->moveresize_process_time = 0;
}

static void
calculate_unmoving_origin (MoveResizeData *mv_resize)
{
  sit_surface_get_geometry (mv_resize->moveresize_surface,
                            &mv_resize->moveresize_orig_x,
                            &mv_resize->moveresize_orig_y,
                            NULL, NULL);
}

static void
sit_broadway_toplevel_begin_resize (SitToplevel    *toplevel,
                                    SitSurfaceEdge  edge,
                                    SitDevice      *device,
                                    int             button,
                                    double          x,
                                    double          y,
                                    guint32         timestamp)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  MoveResizeData *mv_resize;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (impl->maximized)
    return;

  mv_resize = get_move_resize_data (sit_surface_get_display (surface), TRUE);

  if (mv_resize->moveresize_surface != NULL)
    return; /* already a drag operation in progress */

  mv_resize->is_resize = TRUE;
  mv_resize->moveresize_button = button;
  mv_resize->resize_edge = edge;
  mv_resize->moveresize_x = x + surface->x;
  mv_resize->moveresize_y = y + surface->y;
  mv_resize->moveresize_surface = g_object_ref (surface);

  mv_resize->moveresize_orig_width = sit_surface_get_width (surface);
  mv_resize->moveresize_orig_height = sit_surface_get_height (surface);

  mv_resize->moveresize_geom_mask = impl->geometry_hints_mask;
  mv_resize->moveresize_geometry = impl->geometry_hints;

  calculate_unmoving_origin (mv_resize);

  create_moveresize_surface (mv_resize, timestamp);
}

static void
sit_broadway_toplevel_begin_move (SitToplevel *toplevel,
                                  SitDevice   *device,
                                  int          button,
                                  double       x,
                                  double       y,
                                  guint32      timestamp)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);
  MoveResizeData *mv_resize;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (impl->maximized)
    return;

  mv_resize = get_move_resize_data (sit_surface_get_display (surface), TRUE);

  if (mv_resize->moveresize_surface != NULL)
    return; /* already a drag operation in progress */

  mv_resize->is_resize = FALSE;
  mv_resize->moveresize_button = button;
  mv_resize->moveresize_x = x + surface->x;
  mv_resize->moveresize_y = y + surface->y;
  mv_resize->moveresize_surface = g_object_ref (surface);

  mv_resize->moveresize_orig_width = sit_surface_get_width (surface);
  mv_resize->moveresize_orig_height = sit_surface_get_height (surface);

  mv_resize->moveresize_geom_mask = impl->geometry_hints_mask;
  mv_resize->moveresize_geometry = impl->geometry_hints;

  calculate_unmoving_origin (mv_resize);

  create_moveresize_surface (mv_resize, timestamp);
}

static gboolean
sit_broadway_surface_beep (SitSurface *surface)
{
  return FALSE;
}

static void
sit_broadway_surface_request_layout (SitSurface *surface)
{
  SitBroadwaySurface *impl = SIT_BROADWAY_SURFACE (surface);

  if (!impl->compute_size_source_id &&
      SIT_IS_TOPLEVEL (surface))
    {
      impl->compute_size_source_id = g_idle_add_full (G_PRIORITY_HIGH - 10,
                                                      compute_size_idle,
                                                      surface,
                                                      NULL);
    }
}

static gboolean
sit_broadway_surface_compute_size (SitSurface *surface)
{
  int width, height;

  if (SIT_IS_TOPLEVEL (surface))
    {
      compute_toplevel_size (surface, TRUE, &width, &height);
    }
  else
    {
      width = sit_surface_get_width(surface);
      height = sit_surface_get_height(surface);

      sit_broadway_surface_move_resize_internal (surface, FALSE,
						 0, 0,
						 width,
						 height);
    }
  return FALSE;
}

static void
sit_broadway_surface_class_init (SitBroadwaySurfaceClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitSurfaceClass *impl_class = SIT_SURFACE_CLASS (klass);

  object_class->constructed = sit_broadway_surface_constructed;
  object_class->finalize = sit_broadway_surface_finalize;

  impl_class->hide = sit_broadway_surface_hide;
  impl_class->get_geometry = sit_broadway_surface_get_geometry;
  impl_class->get_root_coords = sit_broadway_surface_get_root_coords;
  impl_class->get_device_state = sit_broadway_surface_get_device_state;
  impl_class->set_input_region = sit_broadway_surface_set_input_region;
  impl_class->destroy = _sit_broadway_surface_destroy;
  impl_class->beep = sit_broadway_surface_beep;
  impl_class->destroy_notify = sit_broadway_surface_destroy_notify;
  impl_class->drag_begin = _sit_broadway_surface_drag_begin;
  impl_class->get_scale = sit_broadway_surface_get_scale;
  impl_class->request_layout = sit_broadway_surface_request_layout;
  impl_class->compute_size = sit_broadway_surface_compute_size;
}

#define LAST_PROP 1

typedef struct
{
  SitBroadwaySurface parent_instance;
} SitBroadwayPopup;

typedef struct
{
  SitBroadwaySurfaceClass parent_class;
} SitBroadwayPopupClass;

static void sit_broadway_popup_iface_init (SitPopupInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitBroadwayPopup, sit_broadway_popup, SIT_TYPE_BROADWAY_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_POPUP,
                                                sit_broadway_popup_iface_init))

static void
sit_broadway_popup_init (SitBroadwayPopup *popup)
{
}

static void
sit_broadway_popup_constructed (GObject *object)
{
  SitBroadwaySurface *self = SIT_BROADWAY_SURFACE (object);
  SitSurface *surface = SIT_SURFACE (self);
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (sit_surface_get_display (surface));

  self->root_x = SIT_BROADWAY_SURFACE (surface->parent)->root_x;
  self->root_y = SIT_BROADWAY_SURFACE (surface->parent)->root_y;

  sit_surface_set_frame_clock (surface, sit_surface_get_frame_clock (surface->parent));

  G_OBJECT_CLASS (sit_broadway_popup_parent_class)->constructed (object);

  /* We treat the real parent as a default transient for to get stacking right */
  self->transient_for = SIT_BROADWAY_SURFACE (surface->parent)->id;
  _sit_broadway_server_surface_set_transient_for (broadway_display->server, self->id, self->transient_for);
}

static void
sit_broadway_popup_get_property (GObject    *object,
                                 guint       prop_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case LAST_PROP + SIT_POPUP_PROP_PARENT:
      g_value_set_object (value, surface->parent);
      break;

    case LAST_PROP + SIT_POPUP_PROP_AUTOHIDE:
      g_value_set_boolean (value, surface->autohide);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_broadway_popup_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case LAST_PROP + SIT_POPUP_PROP_PARENT:
      surface->parent = g_value_dup_object (value);
      if (surface->parent != NULL)
        surface->parent->children = g_list_prepend (surface->parent->children, surface);
      break;

    case LAST_PROP + SIT_POPUP_PROP_AUTOHIDE:
      surface->autohide = g_value_get_boolean (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_broadway_popup_class_init (SitBroadwayPopupClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->constructed = sit_broadway_popup_constructed;
  object_class->get_property = sit_broadway_popup_get_property;
  object_class->set_property = sit_broadway_popup_set_property;

  sit_popup_install_properties (object_class, 1);
}

static gboolean
sit_broadway_popup_present (SitPopup       *popup,
                            int             width,
                            int             height,
                            SitPopupLayout *layout)
{
  return sit_broadway_surface_present_popup (SIT_SURFACE (popup), width, height, layout);
}

static SitGravity
sit_broadway_popup_get_surface_anchor (SitPopup *popup)
{
  return SIT_SURFACE (popup)->popup.surface_anchor;
}

static SitGravity
sit_broadway_popup_get_rect_anchor (SitPopup *popup)
{
  return SIT_SURFACE (popup)->popup.rect_anchor;
}

static int
sit_broadway_popup_get_position_x (SitPopup *popup)
{
  return SIT_SURFACE (popup)->x;
}

static int
sit_broadway_popup_get_position_y (SitPopup *popup)
{
  return SIT_SURFACE (popup)->y;
}

static void
sit_broadway_popup_iface_init (SitPopupInterface *iface)
{
  iface->present = sit_broadway_popup_present;
  iface->get_surface_anchor = sit_broadway_popup_get_surface_anchor;
  iface->get_rect_anchor = sit_broadway_popup_get_rect_anchor;
  iface->get_position_x = sit_broadway_popup_get_position_x;
  iface->get_position_y = sit_broadway_popup_get_position_y;
}

typedef struct
{
  SitBroadwaySurface parent_instance;
} SitBroadwayToplevel;

typedef struct
{
  SitBroadwaySurfaceClass parent_class;
} SitBroadwayToplevelClass;

static void sit_broadway_toplevel_iface_init (SitToplevelInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitBroadwayToplevel, sit_broadway_toplevel, SIT_TYPE_BROADWAY_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TOPLEVEL,
                                                sit_broadway_toplevel_iface_init))

static void
sit_broadway_toplevel_init (SitBroadwayToplevel *toplevel)
{
}

static void
sit_broadway_toplevel_constructed (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitFrameClock *frame_clock;

  frame_clock = _sit_frame_clock_idle_new ();
  sit_surface_set_frame_clock (surface, frame_clock);
  g_object_unref (frame_clock);

  G_OBJECT_CLASS (sit_broadway_toplevel_parent_class)->constructed (object);
}

static void
sit_broadway_toplevel_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case LAST_PROP + SIT_TOPLEVEL_PROP_TITLE:
      sit_broadway_surface_set_title (surface, g_value_get_string (value));
      g_object_notify_by_pspec (G_OBJECT (surface), pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_STARTUP_ID:
      sit_broadway_surface_set_startup_id (surface, g_value_get_string (value));
      g_object_notify_by_pspec (G_OBJECT (surface), pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TRANSIENT_FOR:
      sit_broadway_surface_set_transient_for (surface, g_value_get_object (value));
      g_object_notify_by_pspec (G_OBJECT (surface), pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_MODAL:
      sit_broadway_surface_set_modal_hint (surface, g_value_get_boolean (value));
      g_object_notify_by_pspec (G_OBJECT (surface), pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_ICON_LIST:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DECORATED:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DELETABLE:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_GRAVITY:
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_broadway_toplevel_get_property (GObject    *object,
                                    guint       prop_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case LAST_PROP + SIT_TOPLEVEL_PROP_STATE:
      g_value_set_flags (value, surface->state);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TITLE:
      g_value_set_string (value, "");
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_STARTUP_ID:
      g_value_set_string (value, "");
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TRANSIENT_FOR:
      g_value_set_object (value, surface->transient_for);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_MODAL:
      g_value_set_boolean (value, surface->modal_hint);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_ICON_LIST:
      g_value_set_pointer (value, NULL);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DECORATED:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DELETABLE:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED:
      g_value_set_boolean (value, surface->shortcuts_inhibited);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_CAPABILITIES:
      g_value_set_flags (value, SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE |
                                SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN |
                                SIT_TOPLEVEL_CAPABILITIES_MINIMIZE);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_GRAVITY:
      g_value_set_boolean (value, SIT_GRAVITY_NORTH_EAST);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_broadway_toplevel_class_init (SitBroadwayToplevelClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->constructed = sit_broadway_toplevel_constructed;
  object_class->get_property = sit_broadway_toplevel_get_property;
  object_class->set_property = sit_broadway_toplevel_set_property;

  sit_toplevel_install_properties (object_class, 1);
}

static void
show_surface (SitSurface *surface)
{
  gboolean was_mapped;

  if (surface->destroyed)
    return;

  was_mapped = SIT_SURFACE_IS_MAPPED (surface);

  if (!was_mapped)
    sit_surface_set_is_mapped (surface, TRUE);

  sit_broadway_surface_show (surface, FALSE);

  if (!was_mapped)
    sit_surface_invalidate_rect (surface, NULL);
}

static void
sit_broadway_toplevel_present (SitToplevel       *toplevel,
                               SitToplevelLayout *layout)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  int width, height;
  gboolean maximize;

  sit_broadway_surface_unminimize (surface);

  compute_toplevel_size (surface, sit_toplevel_layout_get_resizable (layout), &width, &height);

  if (sit_toplevel_layout_get_maximized (layout, &maximize))
    {
      if (maximize)
        sit_broadway_surface_maximize (surface);
      else
        sit_broadway_surface_unmaximize (surface);
    }

  sit_surface_request_layout (surface);
  show_surface (surface);
}

static gboolean
sit_broadway_toplevel_minimize (SitToplevel *toplevel)
{
  sit_broadway_surface_minimize (SIT_SURFACE (toplevel));

  return TRUE;
}

static void
sit_broadway_toplevel_focus (SitToplevel *toplevel,
                             guint32      timestamp)
{
  sit_broadway_surface_focus (SIT_SURFACE (toplevel), timestamp);
}

static void
sit_broadway_toplevel_iface_init (SitToplevelInterface *iface)
{
  iface->present = sit_broadway_toplevel_present;
  iface->minimize = sit_broadway_toplevel_minimize;
  iface->focus = sit_broadway_toplevel_focus;
  iface->begin_resize = sit_broadway_toplevel_begin_resize;
  iface->begin_move = sit_broadway_toplevel_begin_move;
}

typedef struct
{
  SitBroadwaySurface parent_instance;
} SitBroadwayDragSurface;

typedef struct
{
  SitBroadwaySurfaceClass parent_class;
} SitBroadwayDragSurfaceClass;

static void sit_broadway_drag_surface_iface_init (SitDragSurfaceInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitBroadwayDragSurface, sit_broadway_drag_surface, SIT_TYPE_BROADWAY_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_DRAG_SURFACE,
                                                sit_broadway_drag_surface_iface_init))

static void
sit_broadway_drag_surface_init (SitBroadwayDragSurface *surface)
{
}

static void
sit_broadway_drag_surface_constructed (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitFrameClock *frame_clock;

  frame_clock = _sit_frame_clock_idle_new ();
  sit_surface_set_frame_clock (surface, frame_clock);
  g_object_unref (frame_clock);

  G_OBJECT_CLASS (sit_broadway_drag_surface_parent_class)->constructed (object);
}

static void
sit_broadway_drag_surface_class_init (SitBroadwayDragSurfaceClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->constructed = sit_broadway_drag_surface_constructed;
}

static gboolean
sit_broadway_drag_surface_present (SitDragSurface *drag_surface,
                                   int             width,
                                   int             height)
{
  SitSurface *surface = SIT_SURFACE (drag_surface);

  sit_broadway_surface_toplevel_resize (surface, width, height);
  show_surface (surface);

  return TRUE;
}

static void
sit_broadway_drag_surface_iface_init (SitDragSurfaceInterface *iface)
{
  iface->present = sit_broadway_drag_surface_present;
}
