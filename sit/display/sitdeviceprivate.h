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

#include "sitdevice.h"
#include "sitdevicetool.h"
#include "sitevents.h"
#include "sitseat.h"

G_BEGIN_DECLS

typedef enum
{
  SIT_GRAB_SUCCESS         = 0,
  SIT_GRAB_ALREADY_GRABBED = 1,
  SIT_GRAB_INVALID_TIME    = 2,
  SIT_GRAB_NOT_VIEWABLE    = 3,
  SIT_GRAB_FROZEN          = 4,
  SIT_GRAB_FAILED          = 5
} SitGrabStatus;

typedef enum
{
  SIT_EXPOSURE_MASK             = 1 << 1,
  SIT_POINTER_MOTION_MASK       = 1 << 2,
  SIT_BUTTON_MOTION_MASK        = 1 << 4,
  SIT_BUTTON1_MOTION_MASK       = 1 << 5,
  SIT_BUTTON2_MOTION_MASK       = 1 << 6,
  SIT_BUTTON3_MOTION_MASK       = 1 << 7,
  SIT_BUTTON_PRESS_MASK         = 1 << 8,
  SIT_BUTTON_RELEASE_MASK       = 1 << 9,
  SIT_KEY_PRESS_MASK            = 1 << 10,
  SIT_KEY_RELEASE_MASK          = 1 << 11,
  SIT_ENTER_NOTIFY_MASK         = 1 << 12,
  SIT_LEAVE_NOTIFY_MASK         = 1 << 13,
  SIT_FOCUS_CHANGE_MASK         = 1 << 14,
  SIT_STRUCTURE_MASK            = 1 << 15,
  SIT_PROPERTY_CHANGE_MASK      = 1 << 16,
  SIT_PROXIMITY_IN_MASK         = 1 << 18,
  SIT_PROXIMITY_OUT_MASK        = 1 << 19,
  SIT_SCROLL_MASK               = 1 << 20,
  SIT_TOUCH_MASK                = 1 << 21,
  SIT_SMOOTH_SCROLL_MASK        = 1 << 22,
  SIT_TOUCHPAD_GESTURE_MASK     = 1 << 23,
  SIT_TABLET_PAD_MASK           = 1 << 24,
  SIT_ALL_EVENTS_MASK           = 0x3FFFFFE
} SitEventMask;

#define SIT_DEVICE_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_DEVICE, SitDeviceClass))
#define SIT_IS_DEVICE_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_DEVICE))
#define SIT_DEVICE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_DEVICE, SitDeviceClass))

typedef struct _SitDeviceClass SitDeviceClass;

struct _SitDevice
{
  GObject parent_instance;

  char *name;
  SitInputSource source;
  gboolean has_cursor;
  SitDisplay *display;
  /* The paired logical device for logical devices,
   * or the associated logical device for physical ones
   */
  SitDevice *associated;
  GList *physical_devices;
  GArray *axes;
  guint num_touches;

  char *vendor_id;
  char *product_id;

  SitSeat *seat;
  SitDeviceTool *last_tool;

  guint32 timestamp;
};

struct _SitDeviceClass
{
  GObjectClass parent_class;

  void (* set_surface_cursor)(SitDevice *device,
                              SitSurface *surface,
                              SitCursor *cursor);

  SitGrabStatus (* grab)     (SitDevice        *device,
                              SitSurface        *surface,
                              gboolean          owner_events,
                              SitEventMask      event_mask,
                              SitSurface        *confine_to,
                              SitCursor        *cursor,
                              guint32           time_);
  void          (*ungrab)    (SitDevice        *device,
                              guint32           time_);

  SitSurface * (* surface_at_position) (SitDevice       *device,
                                        double          *win_x,
                                        double          *win_y,
                                        SitModifierType *mask);
};

void  _sit_device_set_associated_device (SitDevice *device,
                                         SitDevice *associated);

void  _sit_device_reset_axes (SitDevice   *device);
guint _sit_device_add_axis   (SitDevice   *device,
                              SitAxisUse   use,
                              double       min_value,
                              double       max_value,
                              double       resolution);
void _sit_device_get_axis_info (SitDevice  *device,
                                guint       index,
                                SitAxisUse *use,
                                double     *min_value,
                                double     *max_value,
                                double     *resolution);

gboolean   _sit_device_translate_surface_coord (SitDevice *device,
                                                SitSurface *surface,
                                                guint      index,
                                                double     value,
                                                double    *axis_value);

gboolean   _sit_device_translate_screen_coord (SitDevice *device,
                                               SitSurface *surface,
                                               double     surface_root_x,
                                               double     surface_root_y,
                                               double     screen_width,
                                               double     screen_height,
                                               guint      index,
                                               double     value,
                                               double    *axis_value);

gboolean   _sit_device_translate_axis         (SitDevice *device,
                                               guint      index,
                                               double     value,
                                               double    *axis_value);

SitTimeCoord ** _sit_device_allocate_history  (SitDevice *device,
                                               int        n_events);

GList * sit_device_list_physical_devices        (SitDevice *device);

void    _sit_device_add_physical_device         (SitDevice *device,
                                                 SitDevice *physical);
void    _sit_device_remove_physical_device      (SitDevice *device,
                                                 SitDevice *physical);

SitSurface * _sit_device_surface_at_position  (SitDevice        *device,
                                               double           *win_x,
                                               double           *win_y,
                                               SitModifierType  *mask);

void  sit_device_set_seat  (SitDevice *device,
                            SitSeat   *seat);

void           sit_device_update_tool (SitDevice     *device,
                                       SitDeviceTool *tool);

SitGrabStatus sit_device_grab (SitDevice        *device,
                               SitSurface        *surface,
                               gboolean          owner_events,
                               SitEventMask      event_mask,
                               SitCursor        *cursor,
                               guint32           time_);
void sit_device_ungrab        (SitDevice        *device,
                               guint32           time_);
int sit_device_get_n_axes     (SitDevice       *device);
gboolean sit_device_get_axis  (SitDevice         *device,
                               double            *axes,
                               SitAxisUse         use,
                               double            *value);
SitAxisUse sit_device_get_axis_use  (SitDevice         *device,
                                     guint              index_);

void sit_device_set_timestamp (SitDevice *device,
                               guint32    timestamp);

gboolean sit_device_grab_info (SitDisplay  *display,
                               SitDevice   *device,
                               SitSurface  **grab_surface,
                               gboolean    *owner_events);

G_END_DECLS

