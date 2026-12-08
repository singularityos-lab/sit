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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitdevicetool.h>
#include <sit/display/sitdisplayenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_DEVICE         (sit_device_get_type ())
#define SIT_DEVICE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DEVICE, SitDevice))
#define SIT_IS_DEVICE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DEVICE))

typedef struct _SitTimeCoord SitTimeCoord;

/**
 * SitInputSource:
 * @SIT_SOURCE_MOUSE: the device is a mouse. (This will be reported for the core
 *   pointer, even if it is something else, such as a trackball.)
 * @SIT_SOURCE_PEN: the device is a stylus of a graphics tablet or similar device.
 * @SIT_SOURCE_KEYBOARD: the device is a keyboard.
 * @SIT_SOURCE_TOUCHSCREEN: the device is a direct-input touch device, such
 *   as a touchscreen or tablet
 * @SIT_SOURCE_TOUCHPAD: the device is an indirect touch device, such
 *   as a touchpad
 * @SIT_SOURCE_TRACKPOINT: the device is a trackpoint
 * @SIT_SOURCE_TABLET_PAD: the device is a "pad", a collection of buttons,
 *   rings and strips found in drawing tablets
 *
 * An enumeration describing the type of an input device in general terms.
 */
typedef enum
{
  SIT_SOURCE_MOUSE,
  SIT_SOURCE_PEN,
  SIT_SOURCE_KEYBOARD,
  SIT_SOURCE_TOUCHSCREEN,
  SIT_SOURCE_TOUCHPAD,
  SIT_SOURCE_TRACKPOINT,
  SIT_SOURCE_TABLET_PAD
} SitInputSource;

/**
 * SitTimeCoord:
 * @time: The timestamp for this event
 * @flags: Flags indicating what axes are present, see [flags@Sit.AxisFlags]
 * @axes: (array fixed-size=12): axis values, indexed by [enum@Sit.AxisUse]
 *
 * Stores a single event in a motion history.
 *
 * To check whether an axis is present, check whether the corresponding
 * flag from the [flags@Sit.AxisFlags] enumeration is set in the @flags
 * To access individual axis values, use the values of the values of
 * the [enum@Sit.AxisUse] enumerations as indices.
 */
struct _SitTimeCoord
{
  guint32 time;
  SitAxisFlags flags;
  double axes[SIT_AXIS_LAST];
};

SIT_AVAILABLE_IN_ALL
GType               sit_device_get_type                 (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
const char *        sit_device_get_name                 (SitDevice *device);
SIT_AVAILABLE_IN_ALL
const char *        sit_device_get_vendor_id            (SitDevice *device);
SIT_AVAILABLE_IN_ALL
const char *        sit_device_get_product_id           (SitDevice *device);

SIT_AVAILABLE_IN_ALL
SitDisplay *        sit_device_get_display              (SitDevice *device);
SIT_AVAILABLE_IN_ALL
SitSeat *           sit_device_get_seat                 (SitDevice *device);
SIT_AVAILABLE_IN_ALL
SitDeviceTool *     sit_device_get_device_tool          (SitDevice *device);

SIT_AVAILABLE_IN_ALL
SitInputSource      sit_device_get_source               (SitDevice *device);
SIT_AVAILABLE_IN_ALL
gboolean            sit_device_get_has_cursor           (SitDevice *device);
SIT_AVAILABLE_IN_ALL
guint               sit_device_get_num_touches          (SitDevice *device);
SIT_AVAILABLE_IN_ALL
SitModifierType     sit_device_get_modifier_state       (SitDevice *device);
SIT_AVAILABLE_IN_ALL
PangoDirection      sit_device_get_direction            (SitDevice *device);
SIT_AVAILABLE_IN_ALL
gboolean            sit_device_has_bidi_layouts         (SitDevice *device);
SIT_AVAILABLE_IN_ALL
gboolean            sit_device_get_caps_lock_state      (SitDevice *device);
SIT_AVAILABLE_IN_ALL
gboolean            sit_device_get_num_lock_state       (SitDevice *device);
SIT_AVAILABLE_IN_ALL
gboolean            sit_device_get_scroll_lock_state    (SitDevice *device);

SIT_AVAILABLE_IN_ALL
SitSurface *        sit_device_get_surface_at_position  (SitDevice *device,
                                                         double    *win_x,
                                                         double    *win_y);

SIT_AVAILABLE_IN_4_2
guint32             sit_device_get_timestamp            (SitDevice *device);

SIT_AVAILABLE_IN_4_18
gint                sit_device_get_active_layout_index  (SitDevice *device);
SIT_AVAILABLE_IN_4_18
gchar **            sit_device_get_layout_names         (SitDevice *device);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDevice, g_object_unref)

G_END_DECLS

