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
 * SitGesturePan:
 *
 * Recognizes pan gestures.
 *
 * These are drags that are locked to happen along one axis. The axis
 * that a `SitGesturePan` handles is defined at construct time, and
 * can be changed through [method@Sit.GesturePan.set_orientation].
 *
 * When the gesture starts to be recognized, `SitGesturePan` will
 * attempt to determine as early as possible whether the sequence
 * is moving in the expected direction, and denying the sequence if
 * this does not happen.
 *
 * Once a panning gesture along the expected axis is recognized,
 * the [signal@Sit.GesturePan::pan] signal will be emitted as input
 * events are received, containing the offset in the given axis.
 */

#include "config.h"
#include "sitgesturepan.h"
#include "sitgesturepanprivate.h"
#include "sittypebuiltins.h"
#include "sitprivate.h"
#include "sitmarshalers.h"

typedef struct _SitGesturePanPrivate SitGesturePanPrivate;

struct _SitGesturePanPrivate
{
  guint orientation : 2;
  guint panning     : 1;
};

enum {
  PROP_ORIENTATION = 1
};

enum {
  PAN,
  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitGesturePan, sit_gesture_pan, SIT_TYPE_GESTURE_DRAG)

static void
sit_gesture_pan_get_property (GObject    *object,
                              guint       prop_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitGesturePanPrivate *priv;

  priv = sit_gesture_pan_get_instance_private (SIT_GESTURE_PAN (object));

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, priv->orientation);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_gesture_pan_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_ORIENTATION:
      sit_gesture_pan_set_orientation (SIT_GESTURE_PAN (object),
                                       g_value_get_enum (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
direction_from_offset (double           offset_x,
                       double           offset_y,
                       SitOrientation   orientation,
                       SitPanDirection *direction)
{
  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      if (offset_x > 0)
        *direction = SIT_PAN_DIRECTION_RIGHT;
      else
        *direction = SIT_PAN_DIRECTION_LEFT;
    }
  else if (orientation == SIT_ORIENTATION_VERTICAL)
    {
      if (offset_y > 0)
        *direction = SIT_PAN_DIRECTION_DOWN;
      else
        *direction = SIT_PAN_DIRECTION_UP;
    }
  else
    g_assert_not_reached ();
}

static gboolean
guess_direction (SitGesturePan   *gesture,
                 double           offset_x,
                 double           offset_y,
                 SitPanDirection *direction)
{
  double abs_x, abs_y;

  abs_x = ABS (offset_x);
  abs_y = ABS (offset_y);

#define FACTOR 2
  if (abs_x > abs_y * FACTOR)
    direction_from_offset (offset_x, offset_y,
                           SIT_ORIENTATION_HORIZONTAL, direction);
  else if (abs_y > abs_x * FACTOR)
    direction_from_offset (offset_x, offset_y,
                           SIT_ORIENTATION_VERTICAL, direction);
  else
    return FALSE;

  return TRUE;
#undef FACTOR
}

static gboolean
check_orientation_matches (SitGesturePan   *gesture,
                           SitPanDirection  direction)
{
  SitGesturePanPrivate *priv = sit_gesture_pan_get_instance_private (gesture);

  return (((direction == SIT_PAN_DIRECTION_LEFT ||
            direction == SIT_PAN_DIRECTION_RIGHT) &&
           priv->orientation == SIT_ORIENTATION_HORIZONTAL) ||
          ((direction == SIT_PAN_DIRECTION_UP ||
            direction == SIT_PAN_DIRECTION_DOWN) &&
           priv->orientation == SIT_ORIENTATION_VERTICAL));
}

static void
sit_gesture_pan_drag_update (SitGestureDrag *gesture,
                             double          offset_x,
                             double          offset_y)
{
  SitGesturePanPrivate *priv;
  SitPanDirection direction;
  SitGesturePan *pan;
  double offset;

  pan = SIT_GESTURE_PAN (gesture);
  priv = sit_gesture_pan_get_instance_private (pan);

  if (!priv->panning)
    {
      if (!guess_direction (pan, offset_x, offset_y, &direction))
        return;

      if (!check_orientation_matches (pan, direction))
        {
          sit_gesture_set_state (SIT_GESTURE (gesture),
                                 SIT_EVENT_SEQUENCE_DENIED);
          return;
        }

      priv->panning = TRUE;
    }
  else
    direction_from_offset (offset_x, offset_y, priv->orientation, &direction);

  offset = (priv->orientation == SIT_ORIENTATION_VERTICAL) ?
    ABS (offset_y) : ABS (offset_x);
  g_signal_emit (gesture, signals[PAN], 0, direction, offset);
}

static void
sit_gesture_pan_drag_end (SitGestureDrag *gesture,
                          double          offset_x,
                          double          offset_y)
{
  SitGesturePanPrivate *priv;

  priv = sit_gesture_pan_get_instance_private (SIT_GESTURE_PAN (gesture));
  priv->panning = FALSE;
}

static void
sit_gesture_pan_class_init (SitGesturePanClass *klass)
{
  SitGestureDragClass *drag_gesture_class = SIT_GESTURE_DRAG_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = sit_gesture_pan_get_property;
  object_class->set_property = sit_gesture_pan_set_property;

  drag_gesture_class->drag_update = sit_gesture_pan_drag_update;
  drag_gesture_class->drag_end = sit_gesture_pan_drag_end;

  /**
   * SitGesturePan:orientation:
   *
   * The expected orientation of pan gestures.
   */
  g_object_class_install_property (object_class,
                                   PROP_ORIENTATION,
                                   g_param_spec_enum ("orientation", NULL, NULL,
                                                      SIT_TYPE_ORIENTATION,
                                                      SIT_ORIENTATION_HORIZONTAL,
                                                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitGesturePan::pan:
   * @gesture: The object which received the signal
   * @direction: current direction of the pan gesture
   * @offset: Offset along the gesture orientation
   *
   * Emitted once a panning gesture along the expected axis is detected.
   */
  signals[PAN] =
    g_signal_new (I_("pan"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGesturePanClass, pan),
                  NULL, NULL,
                  _sit_marshal_VOID__ENUM_DOUBLE,
                  G_TYPE_NONE, 2, SIT_TYPE_PAN_DIRECTION,
                  G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[PAN],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__ENUM_DOUBLEv);
}

static void
sit_gesture_pan_init (SitGesturePan *gesture)
{
  SitGesturePanPrivate *priv;

  priv = sit_gesture_pan_get_instance_private (gesture);
  priv->orientation = SIT_ORIENTATION_HORIZONTAL;
}

/**
 * sit_gesture_pan_new:
 * @orientation: expected orientation
 *
 * Returns a newly created `SitGesture` that recognizes pan gestures.
 *
 * Returns: a newly created `SitGesturePan`
 */
SitGesture *
sit_gesture_pan_new (SitOrientation orientation)
{
  return g_object_new (SIT_TYPE_GESTURE_PAN,
                       "orientation", orientation,
                       NULL);
}

/**
 * sit_gesture_pan_get_orientation:
 * @gesture: A `SitGesturePan`
 *
 * Returns the orientation of the pan gestures that this @gesture expects.
 *
 * Returns: the expected orientation for pan gestures
 */
SitOrientation
sit_gesture_pan_get_orientation (SitGesturePan *gesture)
{
  SitGesturePanPrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE_PAN (gesture), 0);

  priv = sit_gesture_pan_get_instance_private (gesture);

  return priv->orientation;
}

/**
 * sit_gesture_pan_set_orientation:
 * @gesture: A `SitGesturePan`
 * @orientation: expected orientation
 *
 * Sets the orientation to be expected on pan gestures.
 */
void
sit_gesture_pan_set_orientation (SitGesturePan  *gesture,
                                 SitOrientation  orientation)
{
  SitGesturePanPrivate *priv;

  g_return_if_fail (SIT_IS_GESTURE_PAN (gesture));
  g_return_if_fail (orientation == SIT_ORIENTATION_HORIZONTAL ||
                    orientation == SIT_ORIENTATION_VERTICAL);

  priv = sit_gesture_pan_get_instance_private (gesture);

  if (priv->orientation == orientation)
    return;

  priv->orientation = orientation;
  g_object_notify (G_OBJECT (gesture), "orientation");
}
