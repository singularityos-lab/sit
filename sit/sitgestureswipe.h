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

#include <sit/sitwidget.h>
#include <sit/sitgesturesingle.h>

G_BEGIN_DECLS

#define SIT_TYPE_GESTURE_SWIPE         (sit_gesture_swipe_get_type ())
#define SIT_GESTURE_SWIPE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GESTURE_SWIPE, SitGestureSwipe))
#define SIT_GESTURE_SWIPE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GESTURE_SWIPE, SitGestureSwipeClass))
#define SIT_IS_GESTURE_SWIPE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GESTURE_SWIPE))
#define SIT_IS_GESTURE_SWIPE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GESTURE_SWIPE))
#define SIT_GESTURE_SWIPE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GESTURE_SWIPE, SitGestureSwipeClass))

typedef struct _SitGestureSwipe SitGestureSwipe;
typedef struct _SitGestureSwipeClass SitGestureSwipeClass;

SIT_AVAILABLE_IN_ALL
GType           sit_gesture_swipe_get_type      (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitGesture *    sit_gesture_swipe_new           (void);

SIT_AVAILABLE_IN_ALL
gboolean        sit_gesture_swipe_get_velocity  (SitGestureSwipe *gesture,
                                                 double          *velocity_x,
                                                 double          *velocity_y);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGestureSwipe, g_object_unref)

G_END_DECLS

