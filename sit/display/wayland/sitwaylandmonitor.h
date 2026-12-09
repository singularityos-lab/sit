/*
 * sitwaylandmonitor.h
 *
 * Copyright 2016 Red Hat, Inc.
 *
 * Matthias Clasen <mclasen@redhat.com>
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

#if !defined (__SITWAYLAND_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/wayland/sitwayland.h> can be included directly."
#endif

#include <sit/display/sitmonitor.h>

G_BEGIN_DECLS

#define SIT_TYPE_WAYLAND_MONITOR           (sit_wayland_monitor_get_type ())
#define SIT_WAYLAND_MONITOR(object)        (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_MONITOR, SitWaylandMonitor))
#define SIT_IS_WAYLAND_MONITOR(object)     (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_MONITOR))

typedef struct _SitWaylandMonitor      SitWaylandMonitor;
typedef struct _SitWaylandMonitorClass SitWaylandMonitorClass;

SIT_AVAILABLE_IN_ALL
GType             sit_wayland_monitor_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
struct wl_output *sit_wayland_monitor_get_wl_output       (SitMonitor *monitor);

G_END_DECLS

