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
 * SitGestureLongPress:
 *
 * Recognizes long press gestures.
 *
 * This gesture is also known as “Press and Hold”.
 *
 * When the timeout is exceeded, the gesture is triggering the
 * [signal@Sit.GestureLongPress::pressed] signal.
 *
 * If the touchpoint is lifted before the timeout passes, or if
 * it drifts too far of the initial press point, the
 * [signal@Sit.GestureLongPress::cancelled] signal will be emitted.
 *
 * How long the timeout is before the ::pressed signal gets emitted is
 * determined by the [property@Sit.Settings:sit-long-press-time] setting.
 * It can be modified by the [property@Sit.GestureLongPress:delay-factor]
 * property.
 */

#include "config.h"
#include "sitgesturelongpress.h"
#include "sitgesturelongpressprivate.h"
#include "sitgestureprivate.h"
#include "sitmarshalers.h"
#include "sitdragsourceprivate.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitpopoverprivate.h"
#include "sitnative.h"

typedef struct _SitGestureLongPressPrivate SitGestureLongPressPrivate;

enum {
  PRESSED,
  CANCELLED,
  N_SIGNALS
};

enum {
  PROP_DELAY_FACTOR = 1,
  LAST_PROP
};

struct _SitGestureLongPressPrivate
{
  double initial_x;
  double initial_y;

  double delay_factor;
  guint timeout_id;
  guint delay;
  guint cancelled : 1;
  guint triggered : 1;
};

static guint signals[N_SIGNALS] = { 0 };
static GParamSpec *props[LAST_PROP] = { NULL, };

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureLongPress, sit_gesture_long_press, SIT_TYPE_GESTURE_SINGLE)

static void
sit_gesture_long_press_init (SitGestureLongPress *gesture)
{
  SitGestureLongPressPrivate *priv = sit_gesture_long_press_get_instance_private (gesture);
  priv->delay_factor = 1.0;
}

static gboolean
sit_gesture_long_press_check (SitGesture *gesture)
{
  SitGestureLongPressPrivate *priv;

  priv = sit_gesture_long_press_get_instance_private (SIT_GESTURE_LONG_PRESS (gesture));

  if (priv->cancelled)
    return FALSE;

  return SIT_GESTURE_CLASS (sit_gesture_long_press_parent_class)->check (gesture);
}

static gboolean
_sit_gesture_long_press_timeout (gpointer user_data)
{
  SitGestureLongPress *gesture = user_data;
  SitGestureLongPressPrivate *priv;
  SitEventSequence *sequence;
  double x, y;

  priv = sit_gesture_long_press_get_instance_private (gesture);
  sequence = sit_gesture_get_last_updated_sequence (SIT_GESTURE (gesture));
  sit_gesture_get_point (SIT_GESTURE (gesture), sequence, &x, &y);

  priv->timeout_id = 0;
  priv->triggered = TRUE;
  if (sequence != NULL)
    {
      SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
      SitNative *native = widget ? sit_widget_get_native (widget) : NULL;

      if (native)
        sit_popover_offer_touch_slide (sit_native_get_surface (native), sequence);
    }
  g_signal_emit (gesture, signals[PRESSED], 0, x, y);

  return G_SOURCE_REMOVE;
}

static void
sit_gesture_long_press_begin (SitGesture       *gesture,
                              SitEventSequence *sequence)
{
  SitGestureLongPressPrivate *priv;
  SitEvent *event;
  SitEventType event_type;
  SitWidget *widget;
  int delay;

  priv = sit_gesture_long_press_get_instance_private (SIT_GESTURE_LONG_PRESS (gesture));
  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (gesture, sequence);

  if (!event)
    return;

  event_type = sit_event_get_event_type (event);

  if (event_type != SIT_BUTTON_PRESS &&
      event_type != SIT_TOUCH_BEGIN)
    return;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  g_object_get (sit_widget_get_settings (widget),
                "sit-long-press-time", &delay,
                NULL);

  delay = (int)(priv->delay_factor * delay);

  sit_gesture_get_point (gesture, sequence,
                         &priv->initial_x, &priv->initial_y);
  priv->timeout_id = g_timeout_add (delay, _sit_gesture_long_press_timeout, gesture);
  sit_source_set_static_name_by_id (priv->timeout_id, "[sit] _sit_gesture_long_press_timeout");
}

static void
sit_gesture_long_press_update (SitGesture       *gesture,
                               SitEventSequence *sequence)
{
  SitGestureLongPressPrivate *priv;
  SitWidget *widget;
  double x, y;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  priv = sit_gesture_long_press_get_instance_private (SIT_GESTURE_LONG_PRESS (gesture));
  sit_gesture_get_point (gesture, sequence, &x, &y);

  if (sit_drag_check_threshold_double (widget, priv->initial_x, priv->initial_y, x, y))
    {
      if (priv->timeout_id)
        {
          g_source_remove (priv->timeout_id);
          priv->timeout_id = 0;
          g_signal_emit (gesture, signals[CANCELLED], 0);
        }

      priv->cancelled = TRUE;
      _sit_gesture_check (gesture);
    }
}

static void
sit_gesture_long_press_end (SitGesture       *gesture,
                            SitEventSequence *sequence)
{
  SitGestureLongPressPrivate *priv;

  priv = sit_gesture_long_press_get_instance_private (SIT_GESTURE_LONG_PRESS (gesture));

  if (priv->timeout_id)
    {
      g_source_remove (priv->timeout_id);
      priv->timeout_id = 0;
      g_signal_emit (gesture, signals[CANCELLED], 0);
    }

  sit_popover_withdraw_touch_slide (sequence);
  priv->cancelled = priv->triggered = FALSE;
}

static void
sit_gesture_long_press_cancel (SitGesture       *gesture,
                               SitEventSequence *sequence)
{
  sit_gesture_long_press_end (gesture, sequence);
  SIT_GESTURE_CLASS (sit_gesture_long_press_parent_class)->cancel (gesture, sequence);
}

static void
sit_gesture_long_press_sequence_state_changed (SitGesture            *gesture,
                                               SitEventSequence      *sequence,
                                               SitEventSequenceState  state)
{
  if (state == SIT_EVENT_SEQUENCE_DENIED)
    sit_gesture_long_press_end (gesture, sequence);
}

static void
sit_gesture_long_press_finalize (GObject *object)
{
  SitGestureLongPressPrivate *priv;

  priv = sit_gesture_long_press_get_instance_private (SIT_GESTURE_LONG_PRESS (object));

  if (priv->timeout_id)
    g_source_remove (priv->timeout_id);

  G_OBJECT_CLASS (sit_gesture_long_press_parent_class)->finalize (object);
}

static void
sit_gesture_long_press_get_property (GObject    *object,
                                     guint       property_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  switch (property_id)
    {
    case PROP_DELAY_FACTOR:
      g_value_set_double (value, sit_gesture_long_press_get_delay_factor (SIT_GESTURE_LONG_PRESS (object)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_gesture_long_press_set_property (GObject      *object,
                                     guint         property_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  switch (property_id)
    {
    case PROP_DELAY_FACTOR:
      sit_gesture_long_press_set_delay_factor (SIT_GESTURE_LONG_PRESS (object),
                                               g_value_get_double (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_gesture_long_press_class_init (SitGestureLongPressClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (klass);

  object_class->finalize = sit_gesture_long_press_finalize;
  object_class->get_property = sit_gesture_long_press_get_property;
  object_class->set_property = sit_gesture_long_press_set_property;

  gesture_class->check = sit_gesture_long_press_check;
  gesture_class->begin = sit_gesture_long_press_begin;
  gesture_class->update = sit_gesture_long_press_update;
  gesture_class->end = sit_gesture_long_press_end;
  gesture_class->cancel = sit_gesture_long_press_cancel;
  gesture_class->sequence_state_changed = sit_gesture_long_press_sequence_state_changed;

  /**
   * SitGestureLongPress:delay-factor:
   *
   * Factor by which to modify the default timeout.
   */
  props[PROP_DELAY_FACTOR] =
    g_param_spec_double ("delay-factor", NULL, NULL,
                         0.5, 2.0, 1.0,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  /**
   * SitGestureLongPress::pressed:
   * @gesture: the object which received the signal
   * @x: the X coordinate where the press happened, relative to the widget allocation
   * @y: the Y coordinate where the press happened, relative to the widget allocation
   *
   * Emitted whenever a press goes unmoved/unreleased longer than
   * what the SIT defaults tell.
   */
  signals[PRESSED] =
    g_signal_new (I_("pressed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureLongPressClass, pressed),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[PRESSED],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);

  /**
   * SitGestureLongPress::cancelled:
   * @gesture: the object which received the signal
   *
   * Emitted whenever a press moved too far, or was released
   * before [signal@Sit.GestureLongPress::pressed] happened.
   */
  signals[CANCELLED] =
    g_signal_new (I_("cancelled"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureLongPressClass, cancelled),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 0);
}

/**
 * sit_gesture_long_press_new:
 *
 * Returns a newly created `SitGesture` that recognizes long presses.
 *
 * Returns: a newly created `SitGestureLongPress`.
 */
SitGesture *
sit_gesture_long_press_new (void)
{
  return g_object_new (SIT_TYPE_GESTURE_LONG_PRESS,
                       NULL);
}

/**
 * sit_gesture_long_press_set_delay_factor:
 * @gesture: A `SitGestureLongPress`
 * @delay_factor: The delay factor to apply
 *
 * Applies the given delay factor.
 *
 * The default long press time will be multiplied by this value.
 * Valid values are in the range [0.5..2.0].
 */
void
sit_gesture_long_press_set_delay_factor (SitGestureLongPress *gesture,
                                         double               delay_factor)
{
  SitGestureLongPressPrivate *priv = sit_gesture_long_press_get_instance_private (gesture);

  g_return_if_fail (SIT_IS_GESTURE_LONG_PRESS (gesture));
  g_return_if_fail (delay_factor >= 0.5);
  g_return_if_fail (delay_factor <= 2.0);

  if (delay_factor == priv->delay_factor)
    return;

  priv->delay_factor = delay_factor;

  g_object_notify_by_pspec (G_OBJECT (gesture), props[PROP_DELAY_FACTOR]);
}

/**
 * sit_gesture_long_press_get_delay_factor:
 * @gesture: A `SitGestureLongPress`
 *
 * Returns the delay factor.
 *
 * Returns: the delay factor
 */
double
sit_gesture_long_press_get_delay_factor (SitGestureLongPress *gesture)
{
  SitGestureLongPressPrivate *priv = sit_gesture_long_press_get_instance_private (gesture);

  g_return_val_if_fail (SIT_IS_GESTURE_LONG_PRESS (gesture), 0);

  return priv->delay_factor;
}
