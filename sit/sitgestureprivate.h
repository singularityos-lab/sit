/* GTK - The GIMP Toolkit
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

#include "siteventcontrollerprivate.h"
#include "sitgesture.h"

struct _SitGesture
{
  SitEventController parent_instance;
};

struct _SitGestureClass
{
  SitEventControllerClass parent_class;

  gboolean (* check)  (SitGesture       *gesture);

  void     (* begin)  (SitGesture       *gesture,
                       GdkEventSequence *sequence);
  void     (* update) (SitGesture       *gesture,
                       GdkEventSequence *sequence);
  void     (* end)    (SitGesture       *gesture,
                       GdkEventSequence *sequence);

  void     (* cancel) (SitGesture       *gesture,
                       GdkEventSequence *sequence);

  void     (* sequence_state_changed) (SitGesture            *gesture,
                                       GdkEventSequence      *sequence,
                                       SitEventSequenceState  state);

  /*< private >*/
  gpointer padding[10];
};


G_BEGIN_DECLS

gboolean _sit_gesture_check                  (SitGesture       *gesture);

gboolean _sit_gesture_handled_sequence_press (SitGesture       *gesture,
                                              GdkEventSequence *sequence);

gboolean _sit_gesture_get_pointer_emulating_sequence
                                                (SitGesture        *gesture,
                                                 GdkEventSequence **sequence);

gboolean _sit_gesture_cancel_sequence        (SitGesture       *gesture,
                                              GdkEventSequence *sequence);

gboolean _sit_gesture_get_last_update_time   (SitGesture       *gesture,
                                              GdkEventSequence *sequence,
                                              guint32          *evtime);

SitWidget  *sit_gesture_get_last_target      (SitGesture       *gesture,
                                              GdkEventSequence *sequence);


G_END_DECLS

