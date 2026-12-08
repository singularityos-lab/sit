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

#include <sit/siteventcontroller.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_GESTURE         (sit_gesture_get_type ())
#define SIT_GESTURE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GESTURE, SitGesture))
#define SIT_GESTURE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GESTURE, SitGestureClass))
#define SIT_IS_GESTURE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GESTURE))
#define SIT_IS_GESTURE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GESTURE))
#define SIT_GESTURE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GESTURE, SitGestureClass))

typedef struct _SitGestureClass SitGestureClass;

GDK_AVAILABLE_IN_ALL
GType       sit_gesture_get_type             (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
GdkDevice * sit_gesture_get_device           (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_set_state            (SitGesture            *gesture,
                                              SitEventSequenceState  state);
GDK_AVAILABLE_IN_ALL
SitEventSequenceState
            sit_gesture_get_sequence_state   (SitGesture            *gesture,
                                              GdkEventSequence      *sequence);
GDK_DEPRECATED_IN_4_10
gboolean    sit_gesture_set_sequence_state   (SitGesture            *gesture,
                                              GdkEventSequence      *sequence,
                                              SitEventSequenceState  state);
GDK_AVAILABLE_IN_ALL
GList     * sit_gesture_get_sequences        (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
GdkEventSequence * sit_gesture_get_last_updated_sequence
                                             (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_handles_sequence     (SitGesture       *gesture,
                                              GdkEventSequence *sequence);
GDK_AVAILABLE_IN_ALL
GdkEvent *
            sit_gesture_get_last_event       (SitGesture       *gesture,
                                              GdkEventSequence *sequence);

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_get_point            (SitGesture       *gesture,
                                              GdkEventSequence *sequence,
                                              double           *x,
                                              double           *y);
GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_get_bounding_box     (SitGesture       *gesture,
                                              GdkRectangle     *rect);
GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_get_bounding_box_center
                                             (SitGesture       *gesture,
                                              double           *x,
                                              double           *y);
GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_is_active            (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_is_recognized        (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
void        sit_gesture_group                (SitGesture       *group_gesture,
                                              SitGesture       *gesture);
GDK_AVAILABLE_IN_ALL
void        sit_gesture_ungroup              (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
GList *     sit_gesture_get_group            (SitGesture       *gesture);

GDK_AVAILABLE_IN_ALL
gboolean    sit_gesture_is_grouped_with      (SitGesture       *gesture,
                                              SitGesture       *other);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGesture, g_object_unref)

G_END_DECLS

