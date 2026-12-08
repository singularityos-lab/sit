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

#include "sitwaylandpopup.h"
#include "sitsurface-wayland-private.h"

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
#include "sittoplevel-wayland-private.h"

#include <wayland/xdg-shell-unstable-v6-client-protocol.h>
#include <wayland/xdg-foreign-unstable-v2-client-protocol.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <netinet/in.h>
#include <unistd.h>

#include "sitsurface-wayland-private.h"

static void update_popup_layout_state (SitWaylandPopup *wayland_popup,
                                       int              x,
                                       int              y,
                                       int              width,
                                       int              height,
                                       SitPopupLayout  *layout);

/* {{{ Utilities */

static gboolean
is_realized_shell_surface (SitWaylandSurface *impl)
{
  return (impl->display_server.xdg_surface ||
          impl->display_server.zxdg_surface_v6);
}

static enum xdg_positioner_anchor
rect_anchor_to_anchor (SitGravity rect_anchor)
{
  switch (rect_anchor)
    {
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
      return XDG_POSITIONER_ANCHOR_TOP_LEFT;
    case SIT_GRAVITY_NORTH:
      return XDG_POSITIONER_ANCHOR_TOP;
    case SIT_GRAVITY_NORTH_EAST:
      return XDG_POSITIONER_ANCHOR_TOP_RIGHT;
    case SIT_GRAVITY_WEST:
      return XDG_POSITIONER_ANCHOR_LEFT;
    case SIT_GRAVITY_CENTER:
      return XDG_POSITIONER_ANCHOR_NONE;
    case SIT_GRAVITY_EAST:
      return XDG_POSITIONER_ANCHOR_RIGHT;
    case SIT_GRAVITY_SOUTH_WEST:
      return XDG_POSITIONER_ANCHOR_BOTTOM_LEFT;
    case SIT_GRAVITY_SOUTH:
      return XDG_POSITIONER_ANCHOR_BOTTOM;
    case SIT_GRAVITY_SOUTH_EAST:
      return XDG_POSITIONER_ANCHOR_BOTTOM_RIGHT;
    default: 
      g_assert_not_reached ();
    } 
}

static enum xdg_positioner_gravity
surface_anchor_to_gravity (SitGravity rect_anchor)
{
  switch (rect_anchor)
    {
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
      return XDG_POSITIONER_GRAVITY_BOTTOM_RIGHT;
    case SIT_GRAVITY_NORTH:
      return XDG_POSITIONER_GRAVITY_BOTTOM;
    case SIT_GRAVITY_NORTH_EAST:
      return XDG_POSITIONER_GRAVITY_BOTTOM_LEFT;
    case SIT_GRAVITY_WEST:
      return XDG_POSITIONER_GRAVITY_RIGHT;
    case SIT_GRAVITY_CENTER:
      return XDG_POSITIONER_GRAVITY_NONE;
    case SIT_GRAVITY_EAST:
      return XDG_POSITIONER_GRAVITY_LEFT;
    case SIT_GRAVITY_SOUTH_WEST:
      return XDG_POSITIONER_GRAVITY_TOP_RIGHT;
    case SIT_GRAVITY_SOUTH:
      return XDG_POSITIONER_GRAVITY_TOP;
    case SIT_GRAVITY_SOUTH_EAST:
      return XDG_POSITIONER_GRAVITY_TOP_LEFT;
    default:
      g_assert_not_reached ();
    }
}

static enum zxdg_positioner_v6_anchor
rect_anchor_to_anchor_legacy (SitGravity rect_anchor)
{
  switch (rect_anchor)
    {
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
      return (ZXDG_POSITIONER_V6_ANCHOR_TOP |
              ZXDG_POSITIONER_V6_ANCHOR_LEFT);
    case SIT_GRAVITY_NORTH:
      return ZXDG_POSITIONER_V6_ANCHOR_TOP;
    case SIT_GRAVITY_NORTH_EAST:
      return (ZXDG_POSITIONER_V6_ANCHOR_TOP |
              ZXDG_POSITIONER_V6_ANCHOR_RIGHT);
    case SIT_GRAVITY_WEST:
      return ZXDG_POSITIONER_V6_ANCHOR_LEFT;
    case SIT_GRAVITY_CENTER:
      return ZXDG_POSITIONER_V6_ANCHOR_NONE;
    case SIT_GRAVITY_EAST:
      return ZXDG_POSITIONER_V6_ANCHOR_RIGHT;
    case SIT_GRAVITY_SOUTH_WEST:
      return (ZXDG_POSITIONER_V6_ANCHOR_BOTTOM |
              ZXDG_POSITIONER_V6_ANCHOR_LEFT);
    case SIT_GRAVITY_SOUTH:
      return ZXDG_POSITIONER_V6_ANCHOR_BOTTOM;
    case SIT_GRAVITY_SOUTH_EAST:
      return (ZXDG_POSITIONER_V6_ANCHOR_BOTTOM |
              ZXDG_POSITIONER_V6_ANCHOR_RIGHT);
    default:
      g_assert_not_reached ();
    }

  return (ZXDG_POSITIONER_V6_ANCHOR_TOP |
          ZXDG_POSITIONER_V6_ANCHOR_LEFT);
}

static enum zxdg_positioner_v6_gravity
surface_anchor_to_gravity_legacy (SitGravity rect_anchor)
{
  switch (rect_anchor)
    {
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
      return (ZXDG_POSITIONER_V6_GRAVITY_BOTTOM |
              ZXDG_POSITIONER_V6_GRAVITY_RIGHT);
    case SIT_GRAVITY_NORTH:
      return ZXDG_POSITIONER_V6_GRAVITY_BOTTOM;
    case SIT_GRAVITY_NORTH_EAST:
      return (ZXDG_POSITIONER_V6_GRAVITY_BOTTOM |
              ZXDG_POSITIONER_V6_GRAVITY_LEFT);
    case SIT_GRAVITY_WEST:
      return ZXDG_POSITIONER_V6_GRAVITY_RIGHT;
    case SIT_GRAVITY_CENTER:
      return ZXDG_POSITIONER_V6_GRAVITY_NONE;
    case SIT_GRAVITY_EAST:
      return ZXDG_POSITIONER_V6_GRAVITY_LEFT;
    case SIT_GRAVITY_SOUTH_WEST:
      return (ZXDG_POSITIONER_V6_GRAVITY_TOP |
              ZXDG_POSITIONER_V6_GRAVITY_RIGHT);
    case SIT_GRAVITY_SOUTH:
      return ZXDG_POSITIONER_V6_GRAVITY_TOP;
    case SIT_GRAVITY_SOUTH_EAST:
      return (ZXDG_POSITIONER_V6_GRAVITY_TOP |
              ZXDG_POSITIONER_V6_GRAVITY_LEFT);
    default:
      g_assert_not_reached ();
    }

  return (ZXDG_POSITIONER_V6_GRAVITY_BOTTOM |
          ZXDG_POSITIONER_V6_GRAVITY_RIGHT);
}


/* }}} */
/* {{{ SitWaylandPopup definition */

/**
 * SitWaylandPopup:
 *
 * The Wayland implementation of `SitPopup`.
 */

struct _SitWaylandPopup
{
  SitWaylandSurface parent_instance;

  struct {
    struct xdg_popup *xdg_popup;
    struct zxdg_popup_v6 *zxdg_popup_v6;
  } display_server;

  PopupState state;
  unsigned int thaw_upon_show : 1;
  SitPopupLayout *layout;
  int unconstrained_width;
  int unconstrained_height;

  struct {
    int x;
    int y;
    int width;
    int height;
    uint32_t repositioned_token;
    gboolean has_repositioned_token;
  } pending;

  struct {
    int x;
    int y;
  } next_layout;

  uint32_t reposition_token;
  uint32_t received_reposition_token;

  SitSeat *grab_input_seat;
};

typedef struct
{
  SitWaylandSurfaceClass parent_class;
} SitWaylandPopupClass;

static void sit_wayland_popup_iface_init (SitPopupInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitWaylandPopup, sit_wayland_popup, SIT_TYPE_WAYLAND_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_POPUP,
                                                sit_wayland_popup_iface_init))

/* }}} */
/* {{{ Popup implementation */

static SitSurface *
get_popup_toplevel (SitSurface *surface)
{
  if (surface->parent)
    return get_popup_toplevel (surface->parent);
  else
    return surface;
}

static void
freeze_popup_toplevel_state (SitWaylandPopup *wayland_popup)
{
  SitSurface *toplevel;

  toplevel = get_popup_toplevel (SIT_SURFACE (wayland_popup));
  sit_wayland_surface_freeze_state (toplevel);
}

static void
thaw_popup_toplevel_state (SitWaylandPopup *wayland_popup)
{
  SitSurface *toplevel;

  toplevel = get_popup_toplevel (SIT_SURFACE (wayland_popup));
  sit_wayland_surface_thaw_state (toplevel);
}

static void
sit_wayland_popup_hide_surface (SitWaylandSurface *wayland_surface)
{
  SitWaylandPopup *popup = SIT_WAYLAND_POPUP (wayland_surface);
  SitSurface *surface = SIT_SURFACE (popup);
  SitDisplay *display = sit_surface_get_display (surface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  g_clear_pointer (&popup->display_server.xdg_popup, xdg_popup_destroy);
  g_clear_pointer (&popup->display_server.zxdg_popup_v6, zxdg_popup_v6_destroy);
  display_wayland->current_popups =
      g_list_remove (display_wayland->current_popups, surface);
  display_wayland->current_grabbing_popups =
      g_list_remove (display_wayland->current_grabbing_popups, surface);

  popup->thaw_upon_show = TRUE;
  sit_surface_freeze_updates (surface);

  switch (popup->state)
    {
    case POPUP_STATE_WAITING_FOR_REPOSITIONED:
      sit_surface_thaw_updates (surface);
      G_GNUC_FALLTHROUGH;
    case POPUP_STATE_WAITING_FOR_CONFIGURE:
    case POPUP_STATE_WAITING_FOR_FRAME:
      thaw_popup_toplevel_state (popup);
      break;
    case POPUP_STATE_IDLE:
      break;
    default:
      g_assert_not_reached ();
    }

  popup->state = POPUP_STATE_IDLE;

  g_clear_pointer (&popup->layout, sit_popup_layout_unref);
}

static gboolean
is_realized_popup (SitWaylandSurface *impl)
{
  SitWaylandPopup *popup;

  if (!SIT_IS_WAYLAND_POPUP (impl))
    return FALSE;

  popup = SIT_WAYLAND_POPUP (impl);

  return (popup->display_server.xdg_popup ||
          popup->display_server.zxdg_popup_v6);
}

static void
sit_wayland_popup_handle_frame (SitWaylandSurface *surface)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (surface);

  switch (wayland_popup->state)
    {
    case POPUP_STATE_IDLE:
    case POPUP_STATE_WAITING_FOR_REPOSITIONED:
    case POPUP_STATE_WAITING_FOR_CONFIGURE:
      break;
    case POPUP_STATE_WAITING_FOR_FRAME:
      wayland_popup->state = POPUP_STATE_IDLE;
      thaw_popup_toplevel_state (wayland_popup);
      break;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
sit_wayland_popup_compute_size (SitSurface *surface)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (surface);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (surface);

  if (wayland_surface->next_layout.surface_geometry_dirty)
    {
      int x, y, width, height;

      x = wayland_popup->next_layout.x - wayland_surface->shadow_left;
      y = wayland_popup->next_layout.y - wayland_surface->shadow_top;
      width = wayland_surface->next_layout.configured_width +
              (wayland_surface->shadow_left + wayland_surface->shadow_right);
      height = wayland_surface->next_layout.configured_height +
               (wayland_surface->shadow_top + wayland_surface->shadow_bottom);

      sit_wayland_surface_move_resize (surface, x, y, width, height);

      wayland_surface->next_layout.surface_geometry_dirty = FALSE;
    }

  return FALSE;
}

static void
sit_wayland_popup_handle_configure (SitWaylandSurface *wayland_surface)
{
  SitSurface *surface = SIT_SURFACE (wayland_surface);
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (wayland_surface);
  SitRectangle parent_geometry;
  int x, y, width, height;

  if (wayland_popup->display_server.xdg_popup)
    {
      xdg_surface_ack_configure (wayland_surface->display_server.xdg_surface,
                                 wayland_surface->pending.serial);
    }
  else if (wayland_popup->display_server.zxdg_popup_v6)
    {
      zxdg_surface_v6_ack_configure (wayland_surface->display_server.zxdg_surface_v6,
                                     wayland_surface->pending.serial);
    }
  else
    g_warn_if_reached ();

  if (wayland_popup->pending.has_repositioned_token)
    {
      wayland_popup->received_reposition_token =
        wayland_popup->pending.repositioned_token;
      wayland_popup->pending.has_repositioned_token = FALSE;
    }

  switch (wayland_popup->state)
    {
    case POPUP_STATE_WAITING_FOR_REPOSITIONED:
      if (wayland_popup->received_reposition_token != wayland_popup->reposition_token)
        return;
      else
        sit_surface_thaw_updates (surface);
      G_GNUC_FALLTHROUGH;
    case POPUP_STATE_WAITING_FOR_CONFIGURE:
      wayland_popup->state = POPUP_STATE_WAITING_FOR_FRAME;
      break;
    case POPUP_STATE_IDLE:
    case POPUP_STATE_WAITING_FOR_FRAME:
      break;
    default:
      g_assert_not_reached ();
    }

  x = wayland_popup->pending.x;
  y = wayland_popup->pending.y;
  width = wayland_popup->pending.width;
  height = wayland_popup->pending.height;

  sit_wayland_surface_get_window_geometry (surface->parent, &parent_geometry);
  x += parent_geometry.x;
  y += parent_geometry.y;

  update_popup_layout_state (wayland_popup,
                             x, y,
                             width, height,
                             wayland_popup->layout);

  wayland_popup->next_layout.x = x;
  wayland_popup->next_layout.y = y;
  wayland_surface->next_layout.configured_width = width;
  wayland_surface->next_layout.configured_height = height;
  wayland_surface->next_layout.surface_geometry_dirty = TRUE;
  sit_surface_request_layout (surface);
}

static void
sit_wayland_surface_handle_configure_popup (SitWaylandPopup *wayland_popup,
                                            int32_t          x,
                                            int32_t          y,
                                            int32_t          width,
                                            int32_t          height)
{
  wayland_popup->pending.x = x;
  wayland_popup->pending.y = y;
  wayland_popup->pending.width = width;
  wayland_popup->pending.height = height;
}

static void
xdg_popup_configure (void             *data,
                     struct xdg_popup *xdg_popup,
                     int32_t           x,
                     int32_t           y,
                     int32_t           width,
                     int32_t           height)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (data);

  sit_wayland_surface_handle_configure_popup (wayland_popup, x, y, width, height);
}

static void
xdg_popup_done (void             *data,
                struct xdg_popup *xdg_popup)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (data);
  SitSurface *surface = SIT_SURFACE (wayland_popup);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), EVENTS, "done %p", surface);

  sit_surface_hide (surface);
}

static void
xdg_popup_repositioned (void             *data,
                        struct xdg_popup *xdg_popup,
                        uint32_t          token)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (data);

  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (SIT_SURFACE (wayland_popup)), EVENTS,
                     "repositioned %p", wayland_popup);

  if (wayland_popup->state != POPUP_STATE_WAITING_FOR_REPOSITIONED)
    {
      g_warning ("Unexpected xdg_popup.repositioned event, probably buggy compositor");
      return;
    }

  wayland_popup->pending.repositioned_token = token;
  wayland_popup->pending.has_repositioned_token = TRUE;
}

static const struct xdg_popup_listener xdg_popup_listener = {
  xdg_popup_configure,
  xdg_popup_done,
  xdg_popup_repositioned,
};

static void
zxdg_popup_v6_configure (void                 *data,
                         struct zxdg_popup_v6 *xdg_popup,
                         int32_t               x,
                         int32_t               y,
                         int32_t               width,
                         int32_t               height)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (data);

  sit_wayland_surface_handle_configure_popup (wayland_popup, x, y, width, height);
}

static void
zxdg_popup_v6_done (void                 *data,
                    struct zxdg_popup_v6 *xdg_popup)
{
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (data);
  SitSurface *surface = SIT_SURFACE (wayland_popup);

  SIT_DISPLAY_NOTE (EVENTS, "done %p", surface);

  sit_surface_hide (surface);
}

static const struct zxdg_popup_v6_listener zxdg_popup_v6_listener = {
  zxdg_popup_v6_configure,
  zxdg_popup_v6_done,
};

static void
calculate_popup_rect (SitWaylandPopup *wayland_popup,
                      SitPopupLayout  *layout,
                      SitRectangle    *out_rect)
{
  int width, height;
  SitRectangle anchor_rect;
  int dx, dy;
  int shadow_left, shadow_right, shadow_top, shadow_bottom;
  int x = 0, y = 0;

  sit_popup_layout_get_shadow_width (layout,
                                     &shadow_left,
                                     &shadow_right,
                                     &shadow_top,
                                     &shadow_bottom);

  width = (wayland_popup->unconstrained_width - (shadow_left + shadow_right));
  height = (wayland_popup->unconstrained_height - (shadow_top + shadow_bottom));

  anchor_rect = *sit_popup_layout_get_anchor_rect (layout);
  sit_popup_layout_get_offset (layout, &dx, &dy);
  anchor_rect.x += dx;
  anchor_rect.y += dy;

  switch (sit_popup_layout_get_rect_anchor (layout))
    {
    default:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
      x = anchor_rect.x;
      y = anchor_rect.y;
      break;
    case SIT_GRAVITY_NORTH:
      x = anchor_rect.x + (anchor_rect.width / 2);
      y = anchor_rect.y;
      break;
    case SIT_GRAVITY_NORTH_EAST:
      x = anchor_rect.x + anchor_rect.width;
      y = anchor_rect.y;
      break;
    case SIT_GRAVITY_WEST:
      x = anchor_rect.x;
      y = anchor_rect.y + (anchor_rect.height / 2);
      break;
    case SIT_GRAVITY_CENTER:
      x = anchor_rect.x + (anchor_rect.width / 2);
      y = anchor_rect.y + (anchor_rect.height / 2);
      break;
    case SIT_GRAVITY_EAST:
      x = anchor_rect.x + anchor_rect.width;
      y = anchor_rect.y + (anchor_rect.height / 2);
      break;
    case SIT_GRAVITY_SOUTH_WEST:
      x = anchor_rect.x;
      y = anchor_rect.y + anchor_rect.height;
      break;
    case SIT_GRAVITY_SOUTH:
      x = anchor_rect.x + (anchor_rect.width / 2);
      y = anchor_rect.y + anchor_rect.height;
      break;
    case SIT_GRAVITY_SOUTH_EAST:
      x = anchor_rect.x + anchor_rect.width;
      y = anchor_rect.y + anchor_rect.height;
      break;
    }

  switch (sit_popup_layout_get_surface_anchor (layout))
    {
    default:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
      break;
    case SIT_GRAVITY_NORTH:
      x -= width / 2;
      break;
    case SIT_GRAVITY_NORTH_EAST:
      x -= width;
      break;
    case SIT_GRAVITY_WEST:
      y -= height / 2;
      break;
    case SIT_GRAVITY_CENTER:
      x -= width / 2;
      y -= height / 2;
      break;
    case SIT_GRAVITY_EAST:
      x -= width;
      y -= height / 2;
      break;
    case SIT_GRAVITY_SOUTH_WEST:
      y -= height;
      break;
    case SIT_GRAVITY_SOUTH:
      x -= width / 2;
      y -= height;
      break;
    case SIT_GRAVITY_SOUTH_EAST:
      x -= width;
      y -= height;
      break;
    }

  *out_rect = (SitRectangle) {
    .x = x,
    .y = y,
    .width = width,
    .height = height
  };
}

static void
update_popup_layout_state (SitWaylandPopup *wayland_popup,
                           int              x,
                           int              y,
                           int              width,
                           int              height,
                           SitPopupLayout  *layout)
{
  SitRectangle best_rect;
  SitRectangle flipped_rect;
  SitGravity rect_anchor;
  SitGravity surface_anchor;
  SitAnchorHints anchor_hints;

  rect_anchor = sit_popup_layout_get_rect_anchor (layout);
  surface_anchor = sit_popup_layout_get_surface_anchor (layout);
  anchor_hints = sit_popup_layout_get_anchor_hints (layout);

  calculate_popup_rect (wayland_popup, layout, &best_rect);

  flipped_rect = best_rect;

  if (x != best_rect.x &&
      anchor_hints & SIT_ANCHOR_FLIP_X)
    {
      SitRectangle flipped_x_rect;
      SitGravity flipped_rect_anchor;
      SitGravity flipped_surface_anchor;
      SitPopupLayout *flipped_layout;

      flipped_rect_anchor = sit_gravity_flip_horizontally (rect_anchor);
      flipped_surface_anchor = sit_gravity_flip_horizontally (surface_anchor);
      flipped_layout = sit_popup_layout_copy (layout);
      sit_popup_layout_set_rect_anchor (flipped_layout,
                                        flipped_rect_anchor);
      sit_popup_layout_set_surface_anchor (flipped_layout,
                                           flipped_surface_anchor);
      calculate_popup_rect (wayland_popup,
                            flipped_layout,
                            &flipped_x_rect);
      sit_popup_layout_unref (flipped_layout);

      if (flipped_x_rect.x == x)
        flipped_rect.x = x;
    }
  if (y != best_rect.y &&
      anchor_hints & SIT_ANCHOR_FLIP_Y)
    {
      SitRectangle flipped_y_rect;
      SitGravity flipped_rect_anchor;
      SitGravity flipped_surface_anchor;
      SitPopupLayout *flipped_layout;

      flipped_rect_anchor = sit_gravity_flip_vertically (rect_anchor);
      flipped_surface_anchor = sit_gravity_flip_vertically (surface_anchor);
      flipped_layout = sit_popup_layout_copy (layout);
      sit_popup_layout_set_rect_anchor (flipped_layout,
                                        flipped_rect_anchor);
      sit_popup_layout_set_surface_anchor (flipped_layout,
                                           flipped_surface_anchor);
      calculate_popup_rect (wayland_popup,
                            flipped_layout,
                            &flipped_y_rect);
      sit_popup_layout_unref (flipped_layout);

      if (flipped_y_rect.y == y)
        flipped_rect.y = y;
    }

  if (flipped_rect.x != best_rect.x)
    {
      rect_anchor = sit_gravity_flip_horizontally (rect_anchor);
      surface_anchor = sit_gravity_flip_horizontally (surface_anchor);
    }
  if (flipped_rect.y != best_rect.y)
    {
      rect_anchor = sit_gravity_flip_vertically (rect_anchor);
      surface_anchor = sit_gravity_flip_vertically (surface_anchor);
    }

  SIT_SURFACE (wayland_popup)->popup.rect_anchor = rect_anchor;
  SIT_SURFACE (wayland_popup)->popup.surface_anchor = surface_anchor;
}

static gpointer
create_dynamic_positioner (SitWaylandPopup *wayland_popup,
                           int              width,
                           int              height,
                           SitPopupLayout  *layout,
                           gboolean         ack_parent_configure)
{
  SitSurface *surface = SIT_SURFACE (wayland_popup);
  SitSurface *parent = surface->parent;
  SitWaylandSurface *parent_impl = SIT_WAYLAND_SURFACE (parent);
  SitWaylandDisplay *display =
    SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitRectangle geometry;
  uint32_t constraint_adjustment = ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_NONE;
  SitRectangle anchor_rect;
  int rect_anchor_dx;
  int rect_anchor_dy;
  SitGravity rect_anchor;
  SitGravity surface_anchor;
  SitAnchorHints anchor_hints;
  SitRectangle parent_geometry;
  int shadow_left;
  int shadow_right;
  int shadow_top;
  int shadow_bottom;

  sit_popup_layout_get_shadow_width (layout,
                                     &shadow_left,
                                     &shadow_right,
                                     &shadow_top,
                                     &shadow_bottom);
  geometry = (SitRectangle) {
    .x = shadow_left,
    .y = shadow_top,
    .width = width - (shadow_left + shadow_right),
    .height = height - (shadow_top + shadow_bottom),
  };

  sit_wayland_surface_get_window_geometry (surface->parent, &parent_geometry);

  anchor_rect = *sit_popup_layout_get_anchor_rect (layout);

  /* Wayland protocol requires that the anchor rect is specified
   * wrt. to the parent geometry, and that it is non-empty and
   * contained in the parent geometry.
   */
  if (!sit_rectangle_intersect (&parent_geometry, &anchor_rect, &anchor_rect))
    {
      anchor_rect.x = 0;
      anchor_rect.y = 0;
      anchor_rect.width = 1;
      anchor_rect.height = 1;
    }
  else
    {
      anchor_rect.x -= parent_geometry.x;
      anchor_rect.y -= parent_geometry.y;
    }

  sit_popup_layout_get_offset (layout, &rect_anchor_dx, &rect_anchor_dy);

  rect_anchor = sit_popup_layout_get_rect_anchor (layout);
  surface_anchor = sit_popup_layout_get_surface_anchor (layout);

  anchor_hints = sit_popup_layout_get_anchor_hints (layout);

  switch (display->shell_variant)
    {
    case SIT_WAYLAND_SHELL_VARIANT_XDG_SHELL:
      {
        struct xdg_positioner *positioner;
        enum xdg_positioner_anchor anchor;
        enum xdg_positioner_gravity gravity;

        positioner = xdg_wm_base_create_positioner (display->xdg_wm_base);

        xdg_positioner_set_size (positioner, geometry.width, geometry.height);
        xdg_positioner_set_anchor_rect (positioner,
                                        anchor_rect.x,
                                        anchor_rect.y,
                                        anchor_rect.width,
                                        anchor_rect.height);
        xdg_positioner_set_offset (positioner, rect_anchor_dx, rect_anchor_dy);

        anchor = rect_anchor_to_anchor (rect_anchor);
        xdg_positioner_set_anchor (positioner, anchor);

        gravity = surface_anchor_to_gravity (surface_anchor);
        xdg_positioner_set_gravity (positioner, gravity);

        if (anchor_hints & SIT_ANCHOR_FLIP_X)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_FLIP_X;
        if (anchor_hints & SIT_ANCHOR_FLIP_Y)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_FLIP_Y;
        if (anchor_hints & SIT_ANCHOR_SLIDE_X)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_X;
        if (anchor_hints & SIT_ANCHOR_SLIDE_Y)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_Y;
        if (anchor_hints & SIT_ANCHOR_RESIZE_X)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_RESIZE_X;
        if (anchor_hints & SIT_ANCHOR_RESIZE_Y)
          constraint_adjustment |= XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_RESIZE_Y;
        xdg_positioner_set_constraint_adjustment (positioner,
                                                  constraint_adjustment);

        if (xdg_positioner_get_version (positioner) >=
            XDG_POSITIONER_SET_REACTIVE_SINCE_VERSION)
          xdg_positioner_set_reactive (positioner);

        if (ack_parent_configure &&
            xdg_positioner_get_version (positioner) >=
            XDG_POSITIONER_SET_PARENT_CONFIGURE_SINCE_VERSION)
          {
            xdg_positioner_set_parent_size (positioner,
                                            parent_geometry.width,
                                            parent_geometry.height);
            xdg_positioner_set_parent_configure (positioner,
                                                 parent_impl->last_configure_serial);
          }

        return positioner;
      }
    case SIT_WAYLAND_SHELL_VARIANT_ZXDG_SHELL_V6:
      {
        struct zxdg_positioner_v6 *positioner;
        enum zxdg_positioner_v6_anchor anchor;
        enum zxdg_positioner_v6_gravity gravity;

        positioner = zxdg_shell_v6_create_positioner (display->zxdg_shell_v6);

        zxdg_positioner_v6_set_size (positioner, geometry.width, geometry.height);
        zxdg_positioner_v6_set_anchor_rect (positioner,
                                            anchor_rect.x,
                                            anchor_rect.y,
                                            anchor_rect.width,
                                            anchor_rect.height);
        zxdg_positioner_v6_set_offset (positioner,
                                       rect_anchor_dx,
                                       rect_anchor_dy);

        anchor = rect_anchor_to_anchor_legacy (rect_anchor);
        zxdg_positioner_v6_set_anchor (positioner, anchor);

        gravity = surface_anchor_to_gravity_legacy (surface_anchor);
        zxdg_positioner_v6_set_gravity (positioner, gravity);

        if (anchor_hints & SIT_ANCHOR_FLIP_X)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_FLIP_X;
        if (anchor_hints & SIT_ANCHOR_FLIP_Y)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_FLIP_Y;
        if (anchor_hints & SIT_ANCHOR_SLIDE_X)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_SLIDE_X;
        if (anchor_hints & SIT_ANCHOR_SLIDE_Y)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_SLIDE_Y;
        if (anchor_hints & SIT_ANCHOR_RESIZE_X)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_RESIZE_X;
        if (anchor_hints & SIT_ANCHOR_RESIZE_Y)
          constraint_adjustment |= ZXDG_POSITIONER_V6_CONSTRAINT_ADJUSTMENT_RESIZE_Y;
        zxdg_positioner_v6_set_constraint_adjustment (positioner,
                                                      constraint_adjustment);

        return positioner;
      }
    default:
      g_assert_not_reached ();
    }

  g_assert_not_reached ();
}

static gboolean
can_map_grabbing_popup (SitSurface *surface,
                        SitSurface *parent)
{
  SitDisplay *display = sit_surface_get_display (surface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  SitSurface *top_most_popup;

  if (!display_wayland->current_grabbing_popups)
    return TRUE;

  top_most_popup = g_list_first (display_wayland->current_grabbing_popups)->data;
  return top_most_popup == parent;
}

static void
xdg_popup_create_resources (gpointer unused,
                            SitWaylandPopup *wayland_popup,
                            SitWaylandSurface *parent_impl,
                            gpointer positioner)
{
  struct zwlr_layer_surface_v1 *parent_layer = NULL;

  if (SIT_IS_WAYLAND_TOPLEVEL (parent_impl))
    parent_layer = sit_wayland_toplevel_get_layer_surface (SIT_TOPLEVEL (parent_impl));

  wayland_popup->display_server.xdg_popup =
    xdg_surface_get_popup (SIT_WAYLAND_SURFACE (wayland_popup)->display_server.xdg_surface,
                           parent_layer ? NULL : parent_impl->display_server.xdg_surface,
                           positioner);
  if (parent_layer)
    zwlr_layer_surface_v1_get_popup (parent_layer, wayland_popup->display_server.xdg_popup);
  xdg_popup_add_listener (wayland_popup->display_server.xdg_popup,
                          &xdg_popup_listener,
                          wayland_popup);
  xdg_positioner_destroy (positioner);
}

static void
zxdg_popup_v6_create_resources (gpointer unused,
                                SitWaylandPopup *wayland_popup,
                                SitWaylandSurface *parent_impl,
                                gpointer positioner)
{
  wayland_popup->display_server.zxdg_popup_v6 =
    zxdg_surface_v6_get_popup (SIT_WAYLAND_SURFACE (wayland_popup)->display_server.zxdg_surface_v6,
                               parent_impl->display_server.zxdg_surface_v6,
                               positioner);
  zxdg_popup_v6_add_listener (wayland_popup->display_server.zxdg_popup_v6,
                              &zxdg_popup_v6_listener,
                              wayland_popup);
  zxdg_positioner_v6_destroy (positioner);
}

static gboolean
sit_wayland_surface_create_xdg_popup (SitWaylandPopup *wayland_popup,
                                      SitSurface      *parent,
                                      SitWaylandSeat  *grab_input_seat,
                                      int              width,
                                      int              height,
                                      SitPopupLayout  *layout)
{
  SitSurface *surface = SIT_SURFACE (wayland_popup);
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (surface));
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitWaylandSurface *parent_impl = SIT_WAYLAND_SURFACE (parent);
  gpointer positioner;

  if (!impl->display_server.wl_surface)
    return FALSE;

  if (!is_realized_shell_surface (parent_impl) &&
      !(SIT_IS_WAYLAND_TOPLEVEL (parent) &&
        sit_wayland_toplevel_get_layer_surface (SIT_TOPLEVEL (parent))))
    return FALSE;

  if (is_realized_popup (impl))
    {
      g_warning ("Can't map popup, already mapped");
      return FALSE;
    }

  if (grab_input_seat &&
      !can_map_grabbing_popup (surface, parent))
    {
      g_warning ("Tried to map a grabbing popup with a non-top most parent");
      return FALSE;
    }

  sit_surface_freeze_updates (surface);

  positioner = create_dynamic_positioner (wayland_popup, width, height, layout, FALSE);
  sit_wayland_surface_create_xdg_surface_resources (surface);

  XDG_SHELL_CALL (xdg_popup, create_resources, wayland_popup, wayland_popup, parent_impl, positioner);

  wayland_popup->received_reposition_token = 0;
  wayland_popup->reposition_token = 0;

  sit_popup_layout_get_shadow_width (layout,
                                     &impl->shadow_left,
                                     &impl->shadow_right,
                                     &impl->shadow_top,
                                     &impl->shadow_bottom);

  if (grab_input_seat)
    {
      struct wl_seat *seat;
      uint32_t serial;

      seat = sit_wayland_seat_get_wl_seat (SIT_SEAT (grab_input_seat));
      serial = _sit_wayland_seat_get_last_implicit_grab_serial (grab_input_seat, NULL);

      XDG_SHELL_CALL (xdg_popup, grab, wayland_popup, seat, serial);
    }

  sit_profiler_add_mark (SIT_PROFILER_CURRENT_TIME, 0, "Wayland surface commit", NULL);
  wl_surface_commit (impl->display_server.wl_surface);

  if (SIT_IS_POPUP (surface))
    {
      g_assert (wayland_popup->state == POPUP_STATE_IDLE);
      wayland_popup->state = POPUP_STATE_WAITING_FOR_CONFIGURE;
      freeze_popup_toplevel_state (wayland_popup);
    }

  display->current_popups = g_list_append (display->current_popups, surface);
  if (grab_input_seat)
    {
      display->current_grabbing_popups =
        g_list_prepend (display->current_grabbing_popups, surface);
    }

  return TRUE;
}


#define LAST_PROP 1

static void
sit_wayland_popup_init (SitWaylandPopup *popup)
{
}

static void
sit_wayland_popup_constructed (GObject *object)
{
  SitWaylandPopup *self = SIT_WAYLAND_POPUP (object);
  SitSurface *surface = SIT_SURFACE (self);

  sit_surface_set_frame_clock (surface, sit_surface_get_frame_clock (sit_popup_get_parent (SIT_POPUP (self))));

  G_OBJECT_CLASS (sit_wayland_popup_parent_class)->constructed (object);
}

static void
sit_wayland_popup_get_property (GObject    *object,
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
sit_wayland_popup_set_property (GObject      *object,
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
sit_wayland_popup_class_init (SitWaylandPopupClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitSurfaceClass *surface_class = SIT_SURFACE_CLASS (class);
  SitWaylandSurfaceClass *wayland_surface_class = SIT_WAYLAND_SURFACE_CLASS (class);

  object_class->constructed = sit_wayland_popup_constructed;
  object_class->get_property = sit_wayland_popup_get_property;
  object_class->set_property = sit_wayland_popup_set_property;

  surface_class->compute_size = sit_wayland_popup_compute_size;

  wayland_surface_class->handle_configure = sit_wayland_popup_handle_configure;
  wayland_surface_class->handle_frame = sit_wayland_popup_handle_frame;
  wayland_surface_class->hide_surface = sit_wayland_popup_hide_surface;

  sit_popup_install_properties (object_class, 1);
}

static gboolean
is_fallback_relayout_possible (SitWaylandPopup *wayland_popup)
{
  GList *l;

  for (l = SIT_SURFACE (wayland_popup)->children; l; l = l->next)
    {
      SitSurface *child = l->data;

      if (SIT_WAYLAND_SURFACE (child)->mapped)
        return FALSE;
    }

  return TRUE;
}

static gboolean sit_wayland_surface_present_popup (SitWaylandPopup *wayland_popup,
                                                   int              width,
                                                   int              height,
                                                   SitPopupLayout  *layout);

static void
queue_relayout_fallback (SitWaylandPopup *wayland_popup,
                         SitPopupLayout  *layout)
{
  if (!is_fallback_relayout_possible (wayland_popup))
    return;

  sit_wayland_surface_hide_surface (SIT_SURFACE (wayland_popup));
  sit_wayland_surface_present_popup (wayland_popup,
                                     wayland_popup->unconstrained_width,
                                     wayland_popup->unconstrained_height,
                                     layout);
}

static void
do_queue_relayout (SitWaylandPopup *wayland_popup,
                   int              width,
                   int              height,
                   SitPopupLayout  *layout)
{
  struct xdg_positioner *positioner;

  g_assert (is_realized_popup (SIT_WAYLAND_SURFACE (wayland_popup)));
  g_assert (wayland_popup->state == POPUP_STATE_IDLE ||
            wayland_popup->state == POPUP_STATE_WAITING_FOR_FRAME);

  g_clear_pointer (&wayland_popup->layout, sit_popup_layout_unref);
  wayland_popup->layout = sit_popup_layout_copy (layout);
  wayland_popup->unconstrained_width = width;
  wayland_popup->unconstrained_height = height;

  if (!wayland_popup->display_server.xdg_popup ||
      xdg_popup_get_version (wayland_popup->display_server.xdg_popup) <
      XDG_POPUP_REPOSITION_SINCE_VERSION)
    {
      g_warning_once ("Compositor doesn't support moving popups, "
                      "relying on remapping");
      queue_relayout_fallback (wayland_popup, layout);

      return;
    }

  positioner = create_dynamic_positioner (wayland_popup,
                                          width, height, layout,
                                          TRUE);
  xdg_popup_reposition (wayland_popup->display_server.xdg_popup,
                        positioner,
                        ++wayland_popup->reposition_token);
  xdg_positioner_destroy (positioner);

  sit_surface_freeze_updates (SIT_SURFACE (wayland_popup));

  switch (wayland_popup->state)
    {
    case POPUP_STATE_IDLE:
      freeze_popup_toplevel_state (wayland_popup);
      break;
    case POPUP_STATE_WAITING_FOR_FRAME:
      break;
    case POPUP_STATE_WAITING_FOR_CONFIGURE:
    case POPUP_STATE_WAITING_FOR_REPOSITIONED:
    default:
      g_assert_not_reached ();
    }

  wayland_popup->state = POPUP_STATE_WAITING_FOR_REPOSITIONED;
}

static gboolean
is_relayout_finished (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (!impl->initial_configure_received)
    return FALSE;

  if (SIT_IS_WAYLAND_POPUP (surface))
    {
      SitWaylandPopup *popup = SIT_WAYLAND_POPUP (surface);
      if (popup->reposition_token != popup->received_reposition_token)
        return FALSE;
    }

  return TRUE;
}

static SitWaylandSeat *
find_grab_input_seat (SitSurface *surface,
                      SitSurface *parent)
{
  SitWaylandPopup *popup = SIT_WAYLAND_POPUP (surface);
  SitWaylandPopup *tmp_popup;

  /* Use the device that was used for the grab as the device for
   * the popup surface setup - so this relies on SIT taking the
   * grab before showing the popup surface.
   */
  if (popup->grab_input_seat)
    return SIT_WAYLAND_SEAT (popup->grab_input_seat);

  while (parent)
    {
      if (!SIT_IS_WAYLAND_POPUP (parent))
        break;

      tmp_popup = SIT_WAYLAND_POPUP (parent);

      if (tmp_popup->grab_input_seat)
        return SIT_WAYLAND_SEAT (tmp_popup->grab_input_seat);

      parent = parent->parent;
    }

  return NULL;
}

static void
sit_wayland_surface_map_popup (SitWaylandPopup *wayland_popup,
                               int              width,
                               int              height,
                               SitPopupLayout  *layout)
{
  SitSurface *surface = SIT_SURFACE (wayland_popup);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_popup);
  SitSurface *parent;
  SitWaylandSeat *grab_input_seat;

  parent = surface->parent;
  if (!parent)
    {
      g_warning ("Couldn't map as surface %p as popup because it doesn't have a parent",
                 surface);
      return;
    }

  if (surface->autohide)
    grab_input_seat = find_grab_input_seat (surface, parent);
  else
    grab_input_seat = NULL;

  if (!sit_wayland_surface_create_xdg_popup (wayland_popup,
                                             parent,
                                             grab_input_seat,
                                             width, height,
                                             layout))
    return;

  wayland_popup->layout = sit_popup_layout_copy (layout);
  wayland_popup->unconstrained_width = width;
  wayland_popup->unconstrained_height = height;
  wayland_surface->mapped = TRUE;
}

static void
show_popup (SitWaylandPopup *wayland_popup,
            int              width,
            int              height,
            SitPopupLayout  *layout)
{
  if (wayland_popup->thaw_upon_show)
    {
      wayland_popup->thaw_upon_show = FALSE;
      sit_surface_thaw_updates (SIT_SURFACE (wayland_popup));
    }

  sit_wayland_surface_map_popup (wayland_popup, width, height, layout);
}

typedef struct
{
  int width;
  int height;
  SitPopupLayout *layout;
} GrabPrepareData;

static void
show_grabbing_popup (SitSeat    *seat,
                     SitSurface *surface,
                     gpointer    user_data)
{
  GrabPrepareData *data = user_data;

  g_return_if_fail (SIT_IS_WAYLAND_POPUP (surface));
  SitWaylandPopup *wayland_popup = SIT_WAYLAND_POPUP (surface);

  show_popup (wayland_popup, data->width, data->height, data->layout);
}

static void
reposition_popup (SitWaylandPopup *wayland_popup,
                  int              width,
                  int              height,
                  SitPopupLayout  *layout)
{
  switch (wayland_popup->state)
    {
    case POPUP_STATE_IDLE:
    case POPUP_STATE_WAITING_FOR_FRAME:
      do_queue_relayout (wayland_popup, width, height, layout);
      break;
    case POPUP_STATE_WAITING_FOR_REPOSITIONED:
    case POPUP_STATE_WAITING_FOR_CONFIGURE:
      g_warn_if_reached ();
      break;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
sit_wayland_surface_present_popup (SitWaylandPopup *wayland_popup,
                                   int              width,
                                   int              height,
                                   SitPopupLayout  *layout)
{
  SitSurface *surface = SIT_SURFACE (wayland_popup);
  SitWaylandSurface *wayland_surface = SIT_WAYLAND_SURFACE (wayland_popup);

  if (!wayland_surface->mapped)
    {
      if (surface->autohide)
        {
          SitSeat *seat;

          seat = sit_display_get_default_seat (surface->display);
          if (seat)
            {
              GrabPrepareData data;
              SitGrabStatus result;

              data = (GrabPrepareData) {
                .width = width,
                .height = height,
                .layout = layout,
              };

              result = sit_seat_grab (seat,
                                      surface,
                                      SIT_SEAT_CAPABILITY_ALL,
                                      TRUE,
                                      NULL, NULL,
                                      show_grabbing_popup, &data);
              if (result != SIT_GRAB_SUCCESS)
                {
                  const char *grab_status[] = {
                    "success", "already grabbed", "invalid time",
                    "not viewable", "frozen", "failed"
                  };
                  g_warning ("Grab failed: %s", grab_status[result]);
                }
            }
        }
      else
        {
          show_popup (wayland_popup, width, height, layout);
        }
    }
  else
    {
      if (wayland_popup->unconstrained_width == width &&
          wayland_popup->unconstrained_height == height &&
          sit_popup_layout_equal (wayland_popup->layout, layout))
        return TRUE;

      reposition_popup (wayland_popup, width, height, layout);
    }

  while (wayland_popup->display_server.xdg_popup && !is_relayout_finished (surface))
    {
      sit_wayland_display_dispatch_queue (surface->display,
                                          wayland_surface->event_queue);
    }

  if (wayland_popup->display_server.xdg_popup)
    {
      sit_surface_invalidate_rect (surface, NULL);
      return TRUE;
    }
  else
    {
      return FALSE;
    }
}

static gboolean
sit_wayland_popup_present (SitPopup       *popup,
                           int             width,
                           int             height,
                           SitPopupLayout *layout)
{
  return sit_wayland_surface_present_popup (SIT_WAYLAND_POPUP (popup), width, height, layout);
}

static SitGravity
sit_wayland_popup_get_surface_anchor (SitPopup *popup)
{
  return SIT_SURFACE (popup)->popup.surface_anchor;
}

static SitGravity
sit_wayland_popup_get_rect_anchor (SitPopup *popup)
{
  return SIT_SURFACE (popup)->popup.rect_anchor;
}

static int
sit_wayland_popup_get_position_x (SitPopup *popup)
{
  return SIT_SURFACE (popup)->x;
}

static int
sit_wayland_popup_get_position_y (SitPopup *popup)
{
  return SIT_SURFACE (popup)->y;
}

static void
sit_wayland_popup_iface_init (SitPopupInterface *iface)
{
  iface->present = sit_wayland_popup_present;
  iface->get_surface_anchor = sit_wayland_popup_get_surface_anchor;
  iface->get_rect_anchor = sit_wayland_popup_get_rect_anchor;
  iface->get_position_x = sit_wayland_popup_get_position_x;
  iface->get_position_y = sit_wayland_popup_get_position_y;
}

/* }}} */
/* {{{ Private Popup API */

void
_sit_wayland_surface_set_grab_seat (SitSurface *surface,
                                    SitSeat    *seat)
{
  SitWaylandPopup *popup;

  g_return_if_fail (surface != NULL);

  popup = SIT_WAYLAND_POPUP (surface);
  popup->grab_input_seat = seat;
}

/* }}} */
/* vim:set foldmethod=marker: */
