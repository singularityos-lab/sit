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

#include "sitsurfaceprivate.h"
#include "sitwaylandtoplevel.h"

typedef enum
{
  SIT_WAYLAND_LAYER_EDGE_LEFT,
  SIT_WAYLAND_LAYER_EDGE_RIGHT,
  SIT_WAYLAND_LAYER_EDGE_TOP,
  SIT_WAYLAND_LAYER_EDGE_BOTTOM,
  SIT_WAYLAND_LAYER_N_EDGES
} SitWaylandLayerEdge;

typedef struct
{
  guint layer;
  gboolean anchor[SIT_WAYLAND_LAYER_N_EDGES];
  int margin[SIT_WAYLAND_LAYER_N_EDGES];
  int exclusive_zone;
  gboolean auto_exclusive_zone;
  guint keyboard_mode;
  char *name_space;
  SitMonitor *monitor;
} SitWaylandLayerConfig;

gboolean sit_wayland_display_has_layer_shell      (SitDisplay *display);
guint    sit_wayland_display_get_layer_shell_version
                                                  (SitDisplay *display);
gboolean sit_wayland_toplevel_set_layer_config    (SitToplevel                 *toplevel,
                                                   const SitWaylandLayerConfig *config);
gboolean sit_wayland_toplevel_is_layer            (SitToplevel *toplevel);
gpointer sit_wayland_toplevel_get_layer_surface   (SitToplevel *toplevel);
int      sit_wayland_toplevel_get_layer_exclusive_zone
                                                  (SitToplevel *toplevel);
void     sit_wayland_surface_set_layer_focus      (SitSurface *surface,
                                                   gboolean    focused);
void     sit_wayland_toplevel_set_layer_closed_func
                                                  (SitToplevel   *toplevel,
                                                   GCallback      func,
                                                   gpointer       data);

void sit_wayland_toplevel_set_geometry_hints      (SitWaylandToplevel *toplevel,
                                                   const SitGeometry  *geometry,
                                                   SitSurfaceHints     geom_mask);

void sit_wayland_toplevel_set_default_application_id
                                                  (SitToplevel *toplevel,
                                                   const char  *application_id);

gboolean sit_wayland_toplevel_inhibit_idle        (SitToplevel *toplevel);
void     sit_wayland_toplevel_uninhibit_idle      (SitToplevel *toplevel);

void     sit_wayland_toplevel_destroy             (SitToplevel *toplevel);

void     sit_wayland_toplevel_set_session_id      (SitToplevel *toplevel,
                                                   const char  *session_id);

const char *
         sit_wayland_toplevel_get_session_id      (SitToplevel *toplevel);

void     sit_wayland_toplevel_restore_from_session
                                                  (SitToplevel *toplevel);

void     sit_wayland_toplevel_remove_from_session (SitToplevel *toplevel);
