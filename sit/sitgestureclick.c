/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Red Hat, Inc.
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
 * SitGestureClick:
 *
 * Recognizes click gestures.
 *
 * It is able to recognize multiple clicks on a nearby zone, which
 * can be listened for through the [signal@Sit.GestureClick::pressed]
 * signal. Whenever time or distance between clicks exceed the SIT
 * defaults, [signal@Sit.GestureClick::stopped] is emitted, and the
 * click counter is reset.
 */

#include "config.h"
#include "sitgestureprivate.h"
#include "sitgestureclick.h"
#include "sitgestureclickprivate.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitpopoverprivate.h"
#include "sitnative.h"

typedef struct _SitGestureClickPrivate SitGestureClickPrivate;

struct _SitGestureClickPrivate
{
  SitDevice *current_device;
  double initial_press_x;
  double initial_press_y;
  guint double_click_timeout_id;
  guint n_presses;
  guint n_release;
  guint current_button;
  guint hold_timeout_id;
  guint holding : 1;
  guint hold_fired : 1;
};

enum {
  PRESSED,
  RELEASED,
  STOPPED,
  UNPAIRED_RELEASE,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureClick, sit_gesture_click, SIT_TYPE_GESTURE_SINGLE)

static void
sit_gesture_click_finalize (GObject *object)
{
  SitGestureClickPrivate *priv;
  SitGestureClick *gesture;

  gesture = SIT_GESTURE_CLICK (object);
  priv = sit_gesture_click_get_instance_private (gesture);

  if (priv->double_click_timeout_id)
    {
      g_source_remove (priv->double_click_timeout_id);
      priv->double_click_timeout_id = 0;
    }

  g_clear_handle_id (&priv->hold_timeout_id, g_source_remove);

  G_OBJECT_CLASS (sit_gesture_click_parent_class)->finalize (object);
}

static gboolean
sit_gesture_click_check (SitGesture *gesture)
{
  SitGestureClick *click;
  SitGestureClickPrivate *priv;
  GList *sequences;
  gboolean active;

  click = SIT_GESTURE_CLICK (gesture);
  priv = sit_gesture_click_get_instance_private (click);
  sequences = sit_gesture_get_sequences (gesture);

  active = g_list_length (sequences) == 1 || priv->double_click_timeout_id;
  g_list_free (sequences);

  return active;
}

static void
_sit_gesture_click_stop (SitGestureClick *gesture)
{
  SitGestureClickPrivate *priv;

  priv = sit_gesture_click_get_instance_private (gesture);

  g_clear_handle_id (&priv->hold_timeout_id, g_source_remove);
  if (priv->holding)
    sit_popover_withdraw_touch_slide (sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture)));
  priv->holding = FALSE;
  priv->hold_fired = FALSE;

  if (priv->n_presses == 0)
    return;

  priv->current_device = NULL;
  priv->current_button = 0;
  priv->n_presses = 0;
  g_signal_emit (gesture, signals[STOPPED], 0);
  _sit_gesture_check (SIT_GESTURE (gesture));
}

static gboolean
_double_click_timeout_cb (gpointer user_data)
{
  SitGestureClick *gesture = user_data;
  SitGestureClickPrivate *priv;

  priv = sit_gesture_click_get_instance_private (gesture);
  priv->double_click_timeout_id = 0;
  _sit_gesture_click_stop (gesture);

  return FALSE;
}

static gboolean
_hold_timeout_cb (gpointer user_data)
{
  SitGestureClick *click = user_data;
  SitGesture *gesture = SIT_GESTURE (click);
  SitGestureClickPrivate *priv;
  SitEventSequence *current;
  double x, y;

  priv = sit_gesture_click_get_instance_private (click);
  priv->hold_timeout_id = 0;
  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (click));

  if (!sit_gesture_handles_sequence (gesture, current) ||
      !sit_gesture_get_point (gesture, current, &x, &y))
    return G_SOURCE_REMOVE;

  priv->hold_fired = TRUE;
  priv->n_presses = 1;
  priv->n_release = 1;
  g_object_ref (click);
  {
    SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (click));
    SitNative *native = widget ? sit_widget_get_native (widget) : NULL;

    if (native)
      sit_popover_offer_touch_slide (sit_native_get_surface (native), current);
  }
  g_signal_emit (click, signals[PRESSED], 0, 1, x, y);

  if (priv->hold_fired &&
      sit_gesture_handles_sequence (gesture, current) &&
      sit_gesture_get_sequence_state (gesture, current) == SIT_EVENT_SEQUENCE_NONE)
    sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_CLAIMED);

  g_object_unref (click);

  return G_SOURCE_REMOVE;
}

static void
_sit_gesture_click_begin_hold (SitGestureClick  *click,
                               SitDevice        *device,
                               SitEventSequence *current)
{
  SitGestureClickPrivate *priv;
  SitWidget *widget;
  guint delay;

  priv = sit_gesture_click_get_instance_private (click);
  _sit_gesture_click_stop (click);
  g_clear_handle_id (&priv->double_click_timeout_id, g_source_remove);

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (click));
  g_object_get (sit_widget_get_settings (widget), "sit-long-press-time", &delay, NULL);

  priv->current_device = device;
  priv->current_button = SIT_BUTTON_SECONDARY;
  sit_gesture_get_point (SIT_GESTURE (click), current,
                         &priv->initial_press_x, &priv->initial_press_y);
  priv->holding = TRUE;
  priv->hold_fired = FALSE;
  priv->hold_timeout_id = g_timeout_add (delay, _hold_timeout_cb, click);
  sit_source_set_static_name_by_id (priv->hold_timeout_id, "[sit] _hold_timeout_cb");
}

static void
_sit_gesture_click_update_timeout (SitGestureClick *gesture)
{
  SitGestureClickPrivate *priv;
  guint double_click_time;
  SitSettings *settings;
  SitWidget *widget;

  priv = sit_gesture_click_get_instance_private (gesture);

  if (priv->double_click_timeout_id)
    g_source_remove (priv->double_click_timeout_id);

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  settings = sit_widget_get_settings (widget);
  g_object_get (settings, "sit-double-click-time", &double_click_time, NULL);

  priv->double_click_timeout_id = g_timeout_add (double_click_time, _double_click_timeout_cb, gesture);
  sit_source_set_static_name_by_id (priv->double_click_timeout_id, "[sit] _double_click_timeout_cb");
}

static gboolean
_sit_gesture_click_check_within_threshold (SitGestureClick *gesture,
                                           const char      *setting,
                                           double           x,
                                           double           y)
{
  SitGestureClickPrivate *priv;
  guint double_click_distance;
  SitSettings *settings;
  SitWidget *widget;

  priv = sit_gesture_click_get_instance_private (gesture);

  if (priv->n_presses == 0)
    return TRUE;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  settings = sit_widget_get_settings (widget);
  g_object_get (settings, setting, &double_click_distance, NULL);

  if (ABS (priv->initial_press_x - x) < double_click_distance &&
      ABS (priv->initial_press_y - y) < double_click_distance)
    return TRUE;

  return FALSE;
}

static void
sit_gesture_click_begin (SitGesture       *gesture,
                         SitEventSequence *sequence)
{
  SitGestureClick *click;
  SitGestureClickPrivate *priv;
  guint n_presses, button = 1;
  SitEventSequence *current;
  SitEvent *event;
  SitEventType event_type;
  SitDevice *device;
  double x, y;

  if (!sit_gesture_handles_sequence (gesture, sequence))
    return;

  click = SIT_GESTURE_CLICK (gesture);
  priv = sit_gesture_click_get_instance_private (click);
  event = sit_gesture_get_last_event (gesture, sequence);
  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  device = sit_event_get_device (event);
  event_type = sit_event_get_event_type (event);

  if (event_type == SIT_BUTTON_PRESS)
    button = sit_button_event_get_button (event);
  else if (event_type == SIT_TOUCH_BEGIN &&
           sit_gesture_single_get_button (SIT_GESTURE_SINGLE (gesture)) == SIT_BUTTON_SECONDARY)
    {
      _sit_gesture_click_begin_hold (click, device, current);
      return;
    }
  else if (event_type == SIT_TOUCH_BEGIN)
    button = 1;
  else
    return;

  /* Reset the gesture if the button number changes mid-recognition */
  if (priv->n_presses > 0 &&
      priv->current_button != button)
    _sit_gesture_click_stop (click);

  /* Reset also if the device changed */
  if (priv->current_device && priv->current_device != device)
    _sit_gesture_click_stop (click);

  priv->current_device = device;
  priv->current_button = button;
  _sit_gesture_click_update_timeout (click);
  sit_gesture_get_point (gesture, current, &x, &y);

  if (sit_device_get_source (priv->current_device) == SIT_SOURCE_MOUSE &&
      !_sit_gesture_click_check_within_threshold (click, "sit-double-click-distance", x, y))
    _sit_gesture_click_stop (click);

  /* Increment later the real counter, just if the gesture is
   * reset on the pressed handler */
  n_presses = priv->n_release = priv->n_presses + 1;

  g_signal_emit (gesture, signals[PRESSED], 0, n_presses, x, y);

  if (priv->n_presses == 0)
    {
      priv->initial_press_x = x;
      priv->initial_press_y = y;
    }

  priv->n_presses++;
}

static void
sit_gesture_click_update (SitGesture       *gesture,
                          SitEventSequence *sequence)
{
  SitGestureClick *click;
  SitGestureClickPrivate *priv;
  SitEventSequence *current;
  double x, y;

  click = SIT_GESTURE_CLICK (gesture);
  priv = sit_gesture_click_get_instance_private (click);
  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  sit_gesture_get_point (gesture, current, &x, &y);

  if (priv->holding && !priv->hold_fired)
    {
      guint threshold;

      double slop;

      g_object_get (sit_widget_get_settings (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture))),
                    "sit-dnd-drag-threshold", &threshold, NULL);
      slop = threshold * 1.5;
      if (hypot (priv->initial_press_x - x, priv->initial_press_y - y) > slop)
        {
          _sit_gesture_click_stop (click);
          sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
        }
      return;
    }

  if (!_sit_gesture_click_check_within_threshold (click, "sit-dnd-drag-threshold", x, y))
    _sit_gesture_click_stop (click);
}

static void
sit_gesture_click_end (SitGesture       *gesture,
                       SitEventSequence *sequence)
{
  SitGestureClick *click;
  SitGestureClickPrivate *priv;
  SitEventSequence *current;
  double x, y;
  gboolean interpreted;
  SitEventSequenceState state;

  click = SIT_GESTURE_CLICK (gesture);
  priv = sit_gesture_click_get_instance_private (click);
  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  interpreted = sit_gesture_get_point (gesture, current, &x, &y);
  state = sit_gesture_get_sequence_state (gesture, current);

  if (priv->holding)
    {
      gboolean fired = priv->hold_fired;

      g_clear_handle_id (&priv->hold_timeout_id, g_source_remove);
      priv->holding = FALSE;
      priv->hold_fired = FALSE;
      if (fired && current == sequence && state != SIT_EVENT_SEQUENCE_DENIED && interpreted)
        g_signal_emit (gesture, signals[RELEASED], 0, priv->n_release, x, y);
      priv->n_release = 0;
      _sit_gesture_click_stop (click);
      return;
    }

  if (current == sequence && state != SIT_EVENT_SEQUENCE_DENIED && interpreted)
    g_signal_emit (gesture, signals[RELEASED], 0, priv->n_release, x, y);

  priv->n_release = 0;
}

static void
sit_gesture_click_cancel (SitGesture       *gesture,
                          SitEventSequence *sequence)
{
  _sit_gesture_click_stop (SIT_GESTURE_CLICK (gesture));
  SIT_GESTURE_CLASS (sit_gesture_click_parent_class)->cancel (gesture, sequence);
}

static void
sit_gesture_click_reset (SitEventController *controller)
{
  _sit_gesture_click_stop (SIT_GESTURE_CLICK (controller));
  SIT_EVENT_CONTROLLER_CLASS (sit_gesture_click_parent_class)->reset (controller);
}

static gboolean
sit_gesture_click_handle_event (SitEventController *controller,
                                SitEvent           *event,
                                double              x,
                                double              y)
{
  SitEventControllerClass *parent_controller;
  SitGestureClickPrivate *priv;
  SitEventSequence *sequence;
  guint button;

  priv = sit_gesture_click_get_instance_private (SIT_GESTURE_CLICK (controller));
  parent_controller = SIT_EVENT_CONTROLLER_CLASS (sit_gesture_click_parent_class);
  sequence = sit_event_get_event_sequence (event);

  if (priv->n_presses == 0 &&
      !sit_gesture_handles_sequence (SIT_GESTURE (controller), sequence) &&
      (sit_event_get_event_type (event) == SIT_BUTTON_RELEASE ||
       sit_event_get_event_type (event) == SIT_TOUCH_END))
    {
      if (sit_event_get_event_type (event) == SIT_BUTTON_RELEASE)
        button = sit_button_event_get_button (event);
      else
        button = 0;
      g_signal_emit (controller, signals[UNPAIRED_RELEASE], 0,
                     x, y, button, sequence);
    }

  return parent_controller->handle_event (controller, event, x, y);
}

static void
sit_gesture_click_class_init (SitGestureClickClass *klass)
{
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (klass);

  object_class->finalize = sit_gesture_click_finalize;

  gesture_class->check = sit_gesture_click_check;
  gesture_class->begin = sit_gesture_click_begin;
  gesture_class->update = sit_gesture_click_update;
  gesture_class->end = sit_gesture_click_end;
  gesture_class->cancel = sit_gesture_click_cancel;

  controller_class->reset = sit_gesture_click_reset;
  controller_class->handle_event = sit_gesture_click_handle_event;

  /**
   * SitGestureClick::pressed:
   * @gesture: the object which received the signal
   * @n_press: how many touch/button presses happened with this one
   * @x: The X coordinate, in widget allocation coordinates
   * @y: The Y coordinate, in widget allocation coordinates
   *
   * Emitted whenever a button or touch press happens.
   */
  signals[PRESSED] =
    g_signal_new (I_("pressed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClickClass, pressed),
                  NULL, NULL,
                  _sit_marshal_VOID__INT_DOUBLE_DOUBLE,
                  G_TYPE_NONE, 3, G_TYPE_INT,
                  G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[PRESSED],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__INT_DOUBLE_DOUBLEv);

  /**
   * SitGestureClick::released:
   * @gesture: the object which received the signal
   * @n_press: number of press that is paired with this release
   * @x: The X coordinate, in widget allocation coordinates
   * @y: The Y coordinate, in widget allocation coordinates
   *
   * Emitted when a button or touch is released.
   *
   * @n_press will report the number of press that is paired to
   * this event, note that [signal@Sit.GestureClick::stopped] may
   * have been emitted between the press and its release, @n_press
   * will only start over at the next press.
   */
  signals[RELEASED] =
    g_signal_new (I_("released"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClickClass, released),
                  NULL, NULL,
                  _sit_marshal_VOID__INT_DOUBLE_DOUBLE,
                  G_TYPE_NONE, 3, G_TYPE_INT,
                  G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[RELEASED],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__INT_DOUBLE_DOUBLEv);

  /**
   * SitGestureClick::stopped:
   * @gesture: the object which received the signal
   *
   * Emitted whenever any time/distance threshold has been exceeded.
   */
  signals[STOPPED] =
    g_signal_new (I_("stopped"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClickClass, stopped),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitGestureClick::unpaired-release
   * @gesture: the object which received the signal
   * @x: X coordinate of the event
   * @y: Y coordinate of the event
   * @button: Button being released
   * @sequence: (nullable): Sequence being released
   *
   * Emitted whenever the gesture receives a release
   * event that had no previous corresponding press.
   *
   * Due to implicit grabs, this can only happen on situations
   * where input is grabbed elsewhere mid-press or the pressed
   * widget voluntarily relinquishes its implicit grab.
   */
  signals[UNPAIRED_RELEASE] =
    g_signal_new (I_("unpaired-release"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE_UINT_BOXED,
                  G_TYPE_NONE, 4,
                  G_TYPE_DOUBLE, G_TYPE_DOUBLE,
                  G_TYPE_UINT, SIT_TYPE_EVENT_SEQUENCE);
  g_signal_set_va_marshaller (signals[UNPAIRED_RELEASE],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLE_UINT_BOXEDv);
}

static void
sit_gesture_click_init (SitGestureClick *gesture)
{
}

/**
 * sit_gesture_click_new:
 *
 * Returns a newly created `SitGesture` that recognizes
 * single and multiple presses.
 *
 * Returns: a newly created `SitGestureClick`
 **/
SitGesture *
sit_gesture_click_new (void)
{
  return g_object_new (SIT_TYPE_GESTURE_CLICK, NULL);
}
