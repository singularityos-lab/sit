/* GTK - The GIMP Toolkit
 * Copyright (C) 2012, One Laptop Per Child.
 * Copyright (C) 2014, Red Hat, Inc.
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
 * Author(s): Carlos Garnacho <carlosg@gnome.org>
 */
#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitgesturesingle.h>

G_BEGIN_DECLS

#define SIT_TYPE_GESTURE_LONG_PRESS         (sit_gesture_long_press_get_type ())
#define SIT_GESTURE_LONG_PRESS(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GESTURE_LONG_PRESS, SitGestureLongPress))
#define SIT_GESTURE_LONG_PRESS_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GESTURE_LONG_PRESS, SitGestureLongPressClass))
#define SIT_IS_GESTURE_LONG_PRESS(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GESTURE_LONG_PRESS))
#define SIT_IS_GESTURE_LONG_PRESS_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GESTURE_LONG_PRESS))
#define SIT_GESTURE_LONG_PRESS_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GESTURE_LONG_PRESS, SitGestureLongPressClass))

typedef struct _SitGestureLongPress SitGestureLongPress;
typedef struct _SitGestureLongPressClass SitGestureLongPressClass;

GDK_AVAILABLE_IN_ALL
GType        sit_gesture_long_press_get_type   (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitGesture * sit_gesture_long_press_new        (void);

GDK_AVAILABLE_IN_ALL
void         sit_gesture_long_press_set_delay_factor (SitGestureLongPress *gesture,
                                                      double               delay_factor);

GDK_AVAILABLE_IN_ALL
double       sit_gesture_long_press_get_delay_factor (SitGestureLongPress *gesture);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGestureLongPress, g_object_unref)

G_END_DECLS

