/*
 * sitmonitor.h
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_MONITOR           (sit_monitor_get_type ())
#define SIT_MONITOR(object)        (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_MONITOR, SitMonitor))
#define SIT_IS_MONITOR(object)     (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_MONITOR))

typedef struct _SitMonitor      SitMonitor;
typedef struct _SitMonitorClass SitMonitorClass;

/**
 * SitSubpixelLayout:
 * @SIT_SUBPIXEL_LAYOUT_UNKNOWN: The layout is not known
 * @SIT_SUBPIXEL_LAYOUT_NONE: Not organized in this way
 * @SIT_SUBPIXEL_LAYOUT_HORIZONTAL_RGB: The layout is horizontal, the order is RGB
 * @SIT_SUBPIXEL_LAYOUT_HORIZONTAL_BGR: The layout is horizontal, the order is BGR
 * @SIT_SUBPIXEL_LAYOUT_VERTICAL_RGB: The layout is vertical, the order is RGB
 * @SIT_SUBPIXEL_LAYOUT_VERTICAL_BGR: The layout is vertical, the order is BGR
 *
 * This enumeration describes how the red, green and blue components
 * of physical pixels on an output device are laid out.
 */
typedef enum {
  SIT_SUBPIXEL_LAYOUT_UNKNOWN,
  SIT_SUBPIXEL_LAYOUT_NONE,
  SIT_SUBPIXEL_LAYOUT_HORIZONTAL_RGB,
  SIT_SUBPIXEL_LAYOUT_HORIZONTAL_BGR,
  SIT_SUBPIXEL_LAYOUT_VERTICAL_RGB,
  SIT_SUBPIXEL_LAYOUT_VERTICAL_BGR
} SitSubpixelLayout;

SIT_AVAILABLE_IN_ALL
GType             sit_monitor_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay  *     sit_monitor_get_display         (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
void              sit_monitor_get_geometry        (SitMonitor   *monitor,
                                                   SitRectangle *geometry);
SIT_AVAILABLE_IN_ALL
int               sit_monitor_get_width_mm        (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
int               sit_monitor_get_height_mm       (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
const char *      sit_monitor_get_manufacturer    (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
const char *      sit_monitor_get_model           (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
const char *      sit_monitor_get_connector       (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
int               sit_monitor_get_scale_factor    (SitMonitor   *monitor);
SIT_AVAILABLE_IN_4_14
double            sit_monitor_get_scale           (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
int               sit_monitor_get_refresh_rate    (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
SitSubpixelLayout sit_monitor_get_subpixel_layout (SitMonitor   *monitor);
SIT_AVAILABLE_IN_ALL
gboolean          sit_monitor_is_valid            (SitMonitor   *monitor);
SIT_AVAILABLE_IN_4_10
const char *      sit_monitor_get_description     (SitMonitor   *monitor);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitMonitor, g_object_unref)

G_END_DECLS

