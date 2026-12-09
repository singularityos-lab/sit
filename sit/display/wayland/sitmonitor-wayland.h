/*
 * Copyright © 2016 Red Hat, Inc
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

#pragma once

#include <glib.h>
#include "sitwaylandmonitor.h"
#include "sitmonitorprivate.h"

struct _SitWaylandMonitor {
  SitMonitor parent;

  uint32_t id;
  struct wl_output *output;
  gboolean added;

  struct zxdg_output_v1 *xdg_output;

  /* Raw wl_output and xdg_output data */
  SitRectangle output_geometry;
  SitRectangle logical_geometry;
};

struct _SitWaylandMonitorClass {
  SitMonitorClass parent_class;
};

void sit_wayland_display_init_xdg_output (SitWaylandDisplay *display_wayland);
void sit_wayland_monitor_get_xdg_output  (SitWaylandMonitor *monitor);

SitMonitor *sit_wayland_display_get_monitor (SitWaylandDisplay *display,
                                             struct wl_output  *output);

void sit_wayland_display_add_output      (SitWaylandDisplay *display_wayland,
                                          uint32_t           id,
                                          struct wl_output  *output);
void sit_wayland_display_remove_output   (SitWaylandDisplay *self,
                                          uint32_t           id);
