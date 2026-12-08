/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2015 Red Hat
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
 *
 * Author: Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

typedef struct _SitSeatClass SitSeatClass;

#include "sitseat.h"
#include "sitdeviceprivate.h"

typedef void (* SitSeatGrabPrepareFunc) (SitSeat   *seat,
                                         SitSurface *surface,
                                         gpointer   user_data);

#define SIT_SEAT_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_SEAT, SitSeatClass))
#define SIT_IS_SEAT_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_SEAT))
#define SIT_SEAT_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_SEAT, SitSeatClass))

struct _SitSeatClass
{
  GObjectClass parent_class;

  void (* device_added)   (SitSeat   *seat,
                           SitDevice *device);
  void (* device_removed) (SitSeat   *seat,
                           SitDevice *device);
  void (* device_changed) (SitSeat   *seat,
                           SitDevice *device);

  SitSeatCapabilities (*get_capabilities) (SitSeat *seat);

  SitGrabStatus (* grab)   (SitSeat                *seat,
                            SitSurface              *surface,
                            SitSeatCapabilities     capabilities,
                            gboolean                owner_events,
                            SitCursor              *cursor,
                            SitEvent               *event,
                            SitSeatGrabPrepareFunc  prepare_func,
                            gpointer                prepare_func_data);
  void          (* ungrab) (SitSeat                *seat);

  SitDevice * (* get_logical_device) (SitSeat             *seat,
                                      SitSeatCapabilities  capability);
  GList *     (* get_devices) (SitSeat             *seat,
                               SitSeatCapabilities  capabilities);

  GList * (* get_tools) (SitSeat *seat);
};

void sit_seat_device_added   (SitSeat   *seat,
                              SitDevice *device);
void sit_seat_device_removed (SitSeat   *seat,
                              SitDevice *device);

void sit_seat_tool_added     (SitSeat       *seat,
                              SitDeviceTool *tool);
void sit_seat_tool_removed   (SitSeat       *seat,
                              SitDeviceTool *tool);

SitDeviceTool *
     sit_seat_get_tool       (SitSeat          *seat,
                              guint64           serial,
                              guint64           hw_id,
                              SitDeviceToolType type);

SitGrabStatus  sit_seat_grab             (SitSeat                *seat,
                                          SitSurface              *surface,
                                          SitSeatCapabilities     capabilities,
                                          gboolean                owner_events,
                                          SitCursor              *cursor,
                                          SitEvent               *event,
                                          SitSeatGrabPrepareFunc  prepare_func,
                                          gpointer                prepare_func_data);
void           sit_seat_ungrab           (SitSeat                *seat);


