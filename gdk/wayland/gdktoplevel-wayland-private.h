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

#include "gdksurfaceprivate.h"
#include "gdkwaylandtoplevel.h"

typedef enum
{
  GDK_WAYLAND_LAYER_EDGE_LEFT,
  GDK_WAYLAND_LAYER_EDGE_RIGHT,
  GDK_WAYLAND_LAYER_EDGE_TOP,
  GDK_WAYLAND_LAYER_EDGE_BOTTOM,
  GDK_WAYLAND_LAYER_N_EDGES
} GdkWaylandLayerEdge;

typedef struct
{
  guint layer;
  gboolean anchor[GDK_WAYLAND_LAYER_N_EDGES];
  int margin[GDK_WAYLAND_LAYER_N_EDGES];
  int exclusive_zone;
  gboolean auto_exclusive_zone;
  guint keyboard_mode;
  char *name_space;
  GdkMonitor *monitor;
} GdkWaylandLayerConfig;

gboolean gdk_wayland_display_has_layer_shell      (GdkDisplay *display);
guint    gdk_wayland_display_get_layer_shell_version
                                                  (GdkDisplay *display);
gboolean gdk_wayland_toplevel_set_layer_config    (GdkToplevel                 *toplevel,
                                                   const GdkWaylandLayerConfig *config);
gboolean gdk_wayland_toplevel_is_layer            (GdkToplevel *toplevel);
gpointer gdk_wayland_toplevel_get_layer_surface   (GdkToplevel *toplevel);
int      gdk_wayland_toplevel_get_layer_exclusive_zone
                                                  (GdkToplevel *toplevel);
void     gdk_wayland_surface_set_layer_focus      (GdkSurface *surface,
                                                   gboolean    focused);
void     gdk_wayland_toplevel_set_layer_closed_func
                                                  (GdkToplevel   *toplevel,
                                                   GCallback      func,
                                                   gpointer       data);

void gdk_wayland_toplevel_set_geometry_hints      (GdkWaylandToplevel *toplevel,
                                                   const GdkGeometry  *geometry,
                                                   GdkSurfaceHints     geom_mask);

struct gtk_surface1 *
     gdk_wayland_toplevel_get_gtk_surface         (GdkWaylandToplevel *wayland_toplevel);

void gdk_wayland_toplevel_set_dbus_properties     (GdkToplevel *toplevel,
                                                   const char  *application_id,
                                                   const char  *app_menu_path,
                                                   const char  *menubar_path,
                                                   const char  *window_object_path,
                                                   const char  *application_object_path,
                                                   const char  *unique_bus_name);

gboolean gdk_wayland_toplevel_inhibit_idle        (GdkToplevel *toplevel);
void     gdk_wayland_toplevel_uninhibit_idle      (GdkToplevel *toplevel);

void     gdk_wayland_toplevel_destroy             (GdkToplevel *toplevel);

void     gdk_wayland_toplevel_set_session_id      (GdkToplevel *toplevel,
                                                   const char  *session_id);

const char *
         gdk_wayland_toplevel_get_session_id      (GdkToplevel *toplevel);

void     gdk_wayland_toplevel_restore_from_session
                                                  (GdkToplevel *toplevel);

void     gdk_wayland_toplevel_remove_from_session (GdkToplevel *toplevel);

void gdk_wayland_toplevel_set_a11y_properties (GdkToplevel *toplevel,
                                               const char  *bus_name,
                                               const char  *toplevel_object_path);
