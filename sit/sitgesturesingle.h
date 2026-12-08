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

#include <sit/sitgesture.h>

G_BEGIN_DECLS

#define SIT_TYPE_GESTURE_SINGLE         (sit_gesture_single_get_type ())
#define SIT_GESTURE_SINGLE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GESTURE_SINGLE, SitGestureSingle))
#define SIT_GESTURE_SINGLE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GESTURE_SINGLE, SitGestureSingleClass))
#define SIT_IS_GESTURE_SINGLE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GESTURE_SINGLE))
#define SIT_IS_GESTURE_SINGLE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GESTURE_SINGLE))
#define SIT_GESTURE_SINGLE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GESTURE_SINGLE, SitGestureSingleClass))

typedef struct _SitGestureSingle SitGestureSingle;
typedef struct _SitGestureSingleClass SitGestureSingleClass;

GDK_AVAILABLE_IN_ALL
GType       sit_gesture_single_get_type       (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_single_get_touch_only (SitGestureSingle *gesture);

GDK_AVAILABLE_IN_ALL
void        sit_gesture_single_set_touch_only (SitGestureSingle *gesture,
                                               gboolean          touch_only);
GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_single_get_exclusive  (SitGestureSingle *gesture);

GDK_AVAILABLE_IN_ALL
void        sit_gesture_single_set_exclusive  (SitGestureSingle *gesture,
                                               gboolean          exclusive);

GDK_AVAILABLE_IN_ALL
guint       sit_gesture_single_get_button     (SitGestureSingle *gesture);

GDK_AVAILABLE_IN_ALL
void        sit_gesture_single_set_button     (SitGestureSingle *gesture,
                                               guint             button);

GDK_AVAILABLE_IN_ALL
guint       sit_gesture_single_get_current_button
                                              (SitGestureSingle *gesture);

GDK_AVAILABLE_IN_ALL
GdkEventSequence * sit_gesture_single_get_current_sequence
                                              (SitGestureSingle *gesture);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGestureSingle, g_object_unref)

G_END_DECLS

