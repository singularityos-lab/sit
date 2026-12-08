/*
 * sitmonitorprivate.h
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

#include "sitmonitor.h"

G_BEGIN_DECLS

#define SIT_MONITOR_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_MONITOR, SitMonitorClass))
#define SIT_IS_MONITOR_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_MONITOR))
#define SIT_MONITOR_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_MONITOR, SitMonitorClass))

struct _SitMonitor {
  GObject parent;

  SitDisplay *display;
  char *manufacturer;
  char *model;
  char *connector;
  char *description;
  SitRectangle geometry;
  int width_mm;
  int height_mm;
  int scale_factor;
  int refresh_rate;
  SitSubpixelLayout subpixel_layout;
  gboolean valid;
  double scale;
  gboolean scale_set;
};

struct _SitMonitorClass {
  GObjectClass parent_class;
};

SitMonitor *    sit_monitor_new                 (SitDisplay *display);

void            sit_monitor_set_manufacturer    (SitMonitor *monitor,
                                                 const char *manufacturer);
void            sit_monitor_set_model           (SitMonitor *monitor,
                                                 const char *model);
void            sit_monitor_set_connector       (SitMonitor *monitor,
                                                 const char *connector);
void            sit_monitor_set_geometry        (SitMonitor *monitor,
                                                 const SitRectangle *geometry);
void            sit_monitor_set_physical_size   (SitMonitor *monitor,
                                                 int         width_mm,
                                                 int         height_mm);
void            sit_monitor_set_scale_factor    (SitMonitor *monitor,
                                                 int         scale_factor);
void            sit_monitor_set_scale           (SitMonitor *monitor,
                                                 double      scale);
void            sit_monitor_set_refresh_rate    (SitMonitor *monitor,
                                                 int         refresh_rate);
void            sit_monitor_set_subpixel_layout (SitMonitor        *monitor,
                                                 SitSubpixelLayout  subpixel);
void            sit_monitor_invalidate          (SitMonitor *monitor);
void            sit_monitor_set_description     (SitMonitor *monitor,
                                                 const char *description);
double          sit_monitor_get_dpi             (SitMonitor *monitor);

G_END_DECLS

