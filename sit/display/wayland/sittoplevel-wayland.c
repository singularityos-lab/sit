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

#include "sitwaylandtoplevel.h"

#include "sitdeviceprivate.h"
#include "sitdisplay-wayland.h"
#include "sitdragsurfaceprivate.h"
#include "siteventsprivate.h"
#include "sitframeclockidleprivate.h"
#include "sitglcontext-wayland.h"
#include "sitmonitor-wayland.h"
#include "sitpopupprivate.h"
#include "sitseat-wayland.h"
#include "sitsurfaceprivate.h"
#include "sittoplevelprivate.h"
#include "sitdevice-wayland-private.h"
#include "sitwaylandeventsource.h"

#include <wayland/presentation-time-client-protocol.h>
#include <wayland/xdg-shell-unstable-v6-client-protocol.h>
#include <wayland/xdg-foreign-unstable-v2-client-protocol.h>
#include <wayland/xdg-dialog-v1-client-protocol.h>
#include <wayland/xx-session-management-v1-client-protocol.h>
#include <wayland/wlr-layer-shell-unstable-v1-client-protocol.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <netinet/in.h>
#include <unistd.h>

#include "sitsurface-wayland-private.h"
#include "sittoplevel-wayland-private.h"
#include "sitsubsurface-wayland-private.h"
#include "sitshm-private.h"

#define MAX_WL_BUFFER_SIZE (4083) /* 4096 minus header, string argument length and NUL byte */

static void sit_wayland_toplevel_sync_parent             (SitWaylandToplevel *toplevel);
static void sit_wayland_toplevel_sync_parent_of_imported (SitWaylandToplevel *toplevel);
static void sit_wayland_surface_create_xdg_toplevel      (SitWaylandToplevel *toplevel);
static void sit_wayland_toplevel_sync_title              (SitWaylandToplevel *toplevel);
static void unset_transient_for_exported                 (SitWaylandToplevel *toplevel);
static gboolean sit_wayland_toplevel_compute_layer_size  (SitWaylandToplevel *toplevel);
static void sit_wayland_toplevel_handle_layer_configure  (SitWaylandToplevel *toplevel);
static void sit_wayland_toplevel_destroy_layer_surface   (SitWaylandToplevel *toplevel);

/* {{{ SitWaylandToplevel definition */

typedef struct {
  struct zxdg_exported_v1 *xdg_exported;
  struct zxdg_exported_v2 *xdg_exported_v2;
  char *handle;
} SitWaylandExported;

/**
 * SitWaylandToplevel:
 *
 * The Wayland implementation of `SitToplevel`.
 *
 * Beyond the [iface@Sit.Toplevel] API, the Wayland implementation
 * has API to set up cross-process parent-child relationships between
 * surfaces with [method@SitWayland.WaylandToplevel.export_handle] and
 * [method@SitWayland.WaylandToplevel.set_transient_for_exported].
 */

struct _SitWaylandToplevel
{
  SitWaylandSurface parent_instance;

  struct {
    struct xdg_toplevel *xdg_toplevel;
    struct zxdg_toplevel_v6 *zxdg_toplevel_v6;
    struct xdg_dialog_v1 *xdg_dialog;
    struct xdg_toplevel_icon_v1 *toplevel_icon;
  } display_server;

  SitWaylandToplevel *transient_for;

  struct org_kde_kwin_server_decoration *server_decoration;
  GList *exported;

  struct {
    int width;
    int height;
    SitToplevelState state;
    gboolean is_resizing;

    int bounds_width;
    int bounds_height;
    gboolean has_bounds;
  } pending;

  struct {
      gboolean should_constrain;
      gboolean size_is_fixed;
  } next_layout;

  struct {
    char *application_id;
  } application;

  struct zwp_idle_inhibitor_v1 *idle_inhibitor;
  size_t idle_inhibitor_refcount;

  struct wl_output *initial_fullscreen_output;

  struct wp_presentation_feedback *feedback;
  struct xx_toplevel_session_v1 *toplevel_session;

  struct {
    SitToplevelState unset_flags;
    SitToplevelState set_flags;
  } initial_state;

  int saved_width;
  int saved_height;

  SitToplevelLayout *layout;
  int bounds_width;
  int bounds_height;
  gboolean has_bounds;

  SitToplevelCapabilities capabilities;

  SitGravity gravity;

  char *title;
  gboolean decorated;
  char *session_id;

  SitGeometry geometry_hints;
  SitSurfaceHints geometry_mask;
  SitGeometry last_sent_geometry_hints;

  struct zxdg_imported_v1 *imported_transient_for;
  struct zxdg_imported_v2 *imported_transient_for_v2;
  GHashTable *shortcuts_inhibitors;

  GList *icons;

  struct {
    gboolean enabled;
    SitWaylandLayerConfig config;
    struct zwlr_layer_surface_v1 *surface;
    int pending_width;
    int pending_height;
    int configured_width;
    int configured_height;
    int sent_width;
    int sent_height;
    int sent_exclusive_zone;
    gboolean focused;
    GCallback closed_func;
    gpointer closed_data;
  } layer;
};

typedef struct
{
  SitWaylandSurfaceClass parent_class;
} SitWaylandToplevelClass;

static void sit_wayland_toplevel_iface_init (SitToplevelInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitWaylandToplevel, sit_wayland_toplevel, SIT_TYPE_WAYLAND_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TOPLEVEL,
                                                sit_wayland_toplevel_iface_init))

/* }}} */
/* {{{ Utilities */

static gboolean
is_realized_shell_surface (SitWaylandSurface *impl)
{
  return (impl->display_server.xdg_surface ||
          impl->display_server.zxdg_surface_v6);
}

static void
sit_wayland_toplevel_save_size (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  if (surface->state & (SIT_TOPLEVEL_STATE_FULLSCREEN |
                        SIT_TOPLEVEL_STATE_MAXIMIZED |
                        SIT_TOPLEVEL_STATE_TILED))
    return;

  if (surface->width <= 1 || surface->height <= 1)
    return;

  toplevel->saved_width = surface->width - impl->shadow_left - impl->shadow_right;
  toplevel->saved_height = surface->height - impl->shadow_top - impl->shadow_bottom;
}

static void
sit_wayland_toplevel_clear_saved_size (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);

  if (surface->state & (SIT_TOPLEVEL_STATE_FULLSCREEN | SIT_TOPLEVEL_STATE_MAXIMIZED))
    return;

  toplevel->saved_width = -1;
  toplevel->saved_height = -1;
}

static void
sit_wayland_toplevel_init_capabilities (SitWaylandToplevel *toplevel)
{
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  toplevel->capabilities = SIT_TOPLEVEL_CAPABILITIES_EDGE_CONSTRAINTS;

  if (display_wayland->keyboard_shortcuts_inhibit)
    toplevel->capabilities |= SIT_TOPLEVEL_CAPABILITIES_INHIBIT_SHORTCUTS;

  SIT_DISPLAY_NOTE_FOR (display, MISC,
                     "toplevel capabilities, surface %p%s%s", toplevel,
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_EDGE_CONSTRAINTS) ? " edge-constraints" : "",
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_INHIBIT_SHORTCUTS) ? " inhibit-shortcuts" : "");

  /* wm capabilities get set from events */
}

/* }}} */
/* {{{ Toplevel implementation */

static gboolean maybe_set_xdg_dialog_modal (SitWaylandToplevel *wayland_toplevel);
static gboolean maybe_set_xdg_toplevel_icon (SitWaylandToplevel *wayland_toplevel);

static void
sit_wayland_toplevel_hide_surface (SitWaylandSurface *wayland_surface)
{
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (wayland_surface);

  g_clear_pointer (&toplevel->display_server.xdg_toplevel, xdg_toplevel_destroy);
  g_clear_pointer (&toplevel->display_server.zxdg_toplevel_v6, zxdg_toplevel_v6_destroy);
  g_clear_pointer (&toplevel->display_server.xdg_dialog, xdg_dialog_v1_destroy);
  sit_wayland_toplevel_destroy_layer_surface (toplevel);

  g_clear_pointer (&toplevel->layout, sit_toplevel_layout_unref);

  toplevel->last_sent_geometry_hints.min_width = 0;
  toplevel->last_sent_geometry_hints.min_height = 0;
  toplevel->last_sent_geometry_hints.max_width = 0;
  toplevel->last_sent_geometry_hints.max_height = 0;

  sit_wayland_toplevel_clear_saved_size (toplevel);

  unset_transient_for_exported (toplevel);
}

static gboolean
is_realized_toplevel (SitWaylandSurface *impl)
{
  SitWaylandToplevel *toplevel;

  if (!SIT_IS_WAYLAND_TOPLEVEL (impl))
    return FALSE;

  toplevel = SIT_WAYLAND_TOPLEVEL (impl);

  return (toplevel->display_server.xdg_toplevel ||
          toplevel->display_server.zxdg_toplevel_v6);
}

static void
sit_wayland_toplevel_sync_parent (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitWaylandToplevel *parent = NULL;

  if (!is_realized_toplevel (SIT_WAYLAND_SURFACE (toplevel)))
    return;

  if (toplevel->transient_for)
    parent = toplevel->transient_for;

  /* XXX: Is this correct? */
  if (parent && !is_realized_shell_surface (SIT_WAYLAND_SURFACE (parent)))
    return;

  switch (display_wayland->shell_variant)
    {
    case SIT_WAYLAND_SHELL_VARIANT_XDG_SHELL:
      {
        struct xdg_toplevel *parent_toplevel = NULL;

        if (parent)
          parent_toplevel = parent->display_server.xdg_toplevel;

        xdg_toplevel_set_parent (toplevel->display_server.xdg_toplevel, parent_toplevel);
        break;
      }
      break;
    case SIT_WAYLAND_SHELL_VARIANT_ZXDG_SHELL_V6:
      {
        struct zxdg_toplevel_v6 *parent_toplevel = NULL;

        if (parent)
          parent_toplevel = parent->display_server.zxdg_toplevel_v6;

        zxdg_toplevel_v6_set_parent (toplevel->display_server.zxdg_toplevel_v6, parent_toplevel);
        break;
      }
    default:
      g_assert_not_reached ();
    }
}

static void
sit_wayland_toplevel_sync_parent_of_imported (SitWaylandToplevel *toplevel)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  if (!impl->display_server.wl_surface)
    return;

  if (!is_realized_toplevel (impl))
    return;

  if (toplevel->imported_transient_for)
    zxdg_imported_v1_set_parent_of (toplevel->imported_transient_for,
                                    impl->display_server.wl_surface);
  else if (toplevel->imported_transient_for_v2)
    zxdg_imported_v2_set_parent_of (toplevel->imported_transient_for_v2,
                                    impl->display_server.wl_surface);
}

static void
sit_wayland_toplevel_sync_title (SitWaylandToplevel *toplevel)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  if (!is_realized_toplevel (impl))
    return;

  if (!toplevel->title)
    return;

  XDG_SHELL_CALL (xdg_toplevel, set_title, toplevel, toplevel->title);
}

static void
sit_wayland_toplevel_update_size (SitSurface               *surface,
                                  int32_t                   width,
                                  int32_t                   height,
                                  const SitFractionalScale *scale)
{
  SitWaylandToplevel *self = SIT_WAYLAND_TOPLEVEL (surface);
  int x, y;

  switch (self->gravity)
    {
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_SOUTH_WEST:
      x = 0;
      break;

    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_SOUTH:
      x = surface->width / 2 - width / 2;
      break;

    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_EAST:
    case SIT_GRAVITY_SOUTH_EAST:
      x = surface->width - width;
      break;

    default:
      g_assert_not_reached ();
    }

  switch (self->gravity)
    {
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_NORTH_EAST:
      y = 0;
      break;

    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_EAST:
      y = surface->height / 2 - height / 2;
      break;

    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_SOUTH:
    case SIT_GRAVITY_SOUTH_EAST:
      y = surface->height - height;
      break;

    default:
      g_assert_not_reached ();
    }

  _sit_wayland_surface_offset_next_wl_buffer (surface, x, y);
  sit_wayland_surface_update_size (surface, width, height, scale);
}

static gboolean
sit_wayland_toplevel_compute_size (SitSurface *surface)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_toplevel);
  SitDisplay *display = sit_surface_get_display (surface);
  int bounds_width, bounds_height;
  SitToplevelSize size;
  SitToplevelLayout *layout;
  SitGeometry geometry;
  SitSurfaceHints mask;

  if (!wayland_surface->next_layout.surface_geometry_dirty)
    return FALSE;

  if (wayland_toplevel->layer.surface)
    return sit_wayland_toplevel_compute_layer_size (wayland_toplevel);

  if (wayland_toplevel->has_bounds)
    {
      bounds_width = wayland_toplevel->bounds_width;
      bounds_height = wayland_toplevel->bounds_height;
    }
  else
    {
      SitMonitor *monitor;
      GListModel *monitors;
      SitRectangle monitor_geometry, display_geometry = { 0 };

      monitors = sit_display_get_monitors (display);

      for (uint32_t i = 0; i < g_list_model_get_n_items (monitors); i++)
        {
          monitor = g_list_model_get_item (monitors, i);
          sit_monitor_get_geometry (monitor, &monitor_geometry);
          sit_rectangle_union (&display_geometry, &monitor_geometry, &display_geometry);
          g_object_unref (monitor);
        }

      bounds_width = display_geometry.width;
      bounds_height = display_geometry.height;
    }

  sit_toplevel_size_init (&size, bounds_width, bounds_height);
  sit_toplevel_notify_compute_size (SIT_TOPLEVEL (surface), &size);
  g_warn_if_fail (size.width > 0);
  g_warn_if_fail (size.height > 0);

  layout = wayland_toplevel->layout;
  if (sit_toplevel_layout_get_resizable (layout))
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

  sit_wayland_toplevel_set_geometry_hints (wayland_toplevel, &geometry, mask);

  if (size.shadow.is_valid)
    {
      wayland_surface->shadow_left = size.shadow.left;
      wayland_surface->shadow_right = size.shadow.right;
      wayland_surface->shadow_top = size.shadow.top;
      wayland_surface->shadow_bottom = size.shadow.bottom;
    }

  if (wayland_surface->next_layout.configured_width > 0 &&
      wayland_surface->next_layout.configured_height > 0)
    {
      int width, height;

      width = wayland_surface->next_layout.configured_width +
        wayland_surface->shadow_left + wayland_surface->shadow_right;
      height = wayland_surface->next_layout.configured_height +
        wayland_surface->shadow_top + wayland_surface->shadow_bottom;

      if (wayland_toplevel->next_layout.should_constrain)
        {
          sit_surface_constrain_size (&wayland_toplevel->geometry_hints,
                                      wayland_toplevel->geometry_mask,
                                      width, height,
                                      &width, &height);
        }
      sit_wayland_toplevel_update_size (surface, width, height, &wayland_surface->scale);

      if (!wayland_toplevel->next_layout.size_is_fixed)
        {
          wayland_toplevel->next_layout.should_constrain = FALSE;
          wayland_surface->next_layout.configured_width = 0;
          wayland_surface->next_layout.configured_height = 0;
        }
    }
  else
    {
      int width, height;

      width = size.width;
      height = size.height;
      sit_surface_constrain_size (&geometry, mask,
                                  width, height,
                                  &width, &height);
      sit_wayland_toplevel_update_size (surface, width, height, &wayland_surface->scale);
    }

  wayland_surface->next_layout.surface_geometry_dirty = FALSE;

  return FALSE;
}

static gboolean
has_per_edge_tiling_info (SitToplevelState state)
{
  return state & (SIT_TOPLEVEL_STATE_TOP_TILED |
                  SIT_TOPLEVEL_STATE_RIGHT_TILED |
                  SIT_TOPLEVEL_STATE_BOTTOM_TILED |
                  SIT_TOPLEVEL_STATE_LEFT_TILED);
}

static SitToplevelState
infer_edge_constraints (SitToplevelState state)
{
  if (state & (SIT_TOPLEVEL_STATE_MAXIMIZED | SIT_TOPLEVEL_STATE_FULLSCREEN))
    return state;

  if (!(state & SIT_TOPLEVEL_STATE_TILED) || !has_per_edge_tiling_info (state))
    return state |
           SIT_TOPLEVEL_STATE_TOP_RESIZABLE |
           SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE |
           SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE |
           SIT_TOPLEVEL_STATE_LEFT_RESIZABLE;

  if (!(state & SIT_TOPLEVEL_STATE_TOP_TILED))
    state |= SIT_TOPLEVEL_STATE_TOP_RESIZABLE;
  if (!(state & SIT_TOPLEVEL_STATE_RIGHT_TILED))
    state |= SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE;
  if (!(state & SIT_TOPLEVEL_STATE_BOTTOM_TILED))
    state |= SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE;
  if (!(state & SIT_TOPLEVEL_STATE_LEFT_TILED))
    state |= SIT_TOPLEVEL_STATE_LEFT_RESIZABLE;

  return state;
}

static gboolean
supports_native_edge_constraints (SitWaylandToplevel *toplevel)
{
  if (xdg_toplevel_get_version (toplevel->display_server.xdg_toplevel) >=
      XDG_TOPLEVEL_STATE_CONSTRAINED_LEFT_SINCE_VERSION)
    return TRUE;

  return FALSE;
}

static void
sit_wayland_toplevel_handle_configure (SitWaylandSurface *wayland_surface)
{
  SitSurface *surface = SIT_SURFACE (wayland_surface);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (wayland_surface);
  SitToplevelState new_state;
  int width, height;
  gboolean is_resizing;
  gboolean fixed_size;
  gboolean was_fixed_size;
  gboolean saved_size;

  if (wayland_toplevel->layer.surface)
    {
      sit_wayland_toplevel_handle_layer_configure (wayland_toplevel);
      return;
    }

  new_state = wayland_toplevel->pending.state;
  wayland_toplevel->pending.state = 0;

  if (!supports_native_edge_constraints (wayland_toplevel))
    new_state = infer_edge_constraints (new_state);

  is_resizing = wayland_toplevel->pending.is_resizing;
  wayland_toplevel->pending.is_resizing = FALSE;

  if (wayland_toplevel->pending.has_bounds)
    {
      wayland_toplevel->bounds_width = wayland_toplevel->pending.bounds_width;
      wayland_toplevel->bounds_height = wayland_toplevel->pending.bounds_height;
      wayland_toplevel->has_bounds = TRUE;
    }

  fixed_size =
    new_state & (SIT_TOPLEVEL_STATE_MAXIMIZED |
                 SIT_TOPLEVEL_STATE_FULLSCREEN |
                 SIT_TOPLEVEL_STATE_TILED) ||
    is_resizing;

  was_fixed_size =
    surface->state & (SIT_TOPLEVEL_STATE_MAXIMIZED |
                      SIT_TOPLEVEL_STATE_FULLSCREEN |
                      SIT_TOPLEVEL_STATE_TILED);

  width = wayland_toplevel->pending.width;
  height = wayland_toplevel->pending.height;

  saved_size = (width == 0 && height == 0);
  /* According to xdg_shell, an xdg_surface.configure with size 0x0
   * should be interpreted as that it is up to the client to set a
   * size.
   *
   * When transitioning from maximize or fullscreen state, this means
   * the client should configure its size back to what it was before
   * being maximize or fullscreen.
   */
  if (saved_size && !fixed_size && was_fixed_size)
    {
      width = wayland_toplevel->saved_width;
      height = wayland_toplevel->saved_height;
    }

  if (width > 0 && height > 0)
    {
      if (!saved_size)
        {
          wayland_toplevel->next_layout.should_constrain = TRUE;

          /* Save size for next time we get 0x0 */
          sit_wayland_toplevel_save_size (wayland_toplevel);
        }
      else if (is_resizing)
        {
          wayland_toplevel->next_layout.should_constrain = TRUE;
        }
      else
        {
          wayland_toplevel->next_layout.should_constrain = FALSE;
        }

      wayland_toplevel->next_layout.size_is_fixed = fixed_size;
      wayland_surface->next_layout.configured_width = width;
      wayland_surface->next_layout.configured_height = height;
    }
  else
    {
      wayland_toplevel->next_layout.should_constrain = FALSE;
      wayland_toplevel->next_layout.size_is_fixed = FALSE;
      wayland_surface->next_layout.configured_width = 0;
      wayland_surface->next_layout.configured_height = 0;
    }

  wayland_surface->next_layout.surface_geometry_dirty = TRUE;
  sit_surface_request_layout (surface);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "configure, surface %p %dx%d,%s%s%s%s%s",
                     surface, width, height,
                     (new_state & SIT_TOPLEVEL_STATE_FULLSCREEN) ? " fullscreen" : "",
                     (new_state & SIT_TOPLEVEL_STATE_MAXIMIZED) ? " maximized" : "",
                     (new_state & SIT_TOPLEVEL_STATE_FOCUSED) ? " focused" : "",
                     (new_state & SIT_TOPLEVEL_STATE_TILED) ? " tiled" : "",
                     (new_state & SIT_TOPLEVEL_STATE_SUSPENDED) ? " suspended" : "");

  sit_surface_queue_state_change (surface, ~0 & ~new_state, new_state);

  XDG_SHELL_CALL (xdg_surface, ack_configure, wayland_surface, wayland_surface->pending.serial);
}

static void
xdg_toplevel_configure (void                *data,
                        struct xdg_toplevel *xdg_toplevel,
                        int32_t              width,
                        int32_t              height,
                        struct wl_array     *states)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  uint32_t *p;
  SitToplevelState pending_state = 0;
  SitToplevelState resize_constraint_state =
    (SIT_TOPLEVEL_STATE_TOP_RESIZABLE |
     SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE |
     SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE |
     SIT_TOPLEVEL_STATE_LEFT_RESIZABLE);

  toplevel->pending.is_resizing = FALSE;

  wl_array_for_each (p, states)
    {
      uint32_t state = *p;

      switch (state)
        {
        case XDG_TOPLEVEL_STATE_FULLSCREEN:
          pending_state |= SIT_TOPLEVEL_STATE_FULLSCREEN;
          break;
        case XDG_TOPLEVEL_STATE_MAXIMIZED:
          pending_state |= SIT_TOPLEVEL_STATE_MAXIMIZED;
          break;
        case XDG_TOPLEVEL_STATE_ACTIVATED:
          pending_state |= SIT_TOPLEVEL_STATE_FOCUSED;
          break;
        case XDG_TOPLEVEL_STATE_RESIZING:
          toplevel->pending.is_resizing = TRUE;
          break;
        case XDG_TOPLEVEL_STATE_TILED_TOP:
          pending_state |= (SIT_TOPLEVEL_STATE_TILED |
                            SIT_TOPLEVEL_STATE_TOP_TILED);
          break;
        case XDG_TOPLEVEL_STATE_TILED_RIGHT:
          pending_state |= (SIT_TOPLEVEL_STATE_TILED |
                            SIT_TOPLEVEL_STATE_RIGHT_TILED);
          break;
        case XDG_TOPLEVEL_STATE_TILED_BOTTOM:
          pending_state |= (SIT_TOPLEVEL_STATE_TILED |
                            SIT_TOPLEVEL_STATE_BOTTOM_TILED);
          break;
        case XDG_TOPLEVEL_STATE_TILED_LEFT:
          pending_state |= (SIT_TOPLEVEL_STATE_TILED |
                            SIT_TOPLEVEL_STATE_LEFT_TILED);
          break;
        case XDG_TOPLEVEL_STATE_CONSTRAINED_TOP:
          resize_constraint_state ^= SIT_TOPLEVEL_STATE_TOP_RESIZABLE;
          break;
        case XDG_TOPLEVEL_STATE_CONSTRAINED_RIGHT:
          resize_constraint_state ^= SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE;
          break;
        case XDG_TOPLEVEL_STATE_CONSTRAINED_BOTTOM:
          resize_constraint_state ^= SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE;
          break;
        case XDG_TOPLEVEL_STATE_CONSTRAINED_LEFT:
          resize_constraint_state ^= SIT_TOPLEVEL_STATE_LEFT_RESIZABLE;
          break;
        case XDG_TOPLEVEL_STATE_SUSPENDED:
          pending_state |= SIT_TOPLEVEL_STATE_SUSPENDED;
          break;
        default:
          /* Unknown state */
          break;
        }
    }

  if (xdg_toplevel_get_version (toplevel->display_server.xdg_toplevel) >=
      XDG_TOPLEVEL_STATE_CONSTRAINED_LEFT_SINCE_VERSION)
    pending_state |= resize_constraint_state;

  toplevel->pending.state |= pending_state;
  toplevel->pending.width = width;
  toplevel->pending.height = height;
}

static void
sit_wayland_surface_handle_close (SitSurface *surface)
{
  SitDisplay *display;
  SitEvent *event;

  display = sit_surface_get_display (surface);

  SIT_DISPLAY_NOTE_FOR (display, EVENTS, "close %p", surface);

  event = sit_delete_event_new (surface);

  _sit_wayland_display_deliver_event (display, event);
}

static void
xdg_toplevel_close (void                *data,
                    struct xdg_toplevel *xdg_toplevel)
{
  sit_wayland_surface_handle_close (SIT_SURFACE (data));
}

static void
xdg_toplevel_configure_bounds (void                *data,
                               struct xdg_toplevel *xdg_toplevel,
                               int32_t              width,
                               int32_t              height)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  toplevel->pending.bounds_width = width;
  toplevel->pending.bounds_height = height;
  toplevel->pending.has_bounds = TRUE;
}

static void
xdg_toplevel_wm_capabilities (void                *data,
                              struct xdg_toplevel *xdg_toplevel,
                              struct wl_array     *capabilities)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  uint32_t *c;

  toplevel->capabilities &= ~(SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU |
                              SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE |
                              SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN |
                              SIT_TOPLEVEL_CAPABILITIES_MINIMIZE);

  wl_array_for_each (c, capabilities)
    switch (*c)
      {
      case XDG_TOPLEVEL_WM_CAPABILITIES_WINDOW_MENU:
        toplevel->capabilities |= SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU;
        break;
      case XDG_TOPLEVEL_WM_CAPABILITIES_MAXIMIZE:
        toplevel->capabilities |= SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE;
        break;
      case XDG_TOPLEVEL_WM_CAPABILITIES_FULLSCREEN:
        toplevel->capabilities |= SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN;
        break;
      case XDG_TOPLEVEL_WM_CAPABILITIES_MINIMIZE:
        toplevel->capabilities |= SIT_TOPLEVEL_CAPABILITIES_MINIMIZE;
        break;
      default:
        g_assert_not_reached ();
      }

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS,
                     "wm capabilities, surface %p%s%s%s%s", surface,
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU) ? "window-menu" : "",
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE) ? " maximize" : "",
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN) ? " fullscreen" : "",
                     (toplevel->capabilities & SIT_TOPLEVEL_CAPABILITIES_MINIMIZE) ? " minimize" : "");

  g_object_notify (G_OBJECT (toplevel), "capabilities");
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
  xdg_toplevel_configure,
  xdg_toplevel_close,
  xdg_toplevel_configure_bounds,
  xdg_toplevel_wm_capabilities,
};

static void
xdg_toplevel_create_resources (gpointer unused, SitWaylandToplevel *toplevel)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  toplevel->display_server.xdg_toplevel =
    xdg_surface_get_toplevel (impl->display_server.xdg_surface);
  xdg_toplevel_add_listener (toplevel->display_server.xdg_toplevel,
                             &xdg_toplevel_listener,
                             toplevel);
}

static void
zxdg_toplevel_v6_configure (void                    *data,
                            struct zxdg_toplevel_v6 *xdg_toplevel,
                            int32_t                  width,
                            int32_t                  height,
                            struct wl_array         *states)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  uint32_t *p;
  SitToplevelState pending_state = 0;

  toplevel->pending.is_resizing = FALSE;

  wl_array_for_each (p, states)
    {
      uint32_t state = *p;

      switch (state)
        {
        case ZXDG_TOPLEVEL_V6_STATE_FULLSCREEN:
          pending_state |= SIT_TOPLEVEL_STATE_FULLSCREEN;
          break;
        case ZXDG_TOPLEVEL_V6_STATE_MAXIMIZED:
          pending_state |= SIT_TOPLEVEL_STATE_MAXIMIZED;
          break;
        case ZXDG_TOPLEVEL_V6_STATE_ACTIVATED:
          pending_state |= SIT_TOPLEVEL_STATE_FOCUSED;
          break;
        case ZXDG_TOPLEVEL_V6_STATE_RESIZING:
          toplevel->pending.is_resizing = TRUE;
          break;
        default:
          /* Unknown state */
          break;
        }
    }

  toplevel->pending.state |= pending_state;
  toplevel->pending.width = width;
  toplevel->pending.height = height;
}

static void
zxdg_toplevel_v6_close (void                    *data,
                        struct zxdg_toplevel_v6 *xdg_toplevel)
{
  sit_wayland_surface_handle_close (SIT_SURFACE (data));
}

static const struct zxdg_toplevel_v6_listener zxdg_toplevel_v6_listener = {
  zxdg_toplevel_v6_configure,
  zxdg_toplevel_v6_close,
};

static void
zxdg_toplevel_v6_create_resources (gpointer unused, SitWaylandToplevel *toplevel)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  toplevel->display_server.zxdg_toplevel_v6 =
    zxdg_surface_v6_get_toplevel (impl->display_server.zxdg_surface_v6);
  zxdg_toplevel_v6_add_listener (toplevel->display_server.zxdg_toplevel_v6,
                                 &zxdg_toplevel_v6_listener,
                                 toplevel);
}

static void
attempt_restore_toplevel (SitWaylandToplevel *wayland_toplevel)
{
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (wayland_toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  if (display_wayland->xx_session &&
      wayland_toplevel->session_id &&
      wayland_toplevel->display_server.xdg_toplevel)
    {
      wayland_toplevel->toplevel_session =
        xx_session_v1_restore_toplevel (display_wayland->xx_session,
                                        wayland_toplevel->display_server.xdg_toplevel,
                                        wayland_toplevel->session_id);
    }
}

static guint
layer_anchor_bits (const SitWaylandLayerConfig *config)
{
  guint bits = 0;

  if (config->anchor[SIT_WAYLAND_LAYER_EDGE_TOP])
    bits |= ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP;
  if (config->anchor[SIT_WAYLAND_LAYER_EDGE_BOTTOM])
    bits |= ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM;
  if (config->anchor[SIT_WAYLAND_LAYER_EDGE_LEFT])
    bits |= ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT;
  if (config->anchor[SIT_WAYLAND_LAYER_EDGE_RIGHT])
    bits |= ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT;

  return bits;
}

static guint
layer_keyboard_interactivity (SitWaylandToplevel *toplevel)
{
  guint mode = toplevel->layer.config.keyboard_mode;

  if (mode == ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND &&
      zwlr_layer_surface_v1_get_version (toplevel->layer.surface) <
      ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND_SINCE_VERSION)
    return ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE;

  return mode;
}

static void
layer_bounds (SitWaylandToplevel *toplevel,
              int                *width,
              int                *height)
{
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  GListModel *monitors;
  SitRectangle geometry, bounds = { 0 };

  if (toplevel->layer.config.monitor)
    {
      sit_monitor_get_geometry (toplevel->layer.config.monitor, &bounds);
      *width = bounds.width;
      *height = bounds.height;
      return;
    }

  monitors = sit_display_get_monitors (display);
  for (guint i = 0; i < g_list_model_get_n_items (monitors); i++)
    {
      SitMonitor *monitor = g_list_model_get_item (monitors, i);

      sit_monitor_get_geometry (monitor, &geometry);
      sit_rectangle_union (&bounds, &geometry, &bounds);
      g_object_unref (monitor);
    }

  *width = bounds.width;
  *height = bounds.height;
}

static int
layer_auto_exclusive_zone (SitWaylandToplevel *toplevel,
                           int                 width,
                           int                 height)
{
  const gboolean *anchor = toplevel->layer.config.anchor;
  gboolean horizontal = anchor[SIT_WAYLAND_LAYER_EDGE_LEFT] == anchor[SIT_WAYLAND_LAYER_EDGE_RIGHT];
  gboolean vertical = anchor[SIT_WAYLAND_LAYER_EDGE_TOP] == anchor[SIT_WAYLAND_LAYER_EDGE_BOTTOM];

  if (anchor[SIT_WAYLAND_LAYER_EDGE_TOP] != anchor[SIT_WAYLAND_LAYER_EDGE_BOTTOM] && horizontal)
    return height;

  if (anchor[SIT_WAYLAND_LAYER_EDGE_LEFT] != anchor[SIT_WAYLAND_LAYER_EDGE_RIGHT] && vertical)
    return width;

  return 0;
}

static void
layer_sync_size (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  const gboolean *anchor = toplevel->layer.config.anchor;
  int width, height, request_width, request_height, zone;

  width = surface->width - wayland_surface->shadow_left - wayland_surface->shadow_right;
  height = surface->height - wayland_surface->shadow_top - wayland_surface->shadow_bottom;

  request_width = (anchor[SIT_WAYLAND_LAYER_EDGE_LEFT] && anchor[SIT_WAYLAND_LAYER_EDGE_RIGHT]) ? 0 : width;
  request_height = (anchor[SIT_WAYLAND_LAYER_EDGE_TOP] && anchor[SIT_WAYLAND_LAYER_EDGE_BOTTOM]) ? 0 : height;

  if (request_width != toplevel->layer.sent_width ||
      request_height != toplevel->layer.sent_height)
    {
      zwlr_layer_surface_v1_set_size (toplevel->layer.surface, request_width, request_height);
      toplevel->layer.sent_width = request_width;
      toplevel->layer.sent_height = request_height;
    }

  if (!toplevel->layer.config.auto_exclusive_zone)
    return;

  zone = layer_auto_exclusive_zone (toplevel, width, height);
  if (zone == toplevel->layer.sent_exclusive_zone)
    return;

  zwlr_layer_surface_v1_set_exclusive_zone (toplevel->layer.surface, zone);
  toplevel->layer.sent_exclusive_zone = zone;
}

static void
layer_apply_state (SitWaylandToplevel *toplevel)
{
  const SitWaylandLayerConfig *config = &toplevel->layer.config;

  zwlr_layer_surface_v1_set_anchor (toplevel->layer.surface, layer_anchor_bits (config));
  zwlr_layer_surface_v1_set_margin (toplevel->layer.surface,
                                    config->margin[SIT_WAYLAND_LAYER_EDGE_TOP],
                                    config->margin[SIT_WAYLAND_LAYER_EDGE_RIGHT],
                                    config->margin[SIT_WAYLAND_LAYER_EDGE_BOTTOM],
                                    config->margin[SIT_WAYLAND_LAYER_EDGE_LEFT]);
  zwlr_layer_surface_v1_set_keyboard_interactivity (toplevel->layer.surface,
                                                    layer_keyboard_interactivity (toplevel));

  if (config->auto_exclusive_zone)
    return;

  zwlr_layer_surface_v1_set_exclusive_zone (toplevel->layer.surface, config->exclusive_zone);
  toplevel->layer.sent_exclusive_zone = config->exclusive_zone;
}

static void
layer_surface_configure (void                         *data,
                         struct zwlr_layer_surface_v1 *layer_surface,
                         uint32_t                      serial,
                         uint32_t                      width,
                         uint32_t                      height)
{
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (data);

  toplevel->layer.pending_width = width;
  toplevel->layer.pending_height = height;

  sit_wayland_surface_handle_configure (SIT_WAYLAND_SURFACE (toplevel), serial);
}

static void
layer_surface_closed (void                         *data,
                      struct zwlr_layer_surface_v1 *layer_surface)
{
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (data);

  if (toplevel->layer.closed_func)
    {
      ((void (*) (SitToplevel *, gpointer)) toplevel->layer.closed_func) (SIT_TOPLEVEL (toplevel),
                                                                          toplevel->layer.closed_data);
      return;
    }

  sit_wayland_surface_handle_close (SIT_SURFACE (data));
}

static const struct zwlr_layer_surface_v1_listener layer_surface_listener = {
  layer_surface_configure,
  layer_surface_closed,
};

static void
sit_wayland_toplevel_handle_layer_configure (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  SitToplevelState state;

  toplevel->layer.configured_width = toplevel->layer.pending_width;
  toplevel->layer.configured_height = toplevel->layer.pending_height;

  wayland_surface->next_layout.surface_geometry_dirty = TRUE;
  sit_surface_request_layout (surface);

  state = toplevel->layer.focused ? SIT_TOPLEVEL_STATE_FOCUSED : 0;
  sit_surface_queue_state_change (surface, ~0 & ~state, state);

  zwlr_layer_surface_v1_ack_configure (toplevel->layer.surface, wayland_surface->pending.serial);
}

static gboolean
sit_wayland_toplevel_compute_layer_size (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  SitToplevelSize size;
  int bounds_width, bounds_height;
  int width, height;

  layer_bounds (toplevel, &bounds_width, &bounds_height);

  if (toplevel->layer.configured_width > 0)
    bounds_width = toplevel->layer.configured_width;
  if (toplevel->layer.configured_height > 0)
    bounds_height = toplevel->layer.configured_height;

  sit_toplevel_size_init (&size, bounds_width, bounds_height);
  sit_toplevel_notify_compute_size (SIT_TOPLEVEL (surface), &size);

  if (size.shadow.is_valid)
    {
      wayland_surface->shadow_left = size.shadow.left;
      wayland_surface->shadow_right = size.shadow.right;
      wayland_surface->shadow_top = size.shadow.top;
      wayland_surface->shadow_bottom = size.shadow.bottom;
    }

  width = size.width;
  height = size.height;

  if (toplevel->layer.configured_width > 0)
    width = toplevel->layer.configured_width +
      wayland_surface->shadow_left + wayland_surface->shadow_right;
  if (toplevel->layer.configured_height > 0)
    height = toplevel->layer.configured_height +
      wayland_surface->shadow_top + wayland_surface->shadow_bottom;

  width = MAX (width, size.min_width);
  height = MAX (height, size.min_height);

  sit_wayland_toplevel_update_size (surface, width, height, &wayland_surface->scale);
  layer_sync_size (toplevel);

  wayland_surface->next_layout.surface_geometry_dirty = FALSE;

  return FALSE;
}

static void
sit_wayland_toplevel_destroy_layer_surface (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);

  if (!toplevel->layer.surface)
    return;

  if (zwlr_layer_surface_v1_get_version (toplevel->layer.surface) >=
      ZWLR_LAYER_SURFACE_V1_DESTROY_SINCE_VERSION)
    zwlr_layer_surface_v1_destroy (toplevel->layer.surface);
  else
    wl_proxy_destroy ((struct wl_proxy *) toplevel->layer.surface);
  toplevel->layer.surface = NULL;

  if (!wayland_surface->initial_configure_received)
    sit_surface_thaw_updates (surface);
  else
    wayland_surface->initial_configure_received = FALSE;

  toplevel->layer.configured_width = 0;
  toplevel->layer.configured_height = 0;
  toplevel->layer.sent_width = -1;
  toplevel->layer.sent_height = -1;
  toplevel->layer.sent_exclusive_zone = 0;
  toplevel->layer.focused = FALSE;
}

static gboolean
sit_wayland_toplevel_create_layer_surface (SitWaylandToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  const SitWaylandLayerConfig *config = &toplevel->layer.config;
  struct wl_output *output = NULL;

  if (!toplevel->layer.enabled)
    return FALSE;

  if (!display_wayland->layer_shell)
    {
      g_warning ("The compositor does not support the layer shell, showing a regular window instead");
      return FALSE;
    }

  if (config->monitor)
    output = sit_wayland_monitor_get_wl_output (config->monitor);

  sit_surface_freeze_updates (surface);

  toplevel->layer.surface =
    zwlr_layer_shell_v1_get_layer_surface (display_wayland->layer_shell,
                                           wayland_surface->display_server.wl_surface,
                                           output,
                                           config->layer,
                                           config->name_space ? config->name_space : "sit");
  wl_proxy_set_queue ((struct wl_proxy *) toplevel->layer.surface, wayland_surface->event_queue);
  zwlr_layer_surface_v1_add_listener (toplevel->layer.surface, &layer_surface_listener, toplevel);

  toplevel->layer.sent_width = -1;
  toplevel->layer.sent_height = -1;
  layer_apply_state (toplevel);

  wayland_surface->next_layout.surface_geometry_dirty = TRUE;
  sit_wayland_toplevel_compute_layer_size (toplevel);

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
  wl_surface_commit (wayland_surface->display_server.wl_surface);

  return TRUE;
}

gboolean
sit_wayland_display_has_layer_shell (SitDisplay *display)
{
  return SIT_IS_WAYLAND_DISPLAY (display) &&
         SIT_WAYLAND_DISPLAY (display)->layer_shell != NULL;
}

guint
sit_wayland_display_get_layer_shell_version (SitDisplay *display)
{
  if (!sit_wayland_display_has_layer_shell (display))
    return 0;

  return zwlr_layer_shell_v1_get_version (SIT_WAYLAND_DISPLAY (display)->layer_shell);
}

gboolean
sit_wayland_toplevel_set_layer_config (SitToplevel                 *toplevel,
                                       const SitWaylandLayerConfig *config)
{
  SitWaylandToplevel *wayland_toplevel;
  SitWaylandSurface *wayland_surface;
  SitWaylandLayerConfig *current;
  gboolean remap;

  g_return_val_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel), FALSE);

  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  current = &wayland_toplevel->layer.config;

  remap = wayland_toplevel->layer.surface &&
          (g_strcmp0 (current->name_space, config->name_space) != 0 ||
           current->monitor != config->monitor ||
           (current->layer != config->layer &&
            zwlr_layer_surface_v1_get_version (wayland_toplevel->layer.surface) <
            ZWLR_LAYER_SURFACE_V1_SET_LAYER_SINCE_VERSION));

  remap = remap || (wayland_surface->mapped && !wayland_toplevel->layer.enabled);

  if (wayland_toplevel->layer.surface && !remap && current->layer != config->layer)
    zwlr_layer_surface_v1_set_layer (wayland_toplevel->layer.surface, config->layer);

  g_free (current->name_space);
  g_clear_object (&current->monitor);
  *current = *config;
  current->name_space = g_strdup (config->name_space);
  current->monitor = config->monitor ? g_object_ref (config->monitor) : NULL;
  wayland_toplevel->layer.enabled = TRUE;

  if (!wayland_toplevel->layer.surface || remap)
    return remap;

  layer_apply_state (wayland_toplevel);
  wayland_toplevel->layer.sent_width = -1;
  wayland_toplevel->layer.sent_height = -1;
  wayland_toplevel->layer.sent_exclusive_zone = config->auto_exclusive_zone ? -1 : config->exclusive_zone;
  layer_sync_size (wayland_toplevel);

  wayland_surface->next_layout.surface_geometry_dirty = TRUE;
  sit_surface_request_layout (SIT_SURFACE (toplevel));

  if (wayland_surface->initial_configure_received)
    wl_surface_commit (wayland_surface->display_server.wl_surface);

  return FALSE;
}

gboolean
sit_wayland_toplevel_is_layer (SitToplevel *toplevel)
{
  return SIT_IS_WAYLAND_TOPLEVEL (toplevel) &&
         SIT_WAYLAND_TOPLEVEL (toplevel)->layer.enabled;
}

gpointer
sit_wayland_toplevel_get_layer_surface (SitToplevel *toplevel)
{
  if (!SIT_IS_WAYLAND_TOPLEVEL (toplevel))
    return NULL;

  return SIT_WAYLAND_TOPLEVEL (toplevel)->layer.surface;
}

int
sit_wayland_toplevel_get_layer_exclusive_zone (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel;

  if (!SIT_IS_WAYLAND_TOPLEVEL (toplevel))
    return 0;

  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  if (!wayland_toplevel->layer.config.auto_exclusive_zone)
    return wayland_toplevel->layer.config.exclusive_zone;

  return MAX (wayland_toplevel->layer.sent_exclusive_zone, 0);
}

void
sit_wayland_toplevel_set_layer_closed_func (SitToplevel *toplevel,
                                            GCallback    func,
                                            gpointer     data)
{
  SitWaylandToplevel *wayland_toplevel;

  g_return_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel));

  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  wayland_toplevel->layer.closed_func = func;
  wayland_toplevel->layer.closed_data = data;
}

void
sit_wayland_surface_set_layer_focus (SitSurface *surface,
                                     gboolean    focused)
{
  SitWaylandToplevel *toplevel;

  if (!SIT_IS_WAYLAND_TOPLEVEL (surface))
    return;

  toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  if (!toplevel->layer.surface || toplevel->layer.focused == focused)
    return;

  toplevel->layer.focused = focused;
  if (focused)
    sit_synthesize_surface_state (surface, 0, SIT_TOPLEVEL_STATE_FOCUSED);
  else
    sit_synthesize_surface_state (surface, SIT_TOPLEVEL_STATE_FOCUSED, 0);
}

static void
sit_wayland_surface_create_xdg_toplevel (SitWaylandToplevel *wayland_toplevel)
{
  SitSurface *surface = SIT_SURFACE (wayland_toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_toplevel);
  const char *app_id;

  sit_surface_freeze_updates (surface);
  sit_wayland_surface_create_xdg_surface_resources (surface);

  XDG_SHELL_CALL (xdg_toplevel, create_resources, wayland_toplevel, wayland_toplevel);

  if (!wayland_toplevel->display_server.xdg_toplevel ||
      xdg_toplevel_get_version (wayland_toplevel->display_server.xdg_toplevel) <
      XDG_TOPLEVEL_WM_CAPABILITIES_SINCE_VERSION)
    {
      wayland_toplevel->capabilities |=
        (SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU |
         SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE |
         SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN |
         SIT_TOPLEVEL_CAPABILITIES_MINIMIZE);
      g_object_notify (G_OBJECT (wayland_toplevel), "capabilities");
    }

  sit_wayland_toplevel_sync_parent (wayland_toplevel);
  sit_wayland_toplevel_sync_parent_of_imported (wayland_toplevel);
  sit_wayland_toplevel_sync_title (wayland_toplevel);

  if (wayland_toplevel->initial_state.set_flags & SIT_TOPLEVEL_STATE_MAXIMIZED)
    XDG_SHELL_CALL (xdg_toplevel, set_maximized, wayland_toplevel);
  if (wayland_toplevel->initial_state.set_flags & SIT_TOPLEVEL_STATE_MINIMIZED)
    XDG_SHELL_CALL (xdg_toplevel, set_minimized, wayland_toplevel);
  if (wayland_toplevel->initial_state.set_flags & SIT_TOPLEVEL_STATE_FULLSCREEN)
    XDG_SHELL_CALL (xdg_toplevel, set_fullscreen, wayland_toplevel, wayland_toplevel->initial_fullscreen_output);
  wayland_toplevel->initial_fullscreen_output = NULL;

  app_id = wayland_toplevel->application.application_id;
  if (app_id == NULL)
    app_id = g_get_prgname ();

  if (app_id == NULL)
    app_id = "SIT Application";

  sit_wayland_toplevel_set_application_id (SIT_TOPLEVEL (wayland_toplevel), app_id);

  maybe_set_xdg_dialog_modal (wayland_toplevel);

  maybe_set_xdg_toplevel_icon (wayland_toplevel);
  attempt_restore_toplevel (wayland_toplevel);

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
  wl_surface_commit (wayland_surface->display_server.wl_surface);
}

static const char *
get_default_title (void)
{
  const char *title;

  title = g_get_application_name ();
  if (!title)
    title = g_get_prgname ();
  if (!title)
    title = "";

  return title;
}

static void
sit_wayland_toplevel_init (SitWaylandToplevel *toplevel)
{
  toplevel->initial_fullscreen_output = NULL;
  toplevel->shortcuts_inhibitors = g_hash_table_new (NULL, NULL);
  toplevel->saved_width = -1;
  toplevel->saved_height = -1;

  toplevel->title = g_strdup (get_default_title ());
  toplevel->gravity = SIT_GRAVITY_NORTH_WEST;
}

static void
sit_wayland_toplevel_set_title (SitWaylandToplevel *toplevel,
                                const char         *title)
{
  const char *end;
  gsize title_length;

  g_return_if_fail (title != NULL);

  if (SIT_SURFACE_DESTROYED (SIT_SURFACE (toplevel)))
    return;

  if (g_strcmp0 (toplevel->title, title) == 0)
    return;

  g_free (toplevel->title);

  title_length = MIN (strlen (title), MAX_WL_BUFFER_SIZE);
  if (g_utf8_validate (title, title_length, &end))
    {
      toplevel->title = g_malloc (end - title + 1);
      memcpy (toplevel->title, title, end - title);
      toplevel->title[end - title] = '\0';
    }
  else
    {
      toplevel->title = g_utf8_make_valid (title, title_length);
      g_warning ("Invalid utf8 passed to sit_surface_set_title: '%s'", title);
    }

  sit_wayland_toplevel_sync_title (toplevel);
}

static void
sit_wayland_toplevel_set_startup_id (SitWaylandToplevel *toplevel,
                                     const char         *startup_id)
{
  SitWaylandDisplay *display =
    SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (toplevel)));
  SitWaylandSurface *surface = SIT_WAYLAND_SURFACE (toplevel);
  char *free_me = NULL;

  if (!startup_id)
    {
      free_me = g_steal_pointer (&display->startup_notification_id);
      startup_id = free_me;
    }

  if (display->xdg_activation && startup_id)
    xdg_activation_v1_activate (display->xdg_activation,
                                startup_id,
                                surface->display_server.wl_surface);

  g_free (free_me);
}

static gboolean
maybe_set_xdg_dialog_modal (SitWaylandToplevel *wayland_toplevel)
{
  SitWaylandDisplay *display_wayland =
    SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (wayland_toplevel)));

  if (!display_wayland->xdg_wm_dialog)
    return FALSE;
  if (!is_realized_toplevel (SIT_WAYLAND_SURFACE (wayland_toplevel)))
    return FALSE;

  if (!wayland_toplevel->display_server.xdg_dialog)
    {
      wayland_toplevel->display_server.xdg_dialog =
        xdg_wm_dialog_v1_get_xdg_dialog (display_wayland->xdg_wm_dialog,
                                         wayland_toplevel->display_server.xdg_toplevel);
    }

  if (SIT_SURFACE (wayland_toplevel)->modal_hint)
    xdg_dialog_v1_set_modal (wayland_toplevel->display_server.xdg_dialog);
  else
    xdg_dialog_v1_unset_modal (wayland_toplevel->display_server.xdg_dialog);

  return TRUE;
}

static void
sit_wayland_toplevel_set_modal_hint (SitWaylandToplevel *wayland_toplevel,
                                     gboolean            modal)
{
  SIT_SURFACE (wayland_toplevel)->modal_hint = modal;

  maybe_set_xdg_dialog_modal (wayland_toplevel);
}

void
sit_wayland_toplevel_set_geometry_hints (SitWaylandToplevel *toplevel,
                                         const SitGeometry  *geometry,
                                         SitSurfaceHints     geom_mask)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);
  int min_width, min_height;
  int max_width, max_height;

  if (SIT_SURFACE_DESTROYED (toplevel))
    return;

  if (!geometry)
    {
      geometry = &toplevel->geometry_hints;
      geom_mask = toplevel->geometry_mask;
    }

  toplevel->geometry_hints = *geometry;
  toplevel->geometry_mask = geom_mask;

  if (!is_realized_toplevel (impl))
    return;

  if (geom_mask & SIT_HINT_MIN_SIZE)
    {
      min_width = MAX (0, (geometry->min_width -
                           (impl->shadow_left + impl->shadow_right)));
      min_height = MAX (0, (geometry->min_height -
                            (impl->shadow_top + impl->shadow_bottom)));
    }
  else
    {
      min_width = 0;
      min_height = 0;
    }

  if (geom_mask & SIT_HINT_MAX_SIZE)
    {
      max_width = MAX (0, (geometry->max_width -
                           (impl->shadow_left + impl->shadow_right)));
      max_height = MAX (0, (geometry->max_height -
                            (impl->shadow_top + impl->shadow_bottom)));
    }
  else
    {
      max_width = 0;
      max_height = 0;
    }

  if (toplevel->last_sent_geometry_hints.min_width == min_width &&
      toplevel->last_sent_geometry_hints.min_height == min_height &&
      toplevel->last_sent_geometry_hints.max_width == max_width &&
      toplevel->last_sent_geometry_hints.max_height == max_height)
    return;

  XDG_SHELL_CALL (xdg_toplevel, set_min_size, toplevel, min_width, min_height);
  XDG_SHELL_CALL (xdg_toplevel, set_max_size, toplevel, max_width, max_height);

  toplevel->last_sent_geometry_hints.min_width = min_width;
  toplevel->last_sent_geometry_hints.min_height = min_height;
  toplevel->last_sent_geometry_hints.max_width = max_width;
  toplevel->last_sent_geometry_hints.max_height = max_height;
}

static gboolean
check_transient_for_loop (SitWaylandToplevel *toplevel,
                          SitWaylandToplevel *parent)
{
  while (parent)
    {
      if (parent->transient_for == toplevel)
        return TRUE;
      parent = parent->transient_for;
    }
  return FALSE;
}

static void
sit_wayland_toplevel_set_transient_for (SitWaylandToplevel *toplevel,
                                        SitSurface         *parent)
{
  g_return_if_fail (!parent || SIT_IS_WAYLAND_TOPLEVEL (parent));
  g_return_if_fail (!parent ||
                    sit_surface_get_display (SIT_SURFACE (toplevel)) == sit_surface_get_display (parent));

  if (parent)
    {
      SitWaylandToplevel *parent_toplevel = SIT_WAYLAND_TOPLEVEL (parent);

      if (check_transient_for_loop (toplevel, parent_toplevel))
        {
          g_warning ("Setting %p transient for %p would create a loop",
                     toplevel, parent);
          return;
        }
    }

  unset_transient_for_exported (toplevel);

  if (parent)
    toplevel->transient_for = SIT_WAYLAND_TOPLEVEL (parent);
  else
    toplevel->transient_for = NULL;

  sit_wayland_toplevel_sync_parent (toplevel);
}

static gboolean
maybe_set_xdg_toplevel_icon (SitWaylandToplevel *self)
{
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (self)));

  if (display_wayland->toplevel_icon == NULL ||
      self->display_server.xdg_toplevel == NULL)
    return FALSE;

  xdg_toplevel_icon_manager_v1_set_icon (display_wayland->toplevel_icon,
                                         self->display_server.xdg_toplevel,
                                         self->display_server.toplevel_icon);

  return TRUE;
}

static void
sit_wayland_toplevel_set_icon_list (SitWaylandToplevel *self,
                                    GList              *textures)
{
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (self)));
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (self);

  if (display_wayland->toplevel_icon == NULL)
    return;

  g_clear_pointer (&self->display_server.toplevel_icon, xdg_toplevel_icon_v1_destroy);
  g_clear_list (&self->icons, NULL);

  self->display_server.toplevel_icon = xdg_toplevel_icon_manager_v1_create_icon (display_wayland->toplevel_icon);

  for (GList *l = textures; l; l = l->next)
    {
      SitTexture *texture = l->data;
      struct wl_buffer *buffer;

      buffer = _sit_wayland_shm_texture_get_wl_buffer (display_wayland, texture);
      self->icons = g_list_prepend (self->icons, buffer);
      xdg_toplevel_icon_v1_add_buffer (self->display_server.toplevel_icon, buffer, 1);
    }

  if (maybe_set_xdg_toplevel_icon (self))
    {
      sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
      wl_surface_commit (wayland_surface->display_server.wl_surface);
    }
}

static void
sit_wayland_toplevel_set_decorated (SitWaylandToplevel *self,
                                    gboolean            decorated)
{
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (self)));

  if (self->decorated == decorated)
    return;

  self->decorated = decorated;

  if (display_wayland->server_decoration_manager)
    {
      if (self->server_decoration == NULL)
        self->server_decoration =
            org_kde_kwin_server_decoration_manager_create (display_wayland->server_decoration_manager,
                                                           sit_wayland_surface_get_wl_surface (SIT_SURFACE (self)));

      org_kde_kwin_server_decoration_request_mode (self->server_decoration,
                                                   decorated ? ORG_KDE_KWIN_SERVER_DECORATION_MANAGER_MODE_SERVER
                                                             : ORG_KDE_KWIN_SERVER_DECORATION_MANAGER_MODE_CLIENT);
    }

  g_object_notify (G_OBJECT (self), "decorated");
}

#define LAST_PROP 1

static void
sit_wayland_toplevel_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  switch (prop_id)
    {
    case LAST_PROP + SIT_TOPLEVEL_PROP_TITLE:
      sit_wayland_toplevel_set_title (toplevel, g_value_get_string (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_STARTUP_ID:
      sit_wayland_toplevel_set_startup_id (toplevel, g_value_get_string (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TRANSIENT_FOR:
      sit_wayland_toplevel_set_transient_for (toplevel, g_value_get_object (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_MODAL:
      sit_wayland_toplevel_set_modal_hint (toplevel, g_value_get_boolean (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_ICON_LIST:
      sit_wayland_toplevel_set_icon_list (toplevel, g_value_get_pointer (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DECORATED:
      sit_wayland_toplevel_set_decorated (toplevel, g_value_get_boolean (value));
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DELETABLE:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_FULLSCREEN_MODE:
      surface->fullscreen_mode = g_value_get_enum (value);
      g_object_notify_by_pspec (object, pspec);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_GRAVITY:
      toplevel->gravity = g_value_get_enum (value);
      g_object_notify_by_pspec (object, pspec);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_wayland_toplevel_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitWaylandToplevel *toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  switch (prop_id)
    {
    case LAST_PROP + SIT_TOPLEVEL_PROP_STATE:
      g_value_set_flags (value, surface->state);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TITLE:
      g_value_set_string (value, toplevel->title);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_STARTUP_ID:
      g_value_set_string (value, "");
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_TRANSIENT_FOR:
      g_value_set_object (value, toplevel->transient_for);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_MODAL:
      g_value_set_boolean (value, surface->modal_hint);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_ICON_LIST:
      g_value_set_pointer (value, NULL);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DECORATED:
      g_value_set_boolean (value, toplevel->decorated);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_DELETABLE:
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_FULLSCREEN_MODE:
      g_value_set_enum (value, surface->fullscreen_mode);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED:
      g_value_set_boolean (value, surface->shortcuts_inhibited);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_CAPABILITIES:
      g_value_set_flags (value, toplevel->capabilities);
      break;

    case LAST_PROP + SIT_TOPLEVEL_PROP_GRAVITY:
      g_value_set_enum (value, toplevel->gravity);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_wayland_toplevel_finalize (GObject *object)
{
  SitWaylandToplevel *self = SIT_WAYLAND_TOPLEVEL (object);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (object)));

  display_wayland->toplevels = g_list_remove (display_wayland->toplevels, self);

  unset_transient_for_exported (self);

  g_free (self->layer.config.name_space);
  g_clear_object (&self->layer.config.monitor);

  g_free (self->application.application_id);

  g_free (self->session_id);
  g_clear_pointer (&self->toplevel_session, xx_toplevel_session_v1_destroy);

  g_free (self->title);
  g_clear_pointer (&self->shortcuts_inhibitors, g_hash_table_unref);

  g_clear_pointer (&self->idle_inhibitor, zwp_idle_inhibitor_v1_destroy);

  g_clear_pointer (&self->display_server.toplevel_icon, xdg_toplevel_icon_v1_destroy);
  g_list_free (self->icons);

  G_OBJECT_CLASS (sit_wayland_toplevel_parent_class)->finalize (object);
}

static void
sit_wayland_toplevel_constructed (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitFrameClock *frame_clock;

  frame_clock = _sit_frame_clock_idle_new ();
  sit_surface_set_frame_clock (surface, frame_clock);
  g_object_unref (frame_clock);

  sit_wayland_toplevel_init_capabilities (SIT_WAYLAND_TOPLEVEL (surface));

  display_wayland->toplevels = g_list_prepend (display_wayland->toplevels, object);

  G_OBJECT_CLASS (sit_wayland_toplevel_parent_class)->constructed (object);
}

static void
sit_wayland_toplevel_class_init (SitWaylandToplevelClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitSurfaceClass *surface_class = SIT_SURFACE_CLASS (class);
  SitWaylandSurfaceClass *wayland_surface_class = SIT_WAYLAND_SURFACE_CLASS (class);

  object_class->get_property = sit_wayland_toplevel_get_property;
  object_class->set_property = sit_wayland_toplevel_set_property;
  object_class->finalize = sit_wayland_toplevel_finalize;
  object_class->constructed = sit_wayland_toplevel_constructed;

  surface_class->compute_size = sit_wayland_toplevel_compute_size;

  wayland_surface_class->handle_configure = sit_wayland_toplevel_handle_configure;
  wayland_surface_class->hide_surface = sit_wayland_toplevel_hide_surface;

  sit_toplevel_install_properties (object_class, 1);
}

static void
synthesize_initial_surface_state (SitWaylandToplevel *wayland_toplevel,
                                  SitToplevelState    unset_flags,
                                  SitToplevelState    set_flags)
{
  wayland_toplevel->initial_state.unset_flags |= unset_flags;
  wayland_toplevel->initial_state.set_flags &= ~unset_flags;

  wayland_toplevel->initial_state.set_flags |= set_flags;
  wayland_toplevel->initial_state.unset_flags &= ~set_flags;
}

static gboolean
sit_wayland_toplevel_minimize (SitToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  if (SIT_SURFACE_DESTROYED (surface))
    return TRUE;

  if (!is_realized_toplevel (impl))
    return TRUE;

  /* FIXME: xdg_toplevel does not come with a minimized state that we can
   * query or get notified of. This means we cannot implement the full
   * SitSurface API, and our state will not reflect minimization.
   */
  XDG_SHELL_CALL (xdg_toplevel, set_minimized, wayland_toplevel);

  return TRUE;
}

static void
sit_wayland_toplevel_maximize (SitToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (surface);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  sit_wayland_toplevel_save_size (wayland_toplevel);

  if (is_realized_toplevel (wayland_surface))
    {
      XDG_SHELL_CALL (xdg_toplevel, set_maximized, wayland_toplevel);
    }
  else
    {
      synthesize_initial_surface_state (wayland_toplevel, 0, SIT_TOPLEVEL_STATE_MAXIMIZED);
    }
}

static void
sit_wayland_toplevel_unmaximize (SitToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (surface);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (is_realized_toplevel (wayland_surface))
    {
      XDG_SHELL_CALL (xdg_toplevel, unset_maximized, wayland_toplevel);
    }
  else
    {
      synthesize_initial_surface_state (wayland_toplevel, SIT_TOPLEVEL_STATE_MAXIMIZED, 0);
    }
}

static void
sit_wayland_toplevel_fullscreen_on_monitor (SitWaylandToplevel *wayland_toplevel,
                                            SitMonitor         *monitor)
{
  SitSurface *surface = SIT_SURFACE (wayland_toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (surface);
  struct wl_output *output = ((SitWaylandMonitor *)monitor)->output;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  sit_wayland_toplevel_save_size (wayland_toplevel);

  if (is_realized_toplevel (wayland_surface))
    {
      XDG_SHELL_CALL (xdg_toplevel, set_fullscreen, wayland_toplevel, output);
    }
  else
    {
      synthesize_initial_surface_state (wayland_toplevel, 0, SIT_TOPLEVEL_STATE_FULLSCREEN);
      wayland_toplevel->initial_fullscreen_output = output;
    }
}

static void
sit_wayland_toplevel_fullscreen (SitWaylandToplevel *wayland_toplevel)
{
  SitSurface *surface = SIT_SURFACE (wayland_toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_toplevel);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  wayland_toplevel->initial_fullscreen_output = NULL;

  sit_wayland_toplevel_save_size (wayland_toplevel);

  if (is_realized_toplevel (wayland_surface))
    {
      XDG_SHELL_CALL (xdg_toplevel, set_fullscreen, wayland_toplevel, NULL);
    }
  else
    {
      synthesize_initial_surface_state (wayland_toplevel, 0, SIT_TOPLEVEL_STATE_FULLSCREEN);
    }
}

static void
sit_wayland_toplevel_unfullscreen (SitWaylandToplevel *wayland_toplevel)
{
  SitSurface *surface = SIT_SURFACE (wayland_toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_toplevel);

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  wayland_toplevel->initial_fullscreen_output = NULL;

  if (is_realized_toplevel (wayland_surface))
    {
      XDG_SHELL_CALL (xdg_toplevel, unset_fullscreen, wayland_toplevel);
    }
  else
    {
      synthesize_initial_surface_state (wayland_toplevel, SIT_TOPLEVEL_STATE_FULLSCREEN, 0);
    }
}

static void
sit_wayland_toplevel_show (SitWaylandToplevel *toplevel)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);

  if (impl->mapped)
    return;

  if (!sit_wayland_toplevel_create_layer_surface (toplevel))
    sit_wayland_surface_create_xdg_toplevel (toplevel);

  impl->mapped = TRUE;
}

static void
sit_wayland_toplevel_present (SitToplevel       *toplevel,
                              SitToplevelLayout *layout)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  gboolean pending_configure = FALSE;
  gboolean maximize;
  gboolean fullscreen;

  if (sit_toplevel_layout_get_maximized (layout, &maximize))
    {
      if (maximize)
        sit_wayland_toplevel_maximize (toplevel);
      else
        sit_wayland_toplevel_unmaximize (toplevel);
      pending_configure = TRUE;
    }

  if (sit_toplevel_layout_get_fullscreen (layout, &fullscreen))
    {
      if (fullscreen)
        {
          SitMonitor *monitor;

          monitor = sit_toplevel_layout_get_fullscreen_monitor (layout);
          if (monitor)
            sit_wayland_toplevel_fullscreen_on_monitor (wayland_toplevel, monitor);
          else
            sit_wayland_toplevel_fullscreen (wayland_toplevel);
        }
      else
        {
          sit_wayland_toplevel_unfullscreen (wayland_toplevel);
        }
      pending_configure = TRUE;
    }

  g_clear_pointer (&wayland_toplevel->layout, sit_toplevel_layout_unref);
  wayland_toplevel->layout = sit_toplevel_layout_copy (layout);

  sit_wayland_toplevel_show (wayland_toplevel);

  if (!pending_configure)
    {
      wayland_surface->next_layout.surface_geometry_dirty = TRUE;
      sit_surface_request_layout (surface);
    }
}

static void
inhibitor_active (void *data,
                  struct zwp_keyboard_shortcuts_inhibitor_v1 *inhibitor)
{
  SitToplevel *toplevel = SIT_TOPLEVEL (data);
  SitSurface *surface = SIT_SURFACE (toplevel);

  surface->shortcuts_inhibited = TRUE;
  g_object_notify (G_OBJECT (toplevel), "shortcuts-inhibited");
}

static void
inhibitor_inactive (void *data,
                    struct zwp_keyboard_shortcuts_inhibitor_v1 *inhibitor)
{
  SitToplevel *toplevel = SIT_TOPLEVEL (data);
  SitSurface *surface = SIT_SURFACE (toplevel);

  surface->shortcuts_inhibited = FALSE;
  g_object_notify (G_OBJECT (toplevel), "shortcuts-inhibited");
}

static const struct zwp_keyboard_shortcuts_inhibitor_v1_listener
zwp_keyboard_shortcuts_inhibitor_listener = {
  inhibitor_active,
  inhibitor_inactive,
};

static struct zwp_keyboard_shortcuts_inhibitor_v1 *
sit_wayland_toplevel_get_inhibitor (SitWaylandToplevel *toplevel,
                                    SitSeat            *sit_seat)
{
  return g_hash_table_lookup (toplevel->shortcuts_inhibitors, sit_seat);
}

void
sit_wayland_surface_inhibit_shortcuts (SitSurface *surface,
                                       SitSeat    *sit_seat)
{
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  struct wl_surface *wl_surface = impl->display_server.wl_surface;
  struct wl_seat *seat = sit_wayland_seat_get_wl_seat (sit_seat);
  struct zwp_keyboard_shortcuts_inhibitor_v1 *inhibitor;
  SitWaylandToplevel *toplevel;

  if (display->keyboard_shortcuts_inhibit == NULL)
    return;

  if (!is_realized_toplevel (SIT_WAYLAND_SURFACE (surface)))
    return;

  toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  if (sit_wayland_toplevel_get_inhibitor (toplevel, sit_seat))
    return; /* Already inhibited */

  inhibitor =
      zwp_keyboard_shortcuts_inhibit_manager_v1_inhibit_shortcuts (
          display->keyboard_shortcuts_inhibit, wl_surface, seat);

  g_hash_table_insert (toplevel->shortcuts_inhibitors, sit_seat, inhibitor);
}

void
sit_wayland_surface_restore_shortcuts (SitSurface *surface,
                                       SitSeat    *sit_seat)
{
  SitWaylandToplevel *toplevel;
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  struct zwp_keyboard_shortcuts_inhibitor_v1 *inhibitor;

  if (!is_realized_toplevel (impl))
    return;

  toplevel = SIT_WAYLAND_TOPLEVEL (impl);

  inhibitor = sit_wayland_toplevel_get_inhibitor (toplevel, sit_seat);
  if (inhibitor == NULL)
    return; /* Not inhibitted */

  zwp_keyboard_shortcuts_inhibitor_v1_destroy (inhibitor);
  g_hash_table_remove (toplevel->shortcuts_inhibitors, sit_seat);
}

static void
sit_wayland_toplevel_inhibit_system_shortcuts (SitToplevel *toplevel,
                                               SitEvent    *event)
{
  struct zwp_keyboard_shortcuts_inhibitor_v1 *inhibitor;
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitSeat *sit_seat;

  if (surface->shortcuts_inhibited)
    return;

  sit_seat = sit_surface_get_seat_from_event (surface, event);
  sit_wayland_surface_inhibit_shortcuts (surface, sit_seat);
  inhibitor = sit_wayland_toplevel_get_inhibitor (wayland_toplevel, sit_seat);
  if (!inhibitor)
    return;

  surface->current_shortcuts_inhibited_seat = sit_seat;
  zwp_keyboard_shortcuts_inhibitor_v1_add_listener
    (inhibitor, &zwp_keyboard_shortcuts_inhibitor_listener, toplevel);
}

static void
sit_wayland_toplevel_restore_system_shortcuts (SitToplevel *toplevel)
{
  SitSurface *surface = SIT_SURFACE (toplevel);

  sit_wayland_surface_restore_shortcuts (surface, surface->current_shortcuts_inhibited_seat);
  surface->current_shortcuts_inhibited_seat = NULL;
  surface->shortcuts_inhibited = FALSE;
  g_object_notify (G_OBJECT (toplevel), "shortcuts-inhibited");
}

static void
xdg_exported_handle_v1 (void                    *data,
                        struct zxdg_exported_v1 *zxdg_exported_v1,
                        const char              *handle)
{
  GTask *task = G_TASK (data);
  SitWaylandExported *exported = (SitWaylandExported *)g_task_get_task_data (task);

  exported->handle = g_strdup (handle);
  g_task_return_pointer (task, g_strdup (handle), g_free);
  g_object_unref (task);
}

static const struct zxdg_exported_v1_listener xdg_exported_listener_v1 = {
  xdg_exported_handle_v1
};

static void
xdg_exported_handle_v2 (void                    *data,
                        struct zxdg_exported_v2 *zxdg_exported_v2,
                        const char              *handle)
{
  GTask *task = G_TASK (data);
  SitWaylandExported *exported = (SitWaylandExported *)g_task_get_task_data (task);

  exported->handle = g_strdup (handle);
  g_task_return_pointer (task, g_strdup (handle), g_free);
  g_object_unref (task);
}

static const struct zxdg_exported_v2_listener xdg_exported_listener_v2 = {
  xdg_exported_handle_v2
};

static void
sit_wayland_toplevel_real_export_handle (SitToplevel          *toplevel,
                                         GCancellable         *cancellable,
                                         GAsyncReadyCallback   callback,
                                         gpointer              user_data)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  GTask *task;

  task = g_task_new (toplevel, cancellable, callback, user_data);

  if (display_wayland->xdg_exporter_v2)
    {
      SitWaylandExported *exported = g_new0 (SitWaylandExported, 1);
      exported->xdg_exported_v2 =
        zxdg_exporter_v2_export_toplevel (display_wayland->xdg_exporter_v2,
                                          sit_wayland_surface_get_wl_surface (surface));
      zxdg_exported_v2_add_listener (exported->xdg_exported_v2,
                                     &xdg_exported_listener_v2, task);

      wayland_toplevel->exported = g_list_prepend (wayland_toplevel->exported, exported);
      g_task_set_task_data (task, exported, NULL);
    }
  else if (display_wayland->xdg_exporter)
    {
      SitWaylandExported *exported = g_new0 (SitWaylandExported, 1);
      exported->xdg_exported =
        zxdg_exporter_v1_export (display_wayland->xdg_exporter,
                                 sit_wayland_surface_get_wl_surface (surface));
      zxdg_exported_v1_add_listener (exported->xdg_exported,
                                     &xdg_exported_listener_v1, task);

      wayland_toplevel->exported = g_list_prepend (wayland_toplevel->exported, exported);
      g_task_set_task_data (task, exported, NULL);
    }
  else
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED, "Exporting surface handles not supported");
      g_object_unref (task);
      return;
    }
}

static char *
sit_wayland_toplevel_real_export_handle_finish (SitToplevel   *toplevel,
                                                GAsyncResult  *result,
                                                GError       **error)
{
  return g_task_propagate_pointer (G_TASK (result), error);
}

static void
destroy_exported (SitWaylandExported *exported)
{
  g_clear_pointer (&exported->handle, g_free);
  g_clear_pointer (&exported->xdg_exported_v2, zxdg_exported_v2_destroy);
  g_clear_pointer (&exported->xdg_exported, zxdg_exported_v1_destroy);
  g_free (exported);
}

static void
sit_wayland_toplevel_real_unexport_handle (SitToplevel *toplevel,
                                           const char  *handle)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  g_return_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel));
  g_return_if_fail (handle != NULL);

  for (GList *l = wayland_toplevel->exported; l; l = l->next)
    {
      SitWaylandExported *exported = l->data;

      if (exported->handle && strcmp (exported->handle, handle) == 0)
        {
          wayland_toplevel->exported = g_list_delete_link (wayland_toplevel->exported, l);
          destroy_exported (exported);
          return;
        }
    }

  g_warn_if_reached ();
}

static gboolean
sit_wayland_toplevel_show_window_menu (SitToplevel *toplevel,
                                       SitEvent    *event)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (surface);
  SitSeat *seat;
  struct wl_seat *wl_seat;
  double x, y;
  uint32_t serial;

  SitEventType event_type = sit_event_get_event_type (event);
  switch ((uint32_t) event_type)
    {
    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCH_END:
      break;
    default:
      return FALSE;
    }

  if (!is_realized_toplevel (impl))
    return FALSE;

  seat = sit_event_get_seat (event);
  wl_seat = sit_wayland_seat_get_wl_seat (seat);
  sit_event_get_position (event, &x, &y);

  serial = _sit_wayland_seat_get_implicit_grab_serial (seat,
                                                       sit_event_get_device (event),
                                                       sit_event_get_event_sequence (event));

  XDG_SHELL_CALL (xdg_toplevel, show_window_menu, wayland_toplevel, wl_seat, serial, x, y);

  return TRUE;
}

static gboolean
sit_wayland_toplevel_supports_edge_constraints (SitToplevel *toplevel)
{
  return TRUE;
}

static void
sit_wayland_toplevel_begin_resize (SitToplevel    *toplevel,
                                   SitSurfaceEdge  edge,
                                   SitDevice      *device,
                                   int             button,
                                   double          x,
                                   double          y,
                                   uint32_t        timestamp)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *impl;
  SitWaylandToplevel *wayland_toplevel;
  SitEventSequence *sequence;
  uint32_t resize_edges, serial;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  switch (edge)
    {
    case SIT_SURFACE_EDGE_NORTH_WEST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_TOP_LEFT;
      break;

    case SIT_SURFACE_EDGE_NORTH:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_TOP;
      break;

    case SIT_SURFACE_EDGE_NORTH_EAST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_TOP_RIGHT;
      break;

    case SIT_SURFACE_EDGE_WEST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_LEFT;
      break;

    case SIT_SURFACE_EDGE_EAST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_RIGHT;
      break;

    case SIT_SURFACE_EDGE_SOUTH_WEST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_BOTTOM_LEFT;
      break;

    case SIT_SURFACE_EDGE_SOUTH:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_BOTTOM;
      break;

    case SIT_SURFACE_EDGE_SOUTH_EAST:
      resize_edges = ZXDG_TOPLEVEL_V6_RESIZE_EDGE_BOTTOM_RIGHT;
      break;

    default:
      g_warning ("sit_toplevel_begin_resize: bad resize edge %d!", edge);
      return;
    }

  impl = SIT_WAYLAND_SURFACE (surface);
  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  if (!is_realized_toplevel (impl))
    return;

  serial = _sit_wayland_seat_get_last_implicit_grab_serial (SIT_WAYLAND_SEAT (sit_device_get_seat (device)),
                                                            &sequence);

  XDG_SHELL_CALL (xdg_toplevel, resize, wayland_toplevel, sit_wayland_device_get_wl_seat (device), serial, resize_edges);

  if (sequence)
    sit_wayland_device_unset_touch_grab (device, sequence);
}

static void
sit_wayland_toplevel_begin_move (SitToplevel *toplevel,
                                 SitDevice   *device,
                                 int          button,
                                 double       x,
                                 double       y,
                                 uint32_t      timestamp)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *impl;
  SitWaylandToplevel *wayland_toplevel;
  SitEventSequence *sequence;
  uint32_t serial;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  impl = SIT_WAYLAND_SURFACE (surface);
  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (surface);

  if (!is_realized_toplevel (impl))
    return;

  serial = _sit_wayland_seat_get_last_implicit_grab_serial (SIT_WAYLAND_SEAT (sit_device_get_seat (device)),
                                                            &sequence);

  XDG_SHELL_CALL (xdg_toplevel, move, wayland_toplevel, sit_wayland_device_get_wl_seat (device), serial);

  if (sequence)
    sit_wayland_device_unset_touch_grab (device, sequence);
}

static void
token_done (gpointer                        data,
            struct xdg_activation_token_v1 *provider,
            const char                     *token)
{
  char **token_out = data;

  *token_out = g_strdup (token);
}

static const struct xdg_activation_token_v1_listener token_listener = {
  token_done,
};

static void
sit_wayland_toplevel_focus (SitToplevel *toplevel,
                            uint32_t     timestamp)
{
  SitSurface *surface = SIT_SURFACE (toplevel);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (toplevel);
  SitDisplay *display = sit_surface_get_display (surface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  SitWaylandSeat *seat =
    SIT_WAYLAND_SEAT (sit_display_get_default_seat (display));
  gchar *startup_id = NULL;

  startup_id = g_steal_pointer (&display_wayland->startup_notification_id);

  if (seat && display_wayland->xdg_activation)
    {
      /* If the focus request does not have a startup ID associated, get a
       * new token to activate the window.
       */
      if (!startup_id)
        {
          struct xdg_activation_token_v1 *token;
          struct wl_event_queue *event_queue;
          struct wl_surface *wl_surface = NULL;
          SitSurface *focus_surface;

          event_queue = wl_display_create_queue (display_wayland->wl_display);

          token = xdg_activation_v1_get_activation_token (display_wayland->xdg_activation);
          wl_proxy_set_queue ((struct wl_proxy *) token, event_queue);

          xdg_activation_token_v1_add_listener (token,
                                                &token_listener,
                                                &startup_id);
          xdg_activation_token_v1_set_serial (token,
                                              _sit_wayland_seat_get_last_implicit_grab_serial (seat, NULL),
                                              sit_wayland_seat_get_wl_seat (SIT_SEAT (seat)));

          focus_surface = sit_wayland_device_get_focus (sit_seat_get_keyboard (SIT_SEAT (seat)));
          if (focus_surface)
            wl_surface = sit_wayland_surface_get_wl_surface (focus_surface);
          if (wl_surface)
            xdg_activation_token_v1_set_surface (token, wl_surface);

          xdg_activation_token_v1_commit (token);

          while (startup_id == NULL)
            {
              sit_wayland_display_dispatch_queue (SIT_DISPLAY (display_wayland),
                                                  event_queue);
            }

          xdg_activation_token_v1_destroy (token);
          wl_event_queue_destroy (event_queue);
        }

      xdg_activation_v1_activate (display_wayland->xdg_activation,
                                  startup_id,
                                  wayland_surface->display_server.wl_surface);
    }

  g_free (startup_id);
}

static void
sit_wayland_toplevel_iface_init (SitToplevelInterface *iface)
{
  iface->present = sit_wayland_toplevel_present;
  iface->minimize = sit_wayland_toplevel_minimize;
  iface->focus = sit_wayland_toplevel_focus;
  iface->show_window_menu = sit_wayland_toplevel_show_window_menu;
  iface->supports_edge_constraints = sit_wayland_toplevel_supports_edge_constraints;
  iface->inhibit_system_shortcuts = sit_wayland_toplevel_inhibit_system_shortcuts;
  iface->restore_system_shortcuts = sit_wayland_toplevel_restore_system_shortcuts;
  iface->begin_resize = sit_wayland_toplevel_begin_resize;
  iface->begin_move = sit_wayland_toplevel_begin_move;
  iface->export_handle = sit_wayland_toplevel_real_export_handle;
  iface->export_handle_finish = sit_wayland_toplevel_real_export_handle_finish;
  iface->unexport_handle = sit_wayland_toplevel_real_unexport_handle;
}

/* }}} */
/* {{{ Private Toplevel API */

void
sit_wayland_toplevel_set_default_application_id (SitToplevel *toplevel,
                                                 const char  *application_id)
{
  SitWaylandToplevel *wayland_toplevel;

  g_return_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel));

  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  g_free (wayland_toplevel->application.application_id);
  wayland_toplevel->application.application_id = g_strdup (application_id);
}

void
sit_wayland_toplevel_destroy (SitToplevel *toplevel)
{
  SitWaylandToplevel *self = SIT_WAYLAND_TOPLEVEL (toplevel);

  while (self->exported)
    {
      SitWaylandExported *exported = self->exported->data;
      self->exported = g_list_delete_link (self->exported, self->exported);
      if (exported->handle == NULL)
        {
          GTask *task;

          if (exported->xdg_exported_v2)
            task = G_TASK (wl_proxy_get_user_data ((struct wl_proxy *) exported->xdg_exported_v2));
          else
            task = G_TASK (wl_proxy_get_user_data ((struct wl_proxy *) exported->xdg_exported));

          g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED, "Surface was destroyed");
          g_object_unref (task);
        }

      destroy_exported (exported);
    }
}

/* }}} */
/* {{{ Toplevel API */

/**
 * sit_wayland_toplevel_set_application_id:
 * @toplevel: (type SitWaylandToplevel): a `SitToplevel`
 * @application_id: the application id for the @toplevel
 *
 * Sets the application id on a `SitToplevel`.
 */
void
sit_wayland_toplevel_set_application_id (SitToplevel *toplevel,
                                         const char  *application_id)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitWaylandSurface *impl;

  g_return_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel));

  g_return_if_fail (application_id != NULL);

  if (SIT_SURFACE_DESTROYED (toplevel))
    return;

  impl = SIT_WAYLAND_SURFACE (toplevel);

  if (!is_realized_toplevel (impl))
    return;

  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  XDG_SHELL_CALL (xdg_toplevel, set_app_id, wayland_toplevel, application_id);
}

gboolean
sit_wayland_toplevel_inhibit_idle (SitToplevel *toplevel)
{
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SURFACE (toplevel)));
  SitWaylandToplevel *wayland_toplevel;

  g_return_val_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel), FALSE);
  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  if (!display_wayland->idle_inhibit_manager)
    return FALSE;

  if (!wayland_toplevel->idle_inhibitor)
    {
      g_assert (wayland_toplevel->idle_inhibitor_refcount == 0);

      wayland_toplevel->idle_inhibitor =
          zwp_idle_inhibit_manager_v1_create_inhibitor (display_wayland->idle_inhibit_manager,
                                                        sit_wayland_surface_get_wl_surface (SIT_SURFACE (wayland_toplevel)));

      for (gsize i = 0; i < sit_surface_get_n_subsurfaces (SIT_SURFACE (toplevel)); i++)
        {
          SitSubsurface *subsurface = sit_surface_get_subsurface (SIT_SURFACE (toplevel), i);
          sit_wayland_subsurface_inhibit_idle (subsurface);
        }
    }

  ++wayland_toplevel->idle_inhibitor_refcount;

  return TRUE;
}

void
sit_wayland_toplevel_uninhibit_idle (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel;

  g_return_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel));
  wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  g_assert (wayland_toplevel->idle_inhibitor &&
            wayland_toplevel->idle_inhibitor_refcount > 0);

  if (--wayland_toplevel->idle_inhibitor_refcount == 0)
    {
      g_clear_pointer (&wayland_toplevel->idle_inhibitor,
                       zwp_idle_inhibitor_v1_destroy);

      for (gsize i = 0; i < sit_surface_get_n_subsurfaces (SIT_SURFACE (toplevel)); i++)
        {
          SitSubsurface *subsurface = sit_surface_get_subsurface (SIT_SURFACE (toplevel), i);
          sit_wayland_subsurface_uninhibit_idle (subsurface);
        }
    }
}

/**
 * SitWaylandToplevelExported:
 * @toplevel: (type SitWaylandToplevel): the `SitToplevel` that is exported
 * @handle: the handle
 * @user_data: user data that was passed to [method@SitWayland.WaylandToplevel.export_handle]
 *
 * Callback that gets called when the handle for a surface has been
 * obtained from the Wayland compositor.
 *
 * This callback is used in [method@SitWayland.WaylandToplevel.export_handle].
 *
 * The @handle can be passed to other processes, for the purpose of
 * marking surfaces as transient for out-of-process surfaces.
 */

typedef struct {
  SitWaylandToplevelExported callback;
  gpointer user_data;
  GDestroyNotify destroy;
} ExportHandleData;

static void
export_handle_done (GObject      *source,
                    GAsyncResult *result,
                    void         *user_data)
{
  SitToplevel *toplevel = SIT_TOPLEVEL (source);
  ExportHandleData *data = (ExportHandleData *)user_data;
  char *handle;

  handle = sit_toplevel_export_handle_finish (toplevel, result, NULL);
  data->callback (toplevel, handle, data->user_data);
  g_free (handle);

  if (data->destroy)
    data->destroy (data->user_data);

  g_free (data);
}

/**
 * sit_wayland_toplevel_export_handle:
 * @toplevel: (type SitWaylandToplevel): the `SitToplevel` to obtain a handle for
 * @callback: (scope notified) (closure user_data) (destroy destroy_func): callback to call with the handle
 * @user_data: user data for @callback
 * @destroy_func: destroy notify for @user_data
 *
 * Asynchronously obtains a handle for a surface that can be passed
 * to other processes.
 *
 * When the handle has been obtained, @callback will be called.
 *
 * It is an error to call this function on a surface that is already
 * exported.
 *
 * When the handle is no longer needed, [method@SitWayland.WaylandToplevel.unexport_handle]
 * should be called to clean up resources.
 *
 * The main purpose for obtaining a handle is to mark a surface
 * from another surface as transient for this one, see
 * [method@SitWayland.WaylandToplevel.set_transient_for_exported].
 *
 * Before 4.12, this API could not safely be used multiple times,
 * since there was no reference counting for handles. Starting with
 * 4.12, every call to this function obtains a new handle, and every
 * call to [method@SitWayland.WaylandToplevel.drop_exported_handle] drops
 * just the handle that it is given.
 *
 * Note that this API depends on an unstable Wayland protocol,
 * and thus may require changes in the future.
 *
 * Return value: %TRUE if the handle has been requested, %FALSE if
 *   an error occurred.
 */
gboolean
sit_wayland_toplevel_export_handle (SitToplevel                *toplevel,
                                    SitWaylandToplevelExported  callback,
                                    gpointer                    user_data,
                                    GDestroyNotify              destroy_func)
{
  ExportHandleData *data;

  g_return_val_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel), FALSE);

  data = g_new (ExportHandleData, 1);
  data->callback = callback;
  data->user_data = user_data;
  data->destroy = destroy_func;

  sit_toplevel_export_handle (toplevel, NULL, export_handle_done, data);

  return TRUE;
}

/**
 * sit_wayland_toplevel_unexport_handle:
 * @toplevel: (type SitWaylandToplevel): the `SitToplevel` to unexport
 *
 * Destroys the handle that was obtained with
 * sit_wayland_toplevel_export_handle().
 *
 * It is an error to call this function on a surface that
 * does not have a handle.
 *
 * Since 4.12, this function does nothing. Use
 * [method@SitWayland.WaylandToplevel.drop_exported_handle] instead to drop a
 * handle that was obtained with [method@SitWayland.WaylandToplevel.export_handle].
 *
 * Note that this API depends on an unstable Wayland protocol,
 * and thus may require changes in the future.
 *
 * Deprecated: 4.12: Use [method@SitWayland.WaylandToplevel.drop_exported_handle]
 *   instead, this function does nothing
 */
void
sit_wayland_toplevel_unexport_handle (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  if (wayland_toplevel->exported != NULL &&
      wayland_toplevel->exported->next == NULL)
    {
      SitWaylandExported *exported = wayland_toplevel->exported->data;

      if (exported->handle)
        {
          sit_toplevel_unexport_handle (toplevel, exported->handle);
          return;
        }
    }

  g_warning ("Use sit_wayland_toplevel_drop_exported_handle()");
}

/**
 * sit_wayland_toplevel_drop_exported_handle:
 * @toplevel: (type SitWaylandToplevel): the `SitToplevel` that was exported
 * @handle: the handle to drop
 *
 * Destroy a handle that was obtained with sit_wayland_toplevel_export_handle().
 *
 * Note that this API depends on an unstable Wayland protocol,
 * and thus may require changes in the future.
 *
 * Since: 4.12
 */
void
sit_wayland_toplevel_drop_exported_handle (SitToplevel *toplevel,
                                           const char  *handle)
{
  sit_toplevel_unexport_handle (toplevel, handle);
}

static void
unset_transient_for_exported (SitWaylandToplevel *toplevel)
{
  g_clear_pointer (&toplevel->imported_transient_for, zxdg_imported_v1_destroy);
  g_clear_pointer (&toplevel->imported_transient_for_v2, zxdg_imported_v2_destroy);
}

static void
xdg_imported_destroyed (void                    *data,
                        struct zxdg_imported_v1 *zxdg_imported_v1)
{
  unset_transient_for_exported (SIT_WAYLAND_TOPLEVEL (data));
}

static const struct zxdg_imported_v1_listener xdg_imported_listener = {
  xdg_imported_destroyed,
};

static void
xdg_imported_v2_destroyed (void                    *data,
                           struct zxdg_imported_v2 *zxdg_imported_v1)
{
  unset_transient_for_exported (SIT_WAYLAND_TOPLEVEL (data));
}

static const struct zxdg_imported_v2_listener xdg_imported_listener_v2 = {
  xdg_imported_v2_destroyed,
};

/**
 * sit_wayland_toplevel_set_transient_for_exported:
 * @toplevel: (type SitWaylandToplevel): the `SitToplevel` to make as transient
 * @parent_handle_str: an exported handle for a surface
 *
 * Marks @toplevel as transient for the surface to which the given
 * @parent_handle_str refers.
 *
 * Typically, the handle will originate from a
 * [method@SitWayland.WaylandToplevel.export_handle] call in another process.
 *
 * Note that this API depends on an unstable Wayland protocol,
 * and thus may require changes in the future.
 *
 * Return value: %TRUE if the surface has been marked as transient,
 *   %FALSE if an error occurred.
 */
gboolean
sit_wayland_toplevel_set_transient_for_exported (SitToplevel *toplevel,
                                                 const char  *parent_handle_str)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (toplevel);
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  g_return_val_if_fail (SIT_IS_WAYLAND_TOPLEVEL (toplevel), FALSE);
  g_return_val_if_fail (SIT_IS_WAYLAND_DISPLAY (display), FALSE);

  if (!display_wayland->xdg_importer && !display_wayland->xdg_importer_v2)
    {
      g_warning ("Server is missing xdg_foreign support");
      return FALSE;
    }

  sit_wayland_toplevel_set_transient_for (SIT_WAYLAND_TOPLEVEL (impl), NULL);

  if (display_wayland->xdg_importer)
    {
      wayland_toplevel->imported_transient_for =
        zxdg_importer_v1_import (display_wayland->xdg_importer, parent_handle_str);
      zxdg_imported_v1_add_listener (wayland_toplevel->imported_transient_for,
                                     &xdg_imported_listener,
                                     toplevel);
    }
  else
    {
      wayland_toplevel->imported_transient_for_v2 =
        zxdg_importer_v2_import_toplevel (display_wayland->xdg_importer_v2, parent_handle_str);
      zxdg_imported_v2_add_listener (wayland_toplevel->imported_transient_for_v2,
                                     &xdg_imported_listener_v2,
                                     toplevel);
    }

  sit_wayland_toplevel_sync_parent_of_imported (wayland_toplevel);

  return TRUE;
}

void
sit_wayland_toplevel_set_session_id (SitToplevel *toplevel,
                                     const char  *session_id)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  g_clear_pointer (&wayland_toplevel->session_id, g_free);
  wayland_toplevel->session_id = g_strdup (session_id);
}

const char *
sit_wayland_toplevel_get_session_id (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);

  return wayland_toplevel->session_id;
}

void
sit_wayland_toplevel_restore_from_session (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  if (display_wayland->xx_session && wayland_toplevel->display_server.xdg_toplevel)
    {
      wayland_toplevel->toplevel_session =
        xx_session_v1_restore_toplevel (display_wayland->xx_session,
                                        wayland_toplevel->display_server.xdg_toplevel,
                                        wayland_toplevel->session_id);
    }
}

void
sit_wayland_toplevel_remove_from_session (SitToplevel *toplevel)
{
  SitWaylandToplevel *wayland_toplevel = SIT_WAYLAND_TOPLEVEL (toplevel);
  SitDisplay *display = sit_surface_get_display (SIT_SURFACE (toplevel));
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  if (display_wayland->xx_session && wayland_toplevel->toplevel_session)
    {
      xx_toplevel_session_v1_remove (wayland_toplevel->toplevel_session);
      wayland_toplevel->toplevel_session = NULL;
    }
}

/* }}} */
/* vim:set foldmethod=marker: */
