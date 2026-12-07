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

/**
 * SitGestureZoom:
 *
 * Recognizes 2-finger pinch/zoom gestures.
 *
 * Whenever the distance between both tracked sequences changes, the
 * [signal@Sit.GestureZoom::scale-changed] signal is emitted to report
 * the scale factor.
 */

#include "config.h"
#include <math.h>
#include "sitgesturezoom.h"
#include "sitgesturezoomprivate.h"
#include "sitprivate.h"

typedef struct _SitGestureZoomPrivate SitGestureZoomPrivate;

enum {
  SCALE_CHANGED,
  LAST_SIGNAL
};

struct _SitGestureZoomPrivate
{
  double initial_distance;
};

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureZoom, sit_gesture_zoom, SIT_TYPE_GESTURE)

static void
sit_gesture_zoom_init (SitGestureZoom *gesture)
{
}

static GObject *
sit_gesture_zoom_constructor (GType                  type,
                              guint                  n_construct_properties,
                              GObjectConstructParam *construct_properties)
{
  GObject *object;

  object = G_OBJECT_CLASS (sit_gesture_zoom_parent_class)->constructor (type,
                                                                        n_construct_properties,
                                                                        construct_properties);
  g_object_set (object, "n-points", 2, NULL);

  return object;
}

static gboolean
_sit_gesture_zoom_get_distance (SitGestureZoom *zoom,
                                double         *distance)
{
  GdkEvent *last_event;
  double x1, y1, x2, y2;
  SitGesture *gesture;
  GList *sequences = NULL;
  double dx, dy;
  GdkTouchpadGesturePhase phase;
  gboolean retval = FALSE;

  gesture = SIT_GESTURE (zoom);

  if (!sit_gesture_is_recognized (gesture))
    goto out;

  sequences = sit_gesture_get_sequences (gesture);
  if (!sequences)
    goto out;

  last_event = sit_gesture_get_last_event (gesture, sequences->data);

  if (gdk_event_get_event_type (last_event) == GDK_TOUCHPAD_PINCH)
    {
      double scale;

      /* Touchpad pinch */
      phase = gdk_touchpad_event_get_gesture_phase (last_event);
      if (phase == GDK_TOUCHPAD_GESTURE_PHASE_CANCEL)
        goto out;

      scale = gdk_touchpad_event_get_pinch_scale (last_event);
      *distance = scale;
    }
  else
    {
      if (!sequences->next)
        goto out;

      sit_gesture_get_point (gesture, sequences->data, &x1, &y1);
      sit_gesture_get_point (gesture, sequences->next->data, &x2, &y2);

      dx = x1 - x2;
      dy = y1 - y2;;
      *distance = sqrt ((dx * dx) + (dy * dy));
    }

  retval = TRUE;

 out:
  g_list_free (sequences);
  return retval;
}

static gboolean
_sit_gesture_zoom_check_emit (SitGestureZoom *gesture)
{
  SitGestureZoomPrivate *priv;
  double distance, zoom;

  if (!_sit_gesture_zoom_get_distance (gesture, &distance))
    return FALSE;

  priv = sit_gesture_zoom_get_instance_private (gesture);

  if (distance == 0 || priv->initial_distance == 0)
    return FALSE;

  zoom = distance / priv->initial_distance;
  g_signal_emit (gesture, signals[SCALE_CHANGED], 0, zoom);

  return TRUE;
}

static gboolean
sit_gesture_zoom_filter_event (SitEventController *controller,
                               GdkEvent           *event)
{
  /* Let 2-finger touchpad pinch and hold events go through */
  if (gdk_event_get_event_type (event) == GDK_TOUCHPAD_PINCH)
    {
      guint n_fingers;

      n_fingers = gdk_touchpad_event_get_n_fingers (event);

      if (n_fingers == 2)
        return FALSE;
      else
        return TRUE;
    }
  else if (gdk_event_get_event_type (event) == GDK_TOUCHPAD_HOLD)
    return TRUE;

  return SIT_EVENT_CONTROLLER_CLASS (sit_gesture_zoom_parent_class)->filter_event (controller, event);
}

static void
sit_gesture_zoom_begin (SitGesture       *gesture,
                        GdkEventSequence *sequence)
{
  SitGestureZoom *zoom = SIT_GESTURE_ZOOM (gesture);
  SitGestureZoomPrivate *priv;

  priv = sit_gesture_zoom_get_instance_private (zoom);
  _sit_gesture_zoom_get_distance (zoom, &priv->initial_distance);
}

static void
sit_gesture_zoom_update (SitGesture       *gesture,
                         GdkEventSequence *sequence)
{
  _sit_gesture_zoom_check_emit (SIT_GESTURE_ZOOM (gesture));
}

static void
sit_gesture_zoom_class_init (SitGestureZoomClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitEventControllerClass *event_controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (klass);

  object_class->constructor = sit_gesture_zoom_constructor;

  event_controller_class->filter_event = sit_gesture_zoom_filter_event;

  gesture_class->begin = sit_gesture_zoom_begin;
  gesture_class->update = sit_gesture_zoom_update;

  /**
   * SitGestureZoom::scale-changed:
   * @controller: the object on which the signal is emitted
   * @scale: Scale delta, taking the initial state as 1:1
   *
   * Emitted whenever the distance between both tracked sequences changes.
   */
  signals[SCALE_CHANGED] =
    g_signal_new (I_("scale-changed"),
                  SIT_TYPE_GESTURE_ZOOM,
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitGestureZoomClass, scale_changed),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, G_TYPE_DOUBLE);
}

/**
 * sit_gesture_zoom_new:
 *
 * Returns a newly created `SitGesture` that recognizes
 * pinch/zoom gestures.
 *
 * Returns: a newly created `SitGestureZoom`
 */
SitGesture *
sit_gesture_zoom_new (void)
{
  return g_object_new (SIT_TYPE_GESTURE_ZOOM,
                       NULL);
}

/**
 * sit_gesture_zoom_get_scale_delta:
 * @gesture: a `SitGestureZoom`
 *
 * Gets the scale delta.
 *
 * If @gesture is active, this function returns the zooming
 * difference since the gesture was recognized (hence the
 * starting point is considered 1:1). If @gesture is not
 * active, 1 is returned.
 *
 * Returns: the scale delta
 */
double
sit_gesture_zoom_get_scale_delta (SitGestureZoom *gesture)
{
  SitGestureZoomPrivate *priv;
  double distance;

  g_return_val_if_fail (SIT_IS_GESTURE_ZOOM (gesture), 1.0);

  if (!_sit_gesture_zoom_get_distance (gesture, &distance))
    return 1.0;

  priv = sit_gesture_zoom_get_instance_private (gesture);

  return distance / priv->initial_distance;
}
