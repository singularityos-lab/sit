/*
 * Copyright © 2022 Red Hat, Inc.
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

#pragma once

#include "sitdisplaywaylandsurface.h"
#include "sitfractionalscale-private.h"
#include "sitwaylandcolor-private.h"
#include "sitwaylandpresentationtime-private.h"
#include "sitseat-wayland.h"


typedef struct _SitWaylandSurfaceEffect SitWaylandSurfaceEffect;

typedef enum _PopupState
{
  POPUP_STATE_IDLE,
  POPUP_STATE_WAITING_FOR_REPOSITIONED,
  POPUP_STATE_WAITING_FOR_CONFIGURE,
  POPUP_STATE_WAITING_FOR_FRAME,
} PopupState;

struct _SitWaylandSurface
{
  SitSurface parent_instance;

  struct {
    GSList *outputs;
    struct wl_surface *wl_surface;
    struct xdg_surface *xdg_surface;
    struct zxdg_surface_v6 *zxdg_surface_v6;
    struct wp_fractional_scale_v1 *fractional_scale;
    struct wp_viewport *viewport;
    SitWaylandColorSurface *color;
  } display_server;

  struct wl_event_queue *event_queue;
  struct wl_callback *frame_callback;

  SitWaylandPresentationTime *presentation_time;

  unsigned int color_state_changed : 1;
  unsigned int initial_configure_received : 1;
  unsigned int has_uncommitted_ack_configure : 1;
  unsigned int has_pending_subsurface_commits : 1;
  unsigned int mapped : 1;
  unsigned int awaiting_frame_frozen : 1;

  int pending_buffer_offset_x;
  int pending_buffer_offset_y;

  gint64 pending_frame_counter;
  SitFractionalScale scale;
  gboolean buffer_is_fractional;
  gboolean buffer_scale_dirty;
  gboolean viewport_dirty;

  int shadow_left;
  int shadow_right;
  int shadow_top;
  int shadow_bottom;

  cairo_region_t *opaque_region;
  gboolean opaque_region_dirty;

  cairo_region_t *input_region;
  gboolean input_region_dirty;

  SitRectangle last_sent_window_geometry;

  struct {
    gboolean is_initial_configure;
    uint32_t serial;
    gboolean is_dirty;
  } pending;

  struct {
    int configured_width;
    int configured_height;
    gboolean surface_geometry_dirty;
  } next_layout;

  uint32_t last_configure_serial;

  int state_freeze_count;

  SitWaylandSurfaceEffect *background_effect;
};

typedef struct _SitWaylandSurfaceClass SitWaylandSurfaceClass;
struct _SitWaylandSurfaceClass
{
  SitSurfaceClass parent_class;

  void (* handle_configure) (SitWaylandSurface *surface);

  void (* handle_frame) (SitWaylandSurface *surface);

  void (* hide_surface) (SitWaylandSurface *surface);
};

#define SIT_WAYLAND_SURFACE_CLASS(klass)   (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WAYLAND_SURFACE, SitWaylandSurfaceClass))

#define SIT_WAYLAND_SURFACE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WAYLAND_SURFACE, SitWaylandSurfaceClass))

void sit_wayland_surface_update_size       (SitSurface               *surface,
                                            int32_t                   width,
                                            int32_t                   height,
                                            const SitFractionalScale *scale);
void sit_wayland_surface_create_xdg_surface_resources (SitSurface *surface);
void _sit_wayland_surface_save_size (SitSurface *surface);

void sit_wayland_surface_hide_surface (SitSurface *surface);
void sit_wayland_surface_handle_configure (SitWaylandSurface *impl,
                                           uint32_t           serial);
void sit_wayland_surface_move_resize (SitSurface *surface,
                                      int         x,
                                      int         y,
                                      int         width,
                                      int         height);
void sit_wayland_surface_get_window_geometry (SitSurface   *surface,
                                              SitRectangle *geometry);
void sit_wayland_surface_freeze_state (SitSurface *surface);
void sit_wayland_surface_thaw_state   (SitSurface *surface);

void sit_wayland_surface_frame_callback (SitSurface *surface,
                                         uint32_t    time);

void            sit_wayland_surface_sync                   (SitSurface           *surface);
void            sit_wayland_surface_handle_empty_frame     (SitSurface           *surface);
void            sit_wayland_surface_commit                 (SitSurface           *surface);
void            sit_wayland_surface_notify_committed       (SitSurface           *surface);
void            sit_wayland_surface_request_frame          (SitSurface           *surface);
gboolean        sit_wayland_surface_has_surface            (SitSurface           *surface);
void            sit_wayland_surface_attach_image           (SitSurface           *surface,
                                                            cairo_surface_t      *cairo_surface,
                                                            const cairo_region_t *damage);

SitDragOperation        *_sit_wayland_surface_drag_begin            (SitSurface *surface,
                                                            SitDevice *device,
                                                            SitContentProvider *content,
                                                            SitDragAction actions,
                                                            double     dx,
                                                            double     dy);
void            _sit_wayland_surface_offset_next_wl_buffer (SitSurface *surface,
                                                            int        x,
                                                            int        y);
void _sit_wayland_surface_set_grab_seat (SitSurface      *surface,
                                         SitSeat         *seat);

struct wl_output *sit_wayland_surface_get_wl_output (SitSurface *surface);

void sit_wayland_surface_inhibit_shortcuts (SitSurface *surface,
                                           SitSeat   *sit_seat);
void sit_wayland_surface_restore_shortcuts (SitSurface *surface,
                                           SitSeat   *sit_seat);

void sit_wayland_surface_sync_background_effect (SitWaylandSurface *surface);
void sit_wayland_surface_clear_background_effect (SitWaylandSurface *surface);
void sit_wayland_surface_destroy_background_effect (SitWaylandSurface *surface);
gboolean sit_wayland_surface_background_effect_needs_commit (SitWaylandSurface *surface);

#define XDG_SHELL_CALL(obj,func,surface,...) \
  switch (SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (surface)))->shell_variant) \
    { \
    case SIT_WAYLAND_SHELL_VARIANT_XDG_SHELL: \
      obj ## _ ## func (surface->display_server.obj __VA_OPT__(,) __VA_ARGS__ ); \
      break; \
    case SIT_WAYLAND_SHELL_VARIANT_ZXDG_SHELL_V6: \
      z ## obj ## _v6_ ## func (surface->display_server.z ## obj ## _v6 __VA_OPT__(,) __VA_ARGS__ ); \
      break; \
    default: \
      g_assert_not_reached (); \
    }
