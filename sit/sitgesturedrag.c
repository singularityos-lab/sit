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

/**
 * SitGestureDrag:
 *
 * Recognizes drag gestures.
 *
 * The drag operation itself can be tracked throughout the
 * [signal@Sit.GestureDrag::drag-begin],
 * [signal@Sit.GestureDrag::drag-update] and
 * [signal@Sit.GestureDrag::drag-end] signals, and the relevant
 * coordinates can be extracted through
 * [method@Sit.GestureDrag.get_offset] and
 * [method@Sit.GestureDrag.get_start_point].
 */
#include "config.h"
#include "sitgesturedrag.h"
#include "sitgesturedragprivate.h"
#include "sitmarshalers.h"
#include "sitprivate.h"

typedef struct _SitGestureDragPrivate SitGestureDragPrivate;
typedef struct _EventData EventData;

struct _SitGestureDragPrivate
{
  double start_x;
  double start_y;
  double last_x;
  double last_y;
};

enum {
  DRAG_BEGIN,
  DRAG_UPDATE,
  DRAG_END,
  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureDrag, sit_gesture_drag, SIT_TYPE_GESTURE_SINGLE)

static gboolean
sit_gesture_drag_filter_event (SitEventController *controller,
                               GdkEvent           *event)
{
  /* Let touchpad swipe events go through, only if they match n-points  */
  if (gdk_event_get_event_type (event) == GDK_TOUCHPAD_SWIPE)
    {
      guint n_points;
      guint n_fingers;

      g_object_get (G_OBJECT (controller), "n-points", &n_points, NULL);
      n_fingers = gdk_touchpad_event_get_n_fingers (event);

      if (n_fingers == n_points)
        return FALSE;
      else
        return TRUE;
    }

  return SIT_EVENT_CONTROLLER_CLASS (sit_gesture_drag_parent_class)->filter_event (controller, event);
}

static void
sit_gesture_drag_begin (SitGesture       *gesture,
                        GdkEventSequence *sequence)
{
  SitGestureDragPrivate *priv;
  GdkEventSequence *current;

  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  priv = sit_gesture_drag_get_instance_private (SIT_GESTURE_DRAG (gesture));
  sit_gesture_get_point (gesture, current, &priv->start_x, &priv->start_y);
  priv->last_x = priv->start_x;
  priv->last_y = priv->start_y;

  g_signal_emit (gesture, signals[DRAG_BEGIN], 0, priv->start_x, priv->start_y);
}

static void
sit_gesture_drag_update (SitGesture       *gesture,
                         GdkEventSequence *sequence)
{
  SitGestureDragPrivate *priv;
  double x, y;

  priv = sit_gesture_drag_get_instance_private (SIT_GESTURE_DRAG (gesture));
  sit_gesture_get_point (gesture, sequence, &priv->last_x, &priv->last_y);
  x = priv->last_x - priv->start_x;
  y = priv->last_y - priv->start_y;

  g_signal_emit (gesture, signals[DRAG_UPDATE], 0, x, y);
}

static void
sit_gesture_drag_end (SitGesture       *gesture,
                      GdkEventSequence *sequence)
{
  SitGestureDragPrivate *priv;
  GdkEventSequence *current;
  double x, y;

  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  priv = sit_gesture_drag_get_instance_private (SIT_GESTURE_DRAG (gesture));
  sit_gesture_get_point (gesture, current, &priv->last_x, &priv->last_y);
  x = priv->last_x - priv->start_x;
  y = priv->last_y - priv->start_y;

  g_signal_emit (gesture, signals[DRAG_END], 0, x, y);
}

static void
sit_gesture_drag_class_init (SitGestureDragClass *klass)
{
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (klass);
  SitEventControllerClass *event_controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  event_controller_class->filter_event = sit_gesture_drag_filter_event;

  gesture_class->begin = sit_gesture_drag_begin;
  gesture_class->update = sit_gesture_drag_update;
  gesture_class->end = sit_gesture_drag_end;

  /**
   * SitGestureDrag::drag-begin:
   * @gesture: the object which received the signal
   * @start_x: X coordinate, relative to the widget allocation
   * @start_y: Y coordinate, relative to the widget allocation
   *
   * Emitted whenever dragging starts.
   */
  signals[DRAG_BEGIN] =
    g_signal_new (I_("drag-begin"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureDragClass, drag_begin),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[DRAG_BEGIN],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
  /**
   * SitGestureDrag::drag-update:
   * @gesture: the object which received the signal
   * @offset_x: X offset, relative to the start point
   * @offset_y: Y offset, relative to the start point
   *
   * Emitted whenever the dragging point moves.
   */
  signals[DRAG_UPDATE] =
    g_signal_new (I_("drag-update"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureDragClass, drag_update),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[DRAG_UPDATE],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
  /**
   * SitGestureDrag::drag-end:
   * @gesture: the object which received the signal
   * @offset_x: X offset, relative to the start point
   * @offset_y: Y offset, relative to the start point
   *
   * Emitted whenever the dragging is finished.
   */
  signals[DRAG_END] =
    g_signal_new (I_("drag-end"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureDragClass, drag_end),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[DRAG_END],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
}

static void
sit_gesture_drag_init (SitGestureDrag *gesture)
{
}

/**
 * sit_gesture_drag_new:
 *
 * Returns a newly created `SitGesture` that recognizes drags.
 *
 * Returns: a newly created `SitGestureDrag`
 **/
SitGesture *
sit_gesture_drag_new (void)
{
  return g_object_new (SIT_TYPE_GESTURE_DRAG,
                       NULL);
}

/**
 * sit_gesture_drag_get_start_point:
 * @gesture: a `SitGesture`
 * @x: (out) (optional): X coordinate for the drag start point
 * @y: (out) (optional): Y coordinate for the drag start point
 *
 * Gets the point where the drag started.
 *
 * If the @gesture is active, this function returns %TRUE
 * and fills in @x and @y with the drag start coordinates,
 * in widget-relative coordinates.
 *
 * Returns: %TRUE if the gesture is active
 */
gboolean
sit_gesture_drag_get_start_point (SitGestureDrag *gesture,
                                  double         *x,
                                  double         *y)
{
  SitGestureDragPrivate *priv;
  GdkEventSequence *sequence;

  g_return_val_if_fail (SIT_IS_GESTURE_DRAG (gesture), FALSE);

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  if (!sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
    return FALSE;

  priv = sit_gesture_drag_get_instance_private (gesture);

  if (x)
    *x = priv->start_x;

  if (y)
    *y = priv->start_y;

  return TRUE;
}

/**
 * sit_gesture_drag_get_offset:
 * @gesture: a `SitGesture`
 * @x: (out) (optional): X offset for the current point
 * @y: (out) (optional): Y offset for the current point
 *
 * Gets the offset from the start point.
 *
 * If the @gesture is active, this function returns %TRUE and
 * fills in @x and @y with the coordinates of the current point,
 * as an offset to the starting drag point.
 *
 * Returns: %TRUE if the gesture is active
 */
gboolean
sit_gesture_drag_get_offset (SitGestureDrag *gesture,
                             double         *x,
                             double         *y)
{
  SitGestureDragPrivate *priv;
  GdkEventSequence *sequence;

  g_return_val_if_fail (SIT_IS_GESTURE_DRAG (gesture), FALSE);

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));

  if (!sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
    return FALSE;

  priv = sit_gesture_drag_get_instance_private (gesture);

  if (x)
    *x = priv->last_x - priv->start_x;

  if (y)
    *y = priv->last_y - priv->start_y;

  return TRUE;
}
