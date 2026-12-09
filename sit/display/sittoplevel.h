/*
 * Copyright © 2020 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined(__SIT_DISPLAY_H_INSIDE__) && !defined(SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitseat.h>
#include <sit/display/sitsurface.h>
#include <sit/display/sittoplevellayout.h>

G_BEGIN_DECLS

/**
 * SitSurfaceEdge:
 * @SIT_SURFACE_EDGE_NORTH_WEST: the top left corner.
 * @SIT_SURFACE_EDGE_NORTH: the top edge.
 * @SIT_SURFACE_EDGE_NORTH_EAST: the top right corner.
 * @SIT_SURFACE_EDGE_WEST: the left edge.
 * @SIT_SURFACE_EDGE_EAST: the right edge.
 * @SIT_SURFACE_EDGE_SOUTH_WEST: the lower left corner.
 * @SIT_SURFACE_EDGE_SOUTH: the lower edge.
 * @SIT_SURFACE_EDGE_SOUTH_EAST: the lower right corner.
 *
 * Determines a surface edge or corner.
 */
typedef enum
{
  SIT_SURFACE_EDGE_NORTH_WEST,
  SIT_SURFACE_EDGE_NORTH,
  SIT_SURFACE_EDGE_NORTH_EAST,
  SIT_SURFACE_EDGE_WEST,
  SIT_SURFACE_EDGE_EAST,
  SIT_SURFACE_EDGE_SOUTH_WEST,
  SIT_SURFACE_EDGE_SOUTH,
  SIT_SURFACE_EDGE_SOUTH_EAST
} SitSurfaceEdge;

/**
 * SitFullscreenMode:
 * @SIT_FULLSCREEN_ON_CURRENT_MONITOR: Fullscreen on current monitor only.
 * @SIT_FULLSCREEN_ON_ALL_MONITORS: Span across all monitors when fullscreen.
 *
 * Indicates which monitor a surface should span over when in fullscreen mode.
 */
typedef enum
{ /*< prefix=SIT_FULLSCREEN >*/
  SIT_FULLSCREEN_ON_CURRENT_MONITOR,
  SIT_FULLSCREEN_ON_ALL_MONITORS
} SitFullscreenMode;

/**
 * SitToplevelState:
 * @SIT_TOPLEVEL_STATE_MINIMIZED: the surface is minimized
 * @SIT_TOPLEVEL_STATE_MAXIMIZED: the surface is maximized
 * @SIT_TOPLEVEL_STATE_STICKY: the surface is sticky
 * @SIT_TOPLEVEL_STATE_FULLSCREEN: the surface is maximized without decorations
 * @SIT_TOPLEVEL_STATE_ABOVE: the surface is kept above other surfaces
 * @SIT_TOPLEVEL_STATE_BELOW: the surface is kept below other surfaces
 * @SIT_TOPLEVEL_STATE_FOCUSED: the surface is presented as focused (with active decorations)
 * @SIT_TOPLEVEL_STATE_TILED: the surface is in a tiled state
 * @SIT_TOPLEVEL_STATE_TOP_TILED: whether the top edge is tiled
 * @SIT_TOPLEVEL_STATE_TOP_RESIZABLE: whether the top edge is resizable
 * @SIT_TOPLEVEL_STATE_RIGHT_TILED: whether the right edge is tiled
 * @SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE: whether the right edge is resizable
 * @SIT_TOPLEVEL_STATE_BOTTOM_TILED: whether the bottom edge is tiled
 * @SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE: whether the bottom edge is resizable
 * @SIT_TOPLEVEL_STATE_LEFT_TILED: whether the left edge is tiled
 * @SIT_TOPLEVEL_STATE_LEFT_RESIZABLE: whether the left edge is resizable
 *
 * Specifies the state of a toplevel surface.
 *
 * On platforms that support information about individual edges, the
 * %SIT_TOPLEVEL_STATE_TILED state will be set whenever any of the individual
 * tiled states is set. On platforms that lack that support, the tiled state
 * will give an indication of tiledness without any of the per-edge states
 * being set.
 */

/**
 * SIT_TOPLEVEL_STATE_SUSPENDED:
 *
 * The surface is not visible to the user.
 *
 * Since: 4.12
 */
typedef enum
{
  SIT_TOPLEVEL_STATE_MINIMIZED        = 1 << 0,
  SIT_TOPLEVEL_STATE_MAXIMIZED        = 1 << 1,
  SIT_TOPLEVEL_STATE_STICKY           = 1 << 2,
  SIT_TOPLEVEL_STATE_FULLSCREEN       = 1 << 3,
  SIT_TOPLEVEL_STATE_ABOVE            = 1 << 4,
  SIT_TOPLEVEL_STATE_BELOW            = 1 << 5,
  SIT_TOPLEVEL_STATE_FOCUSED          = 1 << 6,
  SIT_TOPLEVEL_STATE_TILED            = 1 << 7,
  SIT_TOPLEVEL_STATE_TOP_TILED        = 1 << 8,
  SIT_TOPLEVEL_STATE_TOP_RESIZABLE    = 1 << 9,
  SIT_TOPLEVEL_STATE_RIGHT_TILED      = 1 << 10,
  SIT_TOPLEVEL_STATE_RIGHT_RESIZABLE  = 1 << 11,
  SIT_TOPLEVEL_STATE_BOTTOM_TILED     = 1 << 12,
  SIT_TOPLEVEL_STATE_BOTTOM_RESIZABLE = 1 << 13,
  SIT_TOPLEVEL_STATE_LEFT_TILED       = 1 << 14,
  SIT_TOPLEVEL_STATE_LEFT_RESIZABLE   = 1 << 15,
  SIT_TOPLEVEL_STATE_SUSPENDED        = 1 << 16
} SitToplevelState;

/**
 * SitTitlebarGesture:
 * @SIT_TITLEBAR_GESTURE_DOUBLE_CLICK: double click gesture
 * @SIT_TITLEBAR_GESTURE_RIGHT_CLICK: right click gesture
 * @SIT_TITLEBAR_GESTURE_MIDDLE_CLICK: middle click gesture
 *
 * The kind of title bar gesture to emit with
 * [method@Sit.Toplevel.titlebar_gesture].
 *
 * Since: 4.4
 */
typedef enum
{
  SIT_TITLEBAR_GESTURE_DOUBLE_CLICK   = 1,
  SIT_TITLEBAR_GESTURE_RIGHT_CLICK    = 2,
  SIT_TITLEBAR_GESTURE_MIDDLE_CLICK   = 3
} SitTitlebarGesture;


#define SIT_TYPE_TOPLEVEL (sit_toplevel_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitToplevel, sit_toplevel, SIT, TOPLEVEL, GObject)

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_present            (SitToplevel       *toplevel,
                                                 SitToplevelLayout *layout);

SIT_AVAILABLE_IN_ALL
gboolean        sit_toplevel_minimize           (SitToplevel       *toplevel);

SIT_AVAILABLE_IN_ALL
gboolean        sit_toplevel_lower              (SitToplevel       *toplevel);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_focus              (SitToplevel       *toplevel,
                                                 guint32            timestamp);

SIT_AVAILABLE_IN_ALL
SitToplevelState sit_toplevel_get_state          (SitToplevel       *toplevel);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_set_title          (SitToplevel       *toplevel,
                                                 const char        *title);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_set_startup_id     (SitToplevel       *toplevel,
                                                 const char        *startup_id);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_set_transient_for  (SitToplevel       *toplevel,
                                                 SitSurface        *parent);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_set_modal          (SitToplevel       *toplevel,
                                                 gboolean           modal);

SIT_AVAILABLE_IN_ALL
void            sit_toplevel_set_icon_list      (SitToplevel       *toplevel,
                                                 GList             *surfaces);

SIT_AVAILABLE_IN_ALL
gboolean        sit_toplevel_show_window_menu   (SitToplevel       *toplevel,
                                                 SitEvent          *event);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_set_decorated         (SitToplevel      *toplevel,
                                                  gboolean          decorated);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_set_deletable         (SitToplevel      *toplevel,
                                                  gboolean          deletable);
SIT_AVAILABLE_IN_ALL
gboolean      sit_toplevel_supports_edge_constraints (SitToplevel *toplevel);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_inhibit_system_shortcuts  (SitToplevel *toplevel,
                                                      SitEvent    *event);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_restore_system_shortcuts  (SitToplevel *toplevel);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_begin_resize              (SitToplevel    *toplevel,
                                                      SitSurfaceEdge  edge,
                                                      SitDevice      *device,
                                                      int             button,
                                                      double          x,
                                                      double          y,
                                                      guint32         timestamp);

SIT_AVAILABLE_IN_ALL
void          sit_toplevel_begin_move                (SitToplevel    *toplevel,
                                                      SitDevice      *device,
                                                      int             button,
                                                      double          x,
                                                      double          y,
                                                      guint32         timestamp);

SIT_AVAILABLE_IN_4_4
gboolean      sit_toplevel_titlebar_gesture          (SitToplevel        *toplevel,
                                                      SitTitlebarGesture  gesture);

/**
 * SitToplevelCapabilities:
 *
 * Reflects what features a `SitToplevel` supports.
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_EDGE_CONSTRAINTS:
 *
 * Whether tiled window states are supported.
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_INHIBIT_SHORTCUTS:
 *
 * Whether inhibiting system shortcuts is supported.
 * See [method@Sit.Toplevel.inhibit_system_shortcuts].
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_TITLEBAR_GESTURES:
 *
 * Whether titlebar gestures are supported.
 * See [method@Sit.Toplevel.titlebar_gesture].
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU:
 *
 * Whether showing the window menu is supported.
 * See [method@Sit.Toplevel.show_window_menu].
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE:
 *
 * Whether the toplevel can be maximized.
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN:
 *
 * Whether the toplevel can be made fullscreen.
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_MINIMIZE:
 *
 * Whether the toplevel can be minimized.
 * See [method@Sit.Toplevel.minimize].
 *
 * Since: 4.20
 */

/**
 * SIT_TOPLEVEL_CAPABILITIES_LOWER:
 *
 * Whether the toplevel can be lowered.
 * See [method@Sit.Toplevel.lower].
 *
 * Since: 4.20
 */
typedef enum
{
  SIT_TOPLEVEL_CAPABILITIES_EDGE_CONSTRAINTS  = 1 << 0,
  SIT_TOPLEVEL_CAPABILITIES_INHIBIT_SHORTCUTS = 1 << 1,
  SIT_TOPLEVEL_CAPABILITIES_TITLEBAR_GESTURES = 1 << 2,
  SIT_TOPLEVEL_CAPABILITIES_WINDOW_MENU       = 1 << 3,
  SIT_TOPLEVEL_CAPABILITIES_MAXIMIZE          = 1 << 4,
  SIT_TOPLEVEL_CAPABILITIES_FULLSCREEN        = 1 << 5,
  SIT_TOPLEVEL_CAPABILITIES_MINIMIZE          = 1 << 6,
  SIT_TOPLEVEL_CAPABILITIES_LOWER             = 1 << 7,
} SitToplevelCapabilities;

SIT_AVAILABLE_IN_4_20
SitToplevelCapabilities sit_toplevel_get_capabilities (SitToplevel *toplevel);

SIT_AVAILABLE_IN_4_20
SitGravity      sit_toplevel_get_gravity (SitToplevel *toplevel);

SIT_AVAILABLE_IN_4_20
void            sit_toplevel_set_gravity (SitToplevel *toplevel,
                                          SitGravity   gravity);

G_END_DECLS
