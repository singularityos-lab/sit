/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2009 Carlos Garnacho <carlosg@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <sit/display/sitdeviceprivate.h>

G_BEGIN_DECLS

#define SIT_TYPE_BROADWAY_DEVICE         (sit_broadway_device_get_type ())
#define SIT_BROADWAY_DEVICE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_BROADWAY_DEVICE, SitBroadwayDevice))
#define SIT_BROADWAY_DEVICE_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_BROADWAY_DEVICE, SitBroadwayDeviceClass))
#define SIT_IS_BROADWAY_DEVICE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_BROADWAY_DEVICE))
#define SIT_IS_BROADWAY_DEVICE_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_BROADWAY_DEVICE))
#define SIT_BROADWAY_DEVICE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_BROADWAY_DEVICE, SitBroadwayDeviceClass))

typedef struct _SitBroadwayDevice SitBroadwayDevice;
typedef struct _SitBroadwayDeviceClass SitBroadwayDeviceClass;

struct _SitBroadwayDevice
{
  SitDevice parent_instance;
};

struct _SitBroadwayDeviceClass
{
  SitDeviceClass parent_class;
};

G_GNUC_INTERNAL
GType sit_broadway_device_get_type (void) G_GNUC_CONST;

void sit_broadway_device_query_state (SitDevice        *device,
                                      SitSurface       *surface,
                                      double           *win_x,
                                      double           *win_y,
                                      SitModifierType  *mask);

G_END_DECLS

