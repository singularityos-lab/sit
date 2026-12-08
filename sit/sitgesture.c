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
 * SitGesture:
 *
 * The base class for gesture recognition.
 *
 * Although `SitGesture` is quite generalized to serve as a base for
 * multi-touch gestures, it is suitable to implement single-touch and
 * pointer-based gestures (using the special %NULL `SitEventSequence`
 * value for these).
 *
 * The number of touches that a `SitGesture` need to be recognized is
 * controlled by the [property@Sit.Gesture:n-points] property, if a
 * gesture is keeping track of less or more than that number of sequences,
 * it won't check whether the gesture is recognized.
 *
 * As soon as the gesture has the expected number of touches, it will check
 * regularly if it is recognized, the criteria to consider a gesture as
 * "recognized" is left to `SitGesture` subclasses.
 *
 * A recognized gesture will then emit the following signals:
 *
 * - [signal@Sit.Gesture::begin] when the gesture is recognized.
 * - [signal@Sit.Gesture::update], whenever an input event is processed.
 * - [signal@Sit.Gesture::end] when the gesture is no longer recognized.
 *
 * ## Event propagation
 *
 * In order to receive events, a gesture needs to set a propagation phase
 * through [method@Sit.EventController.set_propagation_phase].
 *
 * In the capture phase, events are propagated from the toplevel down
 * to the target widget, and gestures that are attached to containers
 * above the widget get a chance to interact with the event before it
 * reaches the target.
 *
 * In the bubble phase, events are propagated up from the target widget
 * to the toplevel, and gestures that are attached to containers above
 * the widget get a chance to interact with events that have not been
 * handled yet.
 *
 * ## States of a sequence
 *
 * Whenever input interaction happens, a single event may trigger a cascade
 * of `SitGesture`s, both across the parents of the widget receiving the
 * event and in parallel within an individual widget. It is a responsibility
 * of the widgets using those gestures to set the state of touch sequences
 * accordingly in order to enable cooperation of gestures around the
 * `SitEventSequence`s triggering those.
 *
 * Within a widget, gestures can be grouped through [method@Sit.Gesture.group].
 * Grouped gestures synchronize the state of sequences, so calling
 * [method@Sit.Gesture.set_state] on one will effectively propagate
 * the state throughout the group.
 *
 * By default, all sequences start out in the %SIT_EVENT_SEQUENCE_NONE state,
 * sequences in this state trigger the gesture event handler, but event
 * propagation will continue unstopped by gestures.
 *
 * If a sequence enters into the %SIT_EVENT_SEQUENCE_DENIED state, the gesture
 * group will effectively ignore the sequence, letting events go unstopped
 * through the gesture, but the "slot" will still remain occupied while
 * the touch is active.
 *
 * If a sequence enters in the %SIT_EVENT_SEQUENCE_CLAIMED state, the gesture
 * group will grab all interaction on the sequence, by:
 *
 * - Setting the same sequence to %SIT_EVENT_SEQUENCE_DENIED on every other
 *   gesture group within the widget, and every gesture on parent widgets
 *   in the propagation chain.
 * - Emitting [signal@Sit.Gesture::cancel] on every gesture in widgets
 *   underneath in the propagation chain.
 * - Stopping event propagation after the gesture group handles the event.
 *
 * Note: if a sequence is set early to %SIT_EVENT_SEQUENCE_CLAIMED on
 * %SIT_TOUCH_BEGIN/%SIT_BUTTON_PRESS (so those events are captured before
 * reaching the event widget, this implies %SIT_PHASE_CAPTURE), one similar
 * event will be emulated if the sequence changes to %SIT_EVENT_SEQUENCE_DENIED.
 * This way event coherence is preserved before event propagation is unstopped
 * again.
 *
 * Sequence states can't be changed freely.
 * See [method@Sit.Gesture.set_state] to know about the possible
 * lifetimes of a `SitEventSequence`.
 *
 * ## Touchpad gestures
 *
 * On the platforms that support it, `SitGesture` will handle transparently
 * touchpad gesture events. The only precautions users of `SitGesture` should
 * do to enable this support are:
 *
 * - If the gesture has %SIT_PHASE_NONE, ensuring events of type
 *   %SIT_TOUCHPAD_SWIPE and %SIT_TOUCHPAD_PINCH are handled by the `SitGesture`
 */

#include "config.h"
#include "sitgesture.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollerprivate.h"
#include "sitgestureprivate.h"
#include "sittypebuiltins.h"
#include "sitprivate.h"
#include "sitmain.h"
#include "sitmarshalers.h"
#include "sitnative.h"

typedef struct _SitGesturePrivate SitGesturePrivate;
typedef struct _PointData PointData;

enum {
  PROP_N_POINTS = 1,
};

enum {
  BEGIN,
  END,
  UPDATE,
  CANCEL,
  SEQUENCE_STATE_CHANGED,
  N_SIGNALS
};

struct _PointData
{
  SitEvent *event;
  SitWidget *target;
  double widget_x;
  double widget_y;

  /* Acummulators for touchpad events */
  double accum_dx;
  double accum_dy;

  guint press_handled : 1;
  guint state : 2;
};

struct _SitGesturePrivate
{
  GHashTable *points;
  SitEventSequence *last_sequence;
  SitDevice *device;
  GList *group_link;
  guint n_points;
  guint recognized : 1;
  guint touchpad : 1;
};

static guint signals[N_SIGNALS] = { 0 };

#define BUTTONS_MASK (SIT_BUTTON1_MASK | SIT_BUTTON2_MASK | SIT_BUTTON3_MASK)

#define EVENT_IS_TOUCHPAD_GESTURE(e) (sit_event_get_event_type (e) == SIT_TOUCHPAD_SWIPE || \
                                      sit_event_get_event_type (e) == SIT_TOUCHPAD_PINCH || \
                                      sit_event_get_event_type (e) == SIT_TOUCHPAD_HOLD)

GList * _sit_gesture_get_group_link (SitGesture *gesture);

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitGesture, sit_gesture, SIT_TYPE_EVENT_CONTROLLER)

static void
sit_gesture_get_property (GObject    *object,
                          guint       prop_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  SitGesturePrivate *priv = sit_gesture_get_instance_private (SIT_GESTURE (object));

  switch (prop_id)
    {
    case PROP_N_POINTS:
      g_value_set_uint (value, priv->n_points);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_gesture_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  SitGesturePrivate *priv = sit_gesture_get_instance_private (SIT_GESTURE (object));

  switch (prop_id)
    {
    case PROP_N_POINTS:
      priv->n_points = g_value_get_uint (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_gesture_finalize (GObject *object)
{
  SitGesture *gesture = SIT_GESTURE (object);
  SitGesturePrivate *priv = sit_gesture_get_instance_private (gesture);

  sit_gesture_ungroup (gesture);
  g_list_free (priv->group_link);

  g_hash_table_destroy (priv->points);

  G_OBJECT_CLASS (sit_gesture_parent_class)->finalize (object);
}

static guint
_sit_gesture_get_n_touchpad_points (SitGesture *gesture,
                                    gboolean    only_active)
{
  SitGesturePrivate *priv;
  PointData *data;
  SitEventType event_type;
  SitTouchpadGesturePhase phase = 0;
  guint n_fingers = 0;

  priv = sit_gesture_get_instance_private (gesture);

  if (!priv->touchpad)
    return 0;

  data = g_hash_table_lookup (priv->points, priv->last_sequence);

  if (!data)
    return 0;

  event_type = sit_event_get_event_type (data->event);

  if (EVENT_IS_TOUCHPAD_GESTURE (data->event))
    {
      phase = sit_touchpad_event_get_gesture_phase (data->event);
      n_fingers = sit_touchpad_event_get_n_fingers (data->event);
    }

  if (only_active &&
      (data->state == SIT_EVENT_SEQUENCE_DENIED ||
       (event_type == SIT_TOUCHPAD_SWIPE && phase == SIT_TOUCHPAD_GESTURE_PHASE_END) ||
       (event_type == SIT_TOUCHPAD_PINCH && phase == SIT_TOUCHPAD_GESTURE_PHASE_END) ||
       (event_type == SIT_TOUCHPAD_HOLD && phase == SIT_TOUCHPAD_GESTURE_PHASE_END)))
    return 0;

  return n_fingers;
}

static guint
_sit_gesture_get_n_touch_points (SitGesture *gesture,
                                 gboolean    only_active)
{
  SitGesturePrivate *priv;
  GHashTableIter iter;
  guint n_points = 0;
  PointData *data;
  SitEventType event_type;

  priv = sit_gesture_get_instance_private (gesture);
  g_hash_table_iter_init (&iter, priv->points);

  while (g_hash_table_iter_next (&iter, NULL, (gpointer *) &data))
    {
      event_type = sit_event_get_event_type (data->event);

      if (only_active &&
          (data->state == SIT_EVENT_SEQUENCE_DENIED ||
           event_type == SIT_TOUCH_END ||
           event_type == SIT_BUTTON_RELEASE))
        continue;

      n_points++;
    }

  return n_points;
}

static guint
_sit_gesture_get_n_physical_points (SitGesture *gesture,
                                    gboolean    only_active)
{
  SitGesturePrivate *priv;

  priv = sit_gesture_get_instance_private (gesture);

  if (priv->touchpad)
    return _sit_gesture_get_n_touchpad_points (gesture, only_active);
  else
    return _sit_gesture_get_n_touch_points (gesture, only_active);
}

static gboolean
sit_gesture_check_impl (SitGesture *gesture)
{
  SitGesturePrivate *priv;
  guint n_points;

  priv = sit_gesture_get_instance_private (gesture);
  n_points = _sit_gesture_get_n_physical_points (gesture, TRUE);

  return n_points == priv->n_points;
}

static void
_sit_gesture_set_recognized (SitGesture       *gesture,
                             gboolean          recognized,
                             SitEventSequence *sequence)
{
  SitGesturePrivate *priv;

  priv = sit_gesture_get_instance_private (gesture);

  if (priv->recognized == recognized)
    return;

  priv->recognized = recognized;

  if (recognized)
    g_signal_emit (gesture, signals[BEGIN], 0, sequence);
  else
    g_signal_emit (gesture, signals[END], 0, sequence);
}

static gboolean
_sit_gesture_do_check (SitGesture *gesture)
{
  SitGestureClass *gesture_class;
  gboolean retval = FALSE;

  gesture_class = SIT_GESTURE_GET_CLASS (gesture);

  if (!gesture_class->check)
    return retval;

  retval = gesture_class->check (gesture);
  return retval;
}

static gboolean
_sit_gesture_has_matching_touchpoints (SitGesture *gesture)
{
  SitGesturePrivate *priv = sit_gesture_get_instance_private (gesture);
  guint active_n_points, current_n_points;

  current_n_points = _sit_gesture_get_n_physical_points (gesture, FALSE);
  active_n_points = _sit_gesture_get_n_physical_points (gesture, TRUE);

  return (active_n_points == priv->n_points &&
          current_n_points == priv->n_points);
}

static gboolean
_sit_gesture_check_recognized (SitGesture       *gesture,
                               SitEventSequence *sequence)
{
  SitGesturePrivate *priv = sit_gesture_get_instance_private (gesture);
  gboolean has_matching_touchpoints;

  has_matching_touchpoints = _sit_gesture_has_matching_touchpoints (gesture);

  if (priv->recognized && !has_matching_touchpoints)
    _sit_gesture_set_recognized (gesture, FALSE, sequence);
  else if (!priv->recognized && has_matching_touchpoints &&
           _sit_gesture_do_check (gesture))
    _sit_gesture_set_recognized (gesture, TRUE, sequence);

  return priv->recognized;
}

static void
_update_touchpad_deltas (PointData *data)
{
  SitEvent *event = data->event;
  SitTouchpadGesturePhase phase;
  double dx = 0;
  double dy = 0;

  if (!event)
    return;

  if (EVENT_IS_TOUCHPAD_GESTURE (event))
    {
      phase = sit_touchpad_event_get_gesture_phase (event);

      if (sit_event_get_event_type (event) != SIT_TOUCHPAD_HOLD)
        sit_touchpad_event_get_deltas (event, &dx, &dy);

      if (phase == SIT_TOUCHPAD_GESTURE_PHASE_BEGIN)
        data->accum_dx = data->accum_dy = 0;
      else if (phase == SIT_TOUCHPAD_GESTURE_PHASE_UPDATE)
        {
          data->accum_dx += dx;
          data->accum_dy += dy;
        }
    }
}

static SitEventSequenceState
sit_gesture_get_group_state (SitGesture       *gesture,
                             SitEventSequence *sequence)
{
  SitEventSequenceState state = SIT_EVENT_SEQUENCE_NONE;
  GList *group_elem;

  group_elem = g_list_first (_sit_gesture_get_group_link (gesture));

  for (; group_elem; group_elem = group_elem->next)
    {
      if (group_elem->data == gesture)
        continue;
      if (!sit_gesture_handles_sequence (group_elem->data, sequence))
        continue;

      state = sit_gesture_get_sequence_state (group_elem->data, sequence);
      break;
    }

  return state;
}

static gboolean
_sit_gesture_update_point (SitGesture     *gesture,
                           SitEvent       *event,
                           SitWidget      *target,
                           double          x,
                           double          y,
                           gboolean        add)
{
  SitEventSequence *sequence;
  SitGesturePrivate *priv;
  SitDevice *device;
  gboolean existed, touchpad;
  PointData *data;

  device = sit_event_get_device (event);

  if (!device)
    return FALSE;

  priv = sit_gesture_get_instance_private (gesture);
  touchpad = EVENT_IS_TOUCHPAD_GESTURE (event);

  if (add)
    {
      /* If the event happens with the wrong device, or
       * on the wrong window, ignore.
       */
      if (priv->device && priv->device != device)
        return FALSE;

      /* Make touchpad and touchscreen gestures mutually exclusive */
      if (touchpad && g_hash_table_size (priv->points) > 0)
        return FALSE;
      else if (!touchpad && priv->touchpad)
        return FALSE;
    }
  else if (!priv->device)
    return FALSE;

  sequence = sit_event_get_event_sequence (event);
  existed = g_hash_table_lookup_extended (priv->points, sequence,
                                          NULL, (gpointer *) &data);
  if (!existed)
    {
      if (!add)
        return FALSE;

      if (g_hash_table_size (priv->points) == 0)
        {
          priv->device = device;
          priv->touchpad = touchpad;
        }

      data = g_new0 (PointData, 1);
      g_hash_table_insert (priv->points, sequence, data);
    }

  if (data->event)
    sit_event_unref (data->event);

  data->event = sit_event_ref ((SitEvent *)event);
  g_set_object (&data->target, target);
  _update_touchpad_deltas (data);
  data->widget_x = x + data->accum_dx;
  data->widget_y = y + data->accum_dy;

  if (!existed)
    {
      SitEventSequenceState state;

      /* Deny the sequence right away if the expected
       * number of points is exceeded, so this sequence
       * can be tracked with sit_gesture_handles_sequence().
       *
       * Otherwise, make the sequence inherit the same state
       * from other gestures in the same group.
       */
      if (_sit_gesture_get_n_physical_points (gesture, FALSE) > priv->n_points)
        state = SIT_EVENT_SEQUENCE_DENIED;
      else
        state = sit_gesture_get_group_state (gesture, sequence);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      sit_gesture_set_sequence_state (gesture, sequence, state);
G_GNUC_END_IGNORE_DEPRECATIONS
    }

  return TRUE;
}

static void
_sit_gesture_check_empty (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  priv = sit_gesture_get_instance_private (gesture);

  if (g_hash_table_size (priv->points) == 0)
    {
      priv->device = NULL;
      priv->touchpad = FALSE;
    }
}

static void
_sit_gesture_remove_point (SitGesture     *gesture,
                           SitEvent       *event)
{
  SitEventSequence *sequence;
  SitGesturePrivate *priv;
  SitDevice *device;

  sequence = sit_event_get_event_sequence (event);
  device = sit_event_get_device (event);
  priv = sit_gesture_get_instance_private (gesture);

  if (priv->device != device)
    return;

  g_hash_table_remove (priv->points, sequence);
  _sit_gesture_check_empty (gesture);
}

static void
_sit_gesture_cancel_all (SitGesture *gesture)
{
  SitEventSequence *sequence;
  SitGesturePrivate *priv;
  GHashTableIter iter;

  priv = sit_gesture_get_instance_private (gesture);
  g_hash_table_iter_init (&iter, priv->points);

  while (g_hash_table_iter_next (&iter, (gpointer*) &sequence, NULL))
    {
      g_signal_emit (gesture, signals[CANCEL], 0, sequence);
      g_hash_table_iter_remove (&iter);
      _sit_gesture_check_recognized (gesture, sequence);
    }

  _sit_gesture_check_empty (gesture);
}

static gboolean
gesture_within_surface (SitGesture *gesture,
                        SitSurface  *surface)
{
  SitWidget *widget;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  return surface == sit_native_get_surface (sit_widget_get_native (widget));
}

static gboolean
sit_gesture_filter_event (SitEventController *controller,
                          SitEvent           *event)
{
  /* Even though SitGesture handles these events, we want
   * touchpad gestures disabled by default, it will be
   * subclasses which punch the holes in for the events
   * they can possibly handle.
   */
  if (EVENT_IS_TOUCHPAD_GESTURE (event))
    return FALSE;

  return SIT_EVENT_CONTROLLER_CLASS (sit_gesture_parent_class)->filter_event (controller, event);
}

static gboolean
sit_gesture_handle_event (SitEventController *controller,
                          SitEvent           *event,
                          double              x,
                          double              y)
{
  SitGesture *gesture = SIT_GESTURE (controller);
  SitEventSequence *sequence;
  SitGesturePrivate *priv;
  SitDevice *source_device;
  gboolean was_recognized;
  SitEventType event_type;
  SitTouchpadGesturePhase phase = 0;
  SitModifierType state;
  SitWidget *target;

  source_device = sit_event_get_device (event);

  if (!source_device)
    return FALSE;

  priv = sit_gesture_get_instance_private (gesture);
  sequence = sit_event_get_event_sequence (event);
  was_recognized = sit_gesture_is_recognized (gesture);
  event_type = sit_event_get_event_type (event);
  state = sit_event_get_modifier_state (event);
  if (EVENT_IS_TOUCHPAD_GESTURE (event))
    phase = sit_touchpad_event_get_gesture_phase (event);

  target = sit_event_controller_get_target (controller);

  if (sit_gesture_get_sequence_state (gesture, sequence) != SIT_EVENT_SEQUENCE_DENIED)
    priv->last_sequence = sequence;

  if (event_type == SIT_BUTTON_PRESS ||
      event_type == SIT_TOUCH_BEGIN ||
      (EVENT_IS_TOUCHPAD_GESTURE (event) &&
       phase == SIT_TOUCHPAD_GESTURE_PHASE_BEGIN &&
       sit_touchpad_event_get_n_fingers (event) == priv->n_points))
    {
      if (_sit_gesture_update_point (gesture, event, target, x, y, TRUE))
        {
          gboolean triggered_recognition;

          triggered_recognition =
            !was_recognized && _sit_gesture_has_matching_touchpoints (gesture);

          if (_sit_gesture_check_recognized (gesture, sequence))
            {
              PointData *data;

              data = g_hash_table_lookup (priv->points, sequence);

              /* If the sequence was claimed early, the press event will be consumed */
              if (sit_gesture_get_sequence_state (gesture, sequence) == SIT_EVENT_SEQUENCE_CLAIMED)
                data->press_handled = TRUE;
            }
          else if (triggered_recognition && g_hash_table_size (priv->points) == 0)
            {
              /* Recognition was triggered, but the gesture reset during
               * ::begin emission. Still, recognition was strictly triggered,
               * so the event should be consumed.
               */
              return TRUE;
            }
        }
    }
  else if (event_type == SIT_BUTTON_RELEASE ||
           event_type == SIT_TOUCH_END ||
           (EVENT_IS_TOUCHPAD_GESTURE (event) &&
            phase == SIT_TOUCHPAD_GESTURE_PHASE_END &&
            sit_touchpad_event_get_n_fingers (event) == priv->n_points))
    {
      gboolean was_claimed = FALSE;

      if (_sit_gesture_update_point (gesture, event, target, x, y, FALSE))
        {
          if (was_recognized &&
              _sit_gesture_check_recognized (gesture, sequence))
            g_signal_emit (gesture, signals[UPDATE], 0, sequence);

          was_claimed =
            sit_gesture_get_sequence_state (gesture, sequence) == SIT_EVENT_SEQUENCE_CLAIMED;

          _sit_gesture_remove_point (gesture, event);
        }

      return was_claimed && was_recognized;
    }
  else if (event_type == SIT_MOTION_NOTIFY ||
           event_type == SIT_TOUCH_UPDATE ||
           (EVENT_IS_TOUCHPAD_GESTURE (event) &&
            phase == SIT_TOUCHPAD_GESTURE_PHASE_UPDATE &&
            sit_touchpad_event_get_n_fingers (event) == priv->n_points))
    {
      if (event_type == SIT_MOTION_NOTIFY)
        {
          if ((state & BUTTONS_MASK) == 0)
            return FALSE;
        }

      if (_sit_gesture_update_point (gesture, event, target, x, y, FALSE) &&
          _sit_gesture_check_recognized (gesture, sequence))
        g_signal_emit (gesture, signals[UPDATE], 0, sequence);
    }
  else if (event_type == SIT_TOUCH_CANCEL)
    {
      if (!priv->touchpad)
        _sit_gesture_cancel_sequence (gesture, sequence);
    }
  else if (EVENT_IS_TOUCHPAD_GESTURE (event) &&
           phase == SIT_TOUCHPAD_GESTURE_PHASE_CANCEL &&
           sit_touchpad_event_get_n_fingers (event) == priv->n_points)
    {
      if (priv->touchpad)
        _sit_gesture_cancel_sequence (gesture, sequence);
    }
  else if (event_type == SIT_GRAB_BROKEN)
    {
      SitSurface *surface;

      surface = sit_grab_broken_event_get_grab_surface (event);
      if (!surface || !gesture_within_surface (gesture, surface))
        _sit_gesture_cancel_all (gesture);

      return FALSE;
    }
  else
    {
      /* Unhandled event */
      return FALSE;
    }

  if (sit_gesture_get_sequence_state (gesture, sequence) != SIT_EVENT_SEQUENCE_CLAIMED)
    return FALSE;

  return priv->recognized;
}

static void
sit_gesture_reset (SitEventController *controller)
{
  _sit_gesture_cancel_all (SIT_GESTURE (controller));
}

static void
sit_gesture_class_init (SitGestureClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  object_class->get_property = sit_gesture_get_property;
  object_class->set_property = sit_gesture_set_property;
  object_class->finalize = sit_gesture_finalize;

  controller_class->filter_event = sit_gesture_filter_event;
  controller_class->handle_event = sit_gesture_handle_event;
  controller_class->reset = sit_gesture_reset;

  klass->check = sit_gesture_check_impl;

  /**
   * SitGesture:n-points:
   *
   * The number of touch points that trigger
   * recognition on this gesture.
   */
  g_object_class_install_property (object_class,
                                   PROP_N_POINTS,
                                   g_param_spec_uint ("n-points", NULL, NULL,
                                                      1, G_MAXUINT, 1,
                                                      SIT_PARAM_READWRITE |
                                                      G_PARAM_CONSTRUCT_ONLY));
  /**
   * SitGesture::begin:
   * @gesture: the object which received the signal
   * @sequence: (nullable): the `SitEventSequence` that made the gesture
   *   to be recognized
   *
   * Emitted when the gesture is recognized.
   *
   * This means the number of touch sequences matches
   * [property@Sit.Gesture:n-points].
   *
   * Note: These conditions may also happen when an extra touch
   * (eg. a third touch on a 2-touches gesture) is lifted, in that
   * situation @sequence won't pertain to the current set of active
   * touches, so don't rely on this being true.
   */
  signals[BEGIN] =
    g_signal_new (I_("begin"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClass, begin),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_EVENT_SEQUENCE);

  /**
   * SitGesture::end:
   * @gesture: the object which received the signal
   * @sequence: (nullable): the `SitEventSequence` that made gesture
   *   recognition to finish
   *
   * Emitted when @gesture either stopped recognizing the event
   * sequences as something to be handled, or the number of touch
   * sequences became higher or lower than [property@Sit.Gesture:n-points].
   *
   * Note: @sequence might not pertain to the group of sequences that
   * were previously triggering recognition on @gesture (ie. a just
   * pressed touch sequence that exceeds [property@Sit.Gesture:n-points]).
   * This situation may be detected by checking through
   * [method@Sit.Gesture.handles_sequence].
   */
  signals[END] =
    g_signal_new (I_("end"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClass, end),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_EVENT_SEQUENCE);

  /**
   * SitGesture::update:
   * @gesture: the object which received the signal
   * @sequence: (nullable): the `SitEventSequence` that was updated
   *
   * Emitted whenever an event is handled while the gesture is recognized.
   *
   * @sequence is guaranteed to pertain to the set of active touches.
   */
  signals[UPDATE] =
    g_signal_new (I_("update"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClass, update),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_EVENT_SEQUENCE);

  /**
   * SitGesture::cancel:
   * @gesture: the object which received the signal
   * @sequence: (nullable): the `SitEventSequence` that was cancelled
   *
   * Emitted whenever a sequence is cancelled.
   *
   * This usually happens on active touches when
   * [method@Sit.EventController.reset] is called on @gesture
   * (manually, due to grabs...), or the individual @sequence
   * was claimed by parent widgets' controllers (see
   * [method@Sit.Gesture.set_sequence_state]).
   *
   * @gesture must forget everything about @sequence as in
   * response to this signal.
   */
  signals[CANCEL] =
    g_signal_new (I_("cancel"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClass, cancel),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_EVENT_SEQUENCE);

  /**
   * SitGesture::sequence-state-changed:
   * @gesture: the object which received the signal
   * @sequence: (nullable): the `SitEventSequence` that was cancelled
   * @state: the new sequence state
   *
   * Emitted whenever a sequence state changes.
   *
   * See [method@Sit.Gesture.set_sequence_state] to know
   * more about the expectable sequence lifetimes.
   */
  signals[SEQUENCE_STATE_CHANGED] =
    g_signal_new (I_("sequence-state-changed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureClass, sequence_state_changed),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_ENUM,
                  G_TYPE_NONE, 2, SIT_TYPE_EVENT_SEQUENCE,
                  SIT_TYPE_EVENT_SEQUENCE_STATE);
  g_signal_set_va_marshaller (signals[SEQUENCE_STATE_CHANGED],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_ENUMv);
}

static void
free_point_data (gpointer data)
{
  PointData *point = data;

  if (point->event)
    sit_event_unref (point->event);

  if (point->target)
    g_object_unref (point->target);

  g_free (point);
}

static void
sit_gesture_init (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  priv = sit_gesture_get_instance_private (gesture);
  priv->points = g_hash_table_new_full (NULL, NULL, NULL,
                                        (GDestroyNotify) free_point_data);
  priv->group_link = g_list_prepend (NULL, gesture);
}

/**
 * sit_gesture_get_device:
 * @gesture: a `SitGesture`
 *
 * Returns the logical `SitDevice` that is currently operating
 * on @gesture.
 *
 * This returns %NULL if the gesture is not being interacted.
 *
 * Returns: (nullable) (transfer none): a `SitDevice`
 */
SitDevice *
sit_gesture_get_device (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  priv = sit_gesture_get_instance_private (gesture);

  return priv->device;
}

/**
 * sit_gesture_get_sequence_state:
 * @gesture: a `SitGesture`
 * @sequence: a `SitEventSequence`
 *
 * Returns the @sequence state, as seen by @gesture.
 *
 * Returns: The sequence state in @gesture
 */
SitEventSequenceState
sit_gesture_get_sequence_state (SitGesture       *gesture,
                                SitEventSequence *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture),
                        SIT_EVENT_SEQUENCE_NONE);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return SIT_EVENT_SEQUENCE_NONE;

  return data->state;
}

/**
 * sit_gesture_set_sequence_state:
 * @gesture: a `SitGesture`
 * @sequence: a `SitEventSequence`
 * @state: the sequence state
 *
 * Sets the state of @sequence in @gesture.
 *
 * Sequences start in state %SIT_EVENT_SEQUENCE_NONE, and whenever
 * they change state, they can never go back to that state. Likewise,
 * sequences in state %SIT_EVENT_SEQUENCE_DENIED cannot turn back to
 * a not denied state. With these rules, the lifetime of an event
 * sequence is constrained to the next four:
 *
 * * None
 * * None → Denied
 * * None → Claimed
 * * None → Claimed → Denied
 *
 * Note: Due to event handling ordering, it may be unsafe to set the
 * state on another gesture within a [signal@Sit.Gesture::begin] signal
 * handler, as the callback might be executed before the other gesture
 * knows about the sequence. A safe way to perform this could be:
 *
 * ```c
 * static void
 * first_gesture_begin_cb (SitGesture       *first_gesture,
 *                         SitEventSequence *sequence,
 *                         gpointer          user_data)
 * {
 *   sit_gesture_set_sequence_state (first_gesture, sequence, SIT_EVENT_SEQUENCE_CLAIMED);
 *   sit_gesture_set_sequence_state (second_gesture, sequence, SIT_EVENT_SEQUENCE_DENIED);
 * }
 *
 * static void
 * second_gesture_begin_cb (SitGesture       *second_gesture,
 *                          SitEventSequence *sequence,
 *                          gpointer          user_data)
 * {
 *   if (sit_gesture_get_sequence_state (first_gesture, sequence) == SIT_EVENT_SEQUENCE_CLAIMED)
 *     sit_gesture_set_sequence_state (second_gesture, sequence, SIT_EVENT_SEQUENCE_DENIED);
 * }
 * ```
 *
 * If both gestures are in the same group, just set the state on
 * the gesture emitting the event, the sequence will be already
 * be initialized to the group's global state when the second
 * gesture processes the event.
 *
 * Returns: %TRUE if @sequence is handled by @gesture,
 *   and the state is changed successfully
 *
 * Deprecated: 4.10. Use [method@Sit.Gesture.set_state]
 */
gboolean
sit_gesture_set_sequence_state (SitGesture            *gesture,
                                SitEventSequence      *sequence,
                                SitEventSequenceState  state)
{
  SitGesturePrivate *priv;
  SitWidget *widget;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);
  g_return_val_if_fail (state >= SIT_EVENT_SEQUENCE_NONE &&
                        state <= SIT_EVENT_SEQUENCE_DENIED, FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return FALSE;

  if (data->state == state)
    return FALSE;

  /* denied sequences remain denied */
  if (data->state == SIT_EVENT_SEQUENCE_DENIED)
    return FALSE;

  /* Sequences can't go from claimed/denied to none */
  if (state == SIT_EVENT_SEQUENCE_NONE &&
      data->state != SIT_EVENT_SEQUENCE_NONE)
    return FALSE;

  data->state = state;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  sit_widget_propagate_event_sequence_state (widget, gesture, sequence, state);
  g_signal_emit (gesture, signals[SEQUENCE_STATE_CHANGED], 0,
                 sequence, state);

  if (state == SIT_EVENT_SEQUENCE_DENIED)
    _sit_gesture_check_recognized (gesture, sequence);

  return TRUE;
}

/**
 * sit_gesture_set_state:
 * @gesture: a `SitGesture`
 * @state: the sequence state
 *
 * Sets the state of all sequences that @gesture is currently
 * interacting with.
 *
 * Sequences start in state %SIT_EVENT_SEQUENCE_NONE, and whenever
 * they change state, they can never go back to that state. Likewise,
 * sequences in state %SIT_EVENT_SEQUENCE_DENIED cannot turn back to
 * a not denied state. With these rules, the lifetime of an event
 * sequence is constrained to the next four:
 *
 * * None
 * * None → Denied
 * * None → Claimed
 * * None → Claimed → Denied
 *
 * Note: Due to event handling ordering, it may be unsafe to set the
 * state on another gesture within a [signal@Sit.Gesture::begin] signal
 * handler, as the callback might be executed before the other gesture
 * knows about the sequence. A safe way to perform this could be:
 *
 * ```c
 * static void
 * first_gesture_begin_cb (SitGesture       *first_gesture,
 *                         SitEventSequence *sequence,
 *                         gpointer          user_data)
 * {
 *   sit_gesture_set_state (first_gesture, SIT_EVENT_SEQUENCE_CLAIMED);
 *   sit_gesture_set_state (second_gesture, SIT_EVENT_SEQUENCE_DENIED);
 * }
 *
 * static void
 * second_gesture_begin_cb (SitGesture       *second_gesture,
 *                          SitEventSequence *sequence,
 *                          gpointer          user_data)
 * {
 *   if (sit_gesture_get_sequence_state (first_gesture, sequence) == SIT_EVENT_SEQUENCE_CLAIMED)
 *     sit_gesture_set_state (second_gesture, SIT_EVENT_SEQUENCE_DENIED);
 * }
 * ```
 *
 * If both gestures are in the same group, just set the state on
 * the gesture emitting the event, the sequence will be already
 * be initialized to the group's global state when the second
 * gesture processes the event.
 *
 * Returns: %TRUE if the state of at least one sequence
 *   was changed successfully
 */
gboolean
sit_gesture_set_state (SitGesture            *gesture,
                       SitEventSequenceState  state)
{
  gboolean handled = FALSE;
  SitGesturePrivate *priv;
  GList *sequences, *l;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);
  g_return_val_if_fail (state >= SIT_EVENT_SEQUENCE_NONE &&
                        state <= SIT_EVENT_SEQUENCE_DENIED, FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  sequences = g_hash_table_get_keys (priv->points);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  for (l = sequences; l; l = l->next)
    handled |= sit_gesture_set_sequence_state (gesture, l->data, state);
G_GNUC_END_IGNORE_DEPRECATIONS

  g_list_free (sequences);

  return handled;
}

/**
 * sit_gesture_get_sequences:
 * @gesture: a `SitGesture`
 *
 * Returns the list of `SitEventSequences` currently being interpreted
 * by @gesture.
 *
 * Returns: (transfer container) (element-type SitEventSequence): A list
 *   of `SitEventSequence`, the list elements are owned by SIT and must
 *   not be freed or modified, the list itself must be deleted
 *   through g_list_free()
 */
GList *
sit_gesture_get_sequences (SitGesture *gesture)
{
  SitEventSequence *sequence;
  SitGesturePrivate *priv;
  GList *sequences = NULL;
  GHashTableIter iter;
  PointData *data;
  SitEventType event_type;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  priv = sit_gesture_get_instance_private (gesture);
  g_hash_table_iter_init (&iter, priv->points);

  while (g_hash_table_iter_next (&iter, (gpointer *) &sequence, (gpointer *) &data))
    {
      if (data->state == SIT_EVENT_SEQUENCE_DENIED)
        continue;

      event_type = sit_event_get_event_type (data->event);

      if (event_type == SIT_TOUCH_END ||
          event_type == SIT_BUTTON_RELEASE)
        continue;

      sequences = g_list_prepend (sequences, sequence);
    }

  return sequences;
}

/**
 * sit_gesture_get_last_updated_sequence:
 * @gesture: a `SitGesture`
 *
 * Returns the `SitEventSequence` that was last updated on @gesture.
 *
 * Returns: (transfer none) (nullable): The last updated sequence
 */
SitEventSequence *
sit_gesture_get_last_updated_sequence (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  priv = sit_gesture_get_instance_private (gesture);

  return priv->last_sequence;
}

/**
 * sit_gesture_get_last_event:
 * @gesture: a `SitGesture`
 * @sequence: (nullable): a `SitEventSequence`
 *
 * Returns the last event that was processed for @sequence.
 *
 * Note that the returned pointer is only valid as long as the
 * @sequence is still interpreted by the @gesture. If in doubt,
 * you should make a copy of the event.
 *
 * Returns: (transfer none) (nullable): The last event from @sequence
 */
SitEvent *
sit_gesture_get_last_event (SitGesture       *gesture,
                            SitEventSequence *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return NULL;

  return data->event;
}

/*
 * sit_gesture_get_last_target:
 * @gesture: a `SitGesture`
 * @sequence: event sequence
 *
 * Returns the widget that the last event was targeted at.
 *
 * See [method@Sit.Gesture.get_last_event].
 *
 * Returns: (transfer none) (nullable): The target of the last event
 */
SitWidget *
sit_gesture_get_last_target (SitGesture        *gesture,
                             SitEventSequence  *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return NULL;

  return data->target;
}

/**
 * sit_gesture_get_point:
 * @gesture: a `SitGesture`
 * @sequence: (nullable): a `SitEventSequence`, or %NULL for pointer events
 * @x: (out) (optional): return location for X axis of the sequence coordinates
 * @y: (out) (optional): return location for Y axis of the sequence coordinates
 *
 * If @sequence is currently being interpreted by @gesture,
 * returns %TRUE and fills in @x and @y with the last coordinates
 * stored for that event sequence.
 *
 * The coordinates are always relative to the widget allocation.
 *
 * Returns: %TRUE if @sequence is currently interpreted
 */
gboolean
sit_gesture_get_point (SitGesture       *gesture,
                       SitEventSequence *sequence,
                       double           *x,
                       double           *y)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);

  if (!g_hash_table_lookup_extended (priv->points, sequence,
                                     NULL, (gpointer *) &data))
    return FALSE;

  if (x)
    *x = data->widget_x;
  if (y)
    *y = data->widget_y;

  return TRUE;
}

gboolean
_sit_gesture_get_last_update_time (SitGesture       *gesture,
                                   SitEventSequence *sequence,
                                   guint32          *evtime)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);

  if (!g_hash_table_lookup_extended (priv->points, sequence,
                                     NULL, (gpointer *) &data))
    return FALSE;

  if (evtime)
    *evtime = sit_event_get_time (data->event);

  return TRUE;
};

/**
 * sit_gesture_get_bounding_box:
 * @gesture: a `SitGesture`
 * @rect: (out): bounding box containing all active touches.
 *
 * If there are touch sequences being currently handled by @gesture,
 * returns %TRUE and fills in @rect with the bounding box containing
 * all active touches.
 *
 * Otherwise, %FALSE will be returned.
 *
 * Note: This function will yield unexpected results on touchpad
 * gestures. Since there is no correlation between physical and
 * pixel distances, these will look as if constrained in an
 * infinitely small area, @rect width and height will thus be 0
 * regardless of the number of touchpoints.
 *
 * Returns: %TRUE if there are active touches, %FALSE otherwise
 */
gboolean
sit_gesture_get_bounding_box (SitGesture   *gesture,
                              SitRectangle *rect)
{
  SitGesturePrivate *priv;
  double x1, y1, x2, y2;
  GHashTableIter iter;
  guint n_points = 0;
  PointData *data;
  SitEventType event_type;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);
  g_return_val_if_fail (rect != NULL, FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  x1 = y1 = G_MAXDOUBLE;
  x2 = y2 = -G_MAXDOUBLE;

  g_hash_table_iter_init (&iter, priv->points);

  while (g_hash_table_iter_next (&iter, NULL, (gpointer *) &data))
    {
      if (data->state == SIT_EVENT_SEQUENCE_DENIED)
        continue;

      event_type = sit_event_get_event_type (data->event);

      if (event_type == SIT_TOUCH_END ||
          event_type == SIT_BUTTON_RELEASE)
        continue;

      n_points++;
      x1 = MIN (x1, data->widget_x);
      y1 = MIN (y1, data->widget_y);
      x2 = MAX (x2, data->widget_x);
      y2 = MAX (y2, data->widget_y);
    }

  if (n_points == 0)
    return FALSE;

  rect->x = x1;
  rect->y = y1;
  rect->width = x2 - x1;
  rect->height = y2 - y1;

  return TRUE;
}


/**
 * sit_gesture_get_bounding_box_center:
 * @gesture: a `SitGesture`
 * @x: (out): X coordinate for the bounding box center
 * @y: (out): Y coordinate for the bounding box center
 *
 * If there are touch sequences being currently handled by @gesture,
 * returns %TRUE and fills in @x and @y with the center of the bounding
 * box containing all active touches.
 *
 * Otherwise, %FALSE will be returned.
 *
 * Returns: %FALSE if no active touches are present, %TRUE otherwise
 */
gboolean
sit_gesture_get_bounding_box_center (SitGesture *gesture,
                                     double     *x,
                                     double     *y)
{
  SitEvent *last_event;
  SitRectangle rect;
  SitEventSequence *sequence;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);
  g_return_val_if_fail (x != NULL && y != NULL, FALSE);

  sequence = sit_gesture_get_last_updated_sequence (gesture);
  last_event = sit_gesture_get_last_event (gesture, sequence);

  if (EVENT_IS_TOUCHPAD_GESTURE (last_event))
    return sit_gesture_get_point (gesture, sequence, x, y);
  else if (!sit_gesture_get_bounding_box (gesture, &rect))
    return FALSE;

  *x = rect.x + rect.width / 2;
  *y = rect.y + rect.height / 2;
  return TRUE;
}

/**
 * sit_gesture_is_active:
 * @gesture: a `SitGesture`
 *
 * Returns %TRUE if the gesture is currently active.
 *
 * A gesture is active while there are touch sequences
 * interacting with it.
 *
 * Returns: %TRUE if gesture is active
 */
gboolean
sit_gesture_is_active (SitGesture *gesture)
{
  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  return _sit_gesture_get_n_physical_points (gesture, TRUE) != 0;
}

/**
 * sit_gesture_is_recognized:
 * @gesture: a `SitGesture`
 *
 * Returns %TRUE if the gesture is currently recognized.
 *
 * A gesture is recognized if there are as many interacting
 * touch sequences as required by @gesture.
 *
 * Returns: %TRUE if gesture is recognized
 */
gboolean
sit_gesture_is_recognized (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);

  return priv->recognized;
}

gboolean
_sit_gesture_check (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);

  return _sit_gesture_check_recognized (gesture, priv->last_sequence);
}

/**
 * sit_gesture_handles_sequence:
 * @gesture: a `SitGesture`
 * @sequence: (nullable): a `SitEventSequence`
 *
 * Returns %TRUE if @gesture is currently handling events
 * corresponding to @sequence.
 *
 * Returns: %TRUE if @gesture is handling @sequence, %FALSE otherwise
 */
gboolean
sit_gesture_handles_sequence (SitGesture       *gesture,
                              SitEventSequence *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return FALSE;

  if (data->state == SIT_EVENT_SEQUENCE_DENIED)
    return FALSE;

  return TRUE;
}

gboolean
_sit_gesture_cancel_sequence (SitGesture       *gesture,
                              SitEventSequence *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return FALSE;

  g_signal_emit (gesture, signals[CANCEL], 0, sequence);
  _sit_gesture_remove_point (gesture, data->event);
  _sit_gesture_check_recognized (gesture, sequence);

  return TRUE;
}

GList *
_sit_gesture_get_group_link (SitGesture *gesture)
{
  SitGesturePrivate *priv;

  priv = sit_gesture_get_instance_private (gesture);

  return priv->group_link;
}

/**
 * sit_gesture_group:
 * @gesture: a `SitGesture`
 * @group_gesture: `SitGesture` to group @gesture with
 *
 * Adds @gesture to the same group than @group_gesture.
 *
 * Gestures are by default isolated in their own groups.
 *
 * Both gestures must have been added to the same widget before
 * they can be grouped.
 *
 * When gestures are grouped, the state of `SitEventSequences`
 * is kept in sync for all of those, so calling
 * [method@Sit.Gesture.set_sequence_state], on one will transfer
 * the same value to the others.
 *
 * Groups also perform an "implicit grabbing" of sequences, if a
 * `SitEventSequence` state is set to %SIT_EVENT_SEQUENCE_CLAIMED
 * on one group, every other gesture group attached to the same
 * `SitWidget` will switch the state for that sequence to
 * %SIT_EVENT_SEQUENCE_DENIED.
 */
void
sit_gesture_group (SitGesture *gesture,
                   SitGesture *group_gesture)
{
  GList *link, *group_link, *next;

  g_return_if_fail (SIT_IS_GESTURE (gesture));
  g_return_if_fail (SIT_IS_GESTURE (group_gesture));
  g_return_if_fail (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (group_gesture)) ==
                    sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture)));

  link = _sit_gesture_get_group_link (gesture);

  if (link->prev || link->next)
    {
      if (sit_gesture_is_grouped_with (gesture, group_gesture))
        return;
      sit_gesture_ungroup (gesture);
    }

  group_link = _sit_gesture_get_group_link (group_gesture);
  next = group_link->next;

  /* Rewire link so it's inserted after the group_gesture elem */
  link->prev = group_link;
  link->next = next;
  group_link->next = link;
  if (next)
    next->prev = link;
}

/**
 * sit_gesture_ungroup:
 * @gesture: a `SitGesture`
 *
 * Separates @gesture into an isolated group.
 */
void
sit_gesture_ungroup (SitGesture *gesture)
{
  GList *link, *prev, *next;

  g_return_if_fail (SIT_IS_GESTURE (gesture));

  link = _sit_gesture_get_group_link (gesture);
  prev = link->prev;
  next = link->next;

  /* Detach link from the group chain */
  if (prev)
    prev->next = next;
  if (next)
    next->prev = prev;

  link->next = link->prev = NULL;
}

/**
 * sit_gesture_get_group:
 * @gesture: a `SitGesture`
 *
 * Returns all gestures in the group of @gesture
 *
 * Returns: (element-type SitGesture) (transfer container): The list
 *   of `SitGesture`s, free with g_list_free()
 */
GList *
sit_gesture_get_group (SitGesture *gesture)
{
  GList *link;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), NULL);

  link = _sit_gesture_get_group_link (gesture);

  return g_list_copy (g_list_first (link));
}

/**
 * sit_gesture_is_grouped_with:
 * @gesture: a `SitGesture`
 * @other: another `SitGesture`
 *
 * Returns %TRUE if both gestures pertain to the same group.
 *
 * Returns: whether the gestures are grouped
 */
gboolean
sit_gesture_is_grouped_with (SitGesture *gesture,
                             SitGesture *other)
{
  GList *link;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);
  g_return_val_if_fail (SIT_IS_GESTURE (other), FALSE);

  link = _sit_gesture_get_group_link (gesture);
  link = g_list_first (link);

  return g_list_find (link, other) != NULL;
}

gboolean
_sit_gesture_handled_sequence_press (SitGesture       *gesture,
                                     SitEventSequence *sequence)
{
  SitGesturePrivate *priv;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  data = g_hash_table_lookup (priv->points, sequence);

  if (!data)
    return FALSE;

  return data->press_handled;
}

gboolean
_sit_gesture_get_pointer_emulating_sequence (SitGesture        *gesture,
                                             SitEventSequence **sequence)
{
  SitGesturePrivate *priv;
  SitEventSequence *seq;
  GHashTableIter iter;
  PointData *data;

  g_return_val_if_fail (SIT_IS_GESTURE (gesture), FALSE);

  priv = sit_gesture_get_instance_private (gesture);
  g_hash_table_iter_init (&iter, priv->points);

  while (g_hash_table_iter_next (&iter, (gpointer*) &seq, (gpointer*) &data))
    {
      switch ((guint) sit_event_get_event_type (data->event))
        {
        case SIT_TOUCH_BEGIN:
        case SIT_TOUCH_UPDATE:
        case SIT_TOUCH_END:
          if (!sit_touch_event_get_emulating_pointer (data->event))
            continue;
          G_GNUC_FALLTHROUGH;
        case SIT_BUTTON_PRESS:
        case SIT_BUTTON_RELEASE:
        case SIT_MOTION_NOTIFY:
          *sequence = seq;
          return TRUE;
        default:
          break;
        }
    }

  return FALSE;
}
