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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <glib-object.h>
#include <sit/display/sitsurface.h>
#include <sit/display/sitevents.h>
#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_SEAT  (sit_seat_get_type ())
#define SIT_SEAT(o)    (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_SEAT, SitSeat))
#define SIT_IS_SEAT(o) (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_SEAT))

/**
 * SitSeatCapabilities:
 * @SIT_SEAT_CAPABILITY_NONE: No input capabilities
 * @SIT_SEAT_CAPABILITY_POINTER: The seat has a pointer (e.g. mouse)
 * @SIT_SEAT_CAPABILITY_TOUCH: The seat has touchscreen(s) attached
 * @SIT_SEAT_CAPABILITY_TABLET_STYLUS: The seat has drawing tablet(s) attached
 * @SIT_SEAT_CAPABILITY_KEYBOARD: The seat has keyboard(s) attached
 * @SIT_SEAT_CAPABILITY_TABLET_PAD: The seat has drawing tablet pad(s) attached
 * @SIT_SEAT_CAPABILITY_ALL_POINTING: The union of all pointing capabilities
 * @SIT_SEAT_CAPABILITY_ALL: The union of all capabilities
 *
 * Flags describing the seat capabilities.
 */
typedef enum {
  SIT_SEAT_CAPABILITY_NONE          = 0,
  SIT_SEAT_CAPABILITY_POINTER       = 1 << 0,
  SIT_SEAT_CAPABILITY_TOUCH         = 1 << 1,
  SIT_SEAT_CAPABILITY_TABLET_STYLUS = 1 << 2,
  SIT_SEAT_CAPABILITY_KEYBOARD      = 1 << 3,
  SIT_SEAT_CAPABILITY_TABLET_PAD    = 1 << 4,
  SIT_SEAT_CAPABILITY_ALL_POINTING  = (SIT_SEAT_CAPABILITY_POINTER | SIT_SEAT_CAPABILITY_TOUCH | SIT_SEAT_CAPABILITY_TABLET_STYLUS),
  SIT_SEAT_CAPABILITY_ALL           = (SIT_SEAT_CAPABILITY_ALL_POINTING | SIT_SEAT_CAPABILITY_KEYBOARD | SIT_SEAT_CAPABILITY_TABLET_PAD)
} SitSeatCapabilities;

struct _SitSeat
{
  GObject parent_instance;
};

SIT_AVAILABLE_IN_ALL
GType          sit_seat_get_type         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *   sit_seat_get_display             (SitSeat             *seat);

SIT_AVAILABLE_IN_ALL
SitSeatCapabilities
               sit_seat_get_capabilities        (SitSeat             *seat);

SIT_AVAILABLE_IN_ALL
GList *        sit_seat_get_devices             (SitSeat             *seat,
                                                 SitSeatCapabilities  capabilities);

SIT_AVAILABLE_IN_ALL
GList *        sit_seat_get_tools               (SitSeat *seat);

SIT_AVAILABLE_IN_ALL
SitDevice *    sit_seat_get_pointer             (SitSeat             *seat);
SIT_AVAILABLE_IN_ALL
SitDevice *    sit_seat_get_keyboard            (SitSeat             *seat);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSeat, g_object_unref)

G_END_DECLS

