/* GTK - The GIMP Toolkit
 * Copyright (C) 2017-2018, Red Hat, Inc.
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

#include <sit/sitgesture.h>

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

G_BEGIN_DECLS

#define SIT_TYPE_GESTURE_STYLUS         (sit_gesture_stylus_get_type ())
#define SIT_GESTURE_STYLUS(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GESTURE_STYLUS, SitGestureStylus))
#define SIT_GESTURE_STYLUS_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GESTURE_STYLUS, SitGestureStylusClass))
#define SIT_IS_GESTURE_STYLUS(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GESTURE_STYLUS))
#define SIT_IS_GESTURE_STYLUS_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GESTURE_STYLUS))
#define SIT_GESTURE_STYLUS_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GESTURE_STYLUS, SitGestureStylusClass))

typedef struct _SitGestureStylus SitGestureStylus;
typedef struct _SitGestureStylusClass SitGestureStylusClass;

GDK_AVAILABLE_IN_ALL
GType             sit_gesture_stylus_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitGesture *      sit_gesture_stylus_new      (void);

GDK_AVAILABLE_IN_4_10
gboolean          sit_gesture_stylus_get_stylus_only (SitGestureStylus *gesture);
GDK_AVAILABLE_IN_4_10
void              sit_gesture_stylus_set_stylus_only (SitGestureStylus *gesture,
						      gboolean          stylus_only);

GDK_AVAILABLE_IN_ALL
gboolean          sit_gesture_stylus_get_axis (SitGestureStylus *gesture,
					       GdkAxisUse        axis,
					       double           *value);
GDK_AVAILABLE_IN_ALL
gboolean          sit_gesture_stylus_get_axes (SitGestureStylus  *gesture,
					       GdkAxisUse         axes[],
					       double           **values);
GDK_AVAILABLE_IN_ALL
gboolean          sit_gesture_stylus_get_backlog (SitGestureStylus  *gesture,
						  GdkTimeCoord     **backlog,
						  guint             *n_elems);
GDK_AVAILABLE_IN_ALL
GdkDeviceTool *   sit_gesture_stylus_get_device_tool (SitGestureStylus *gesture);

G_END_DECLS

