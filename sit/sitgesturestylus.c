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

/**
 * SitGestureStylus:
 *
 * Recognizes tablet stylus input.
 *
 * The provided signals just relay the basic information of the
 * stylus events.
 */

#include "config.h"
#include "sitgesturestylus.h"
#include "sitgesturestylusprivate.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitmain.h"
#include "sitnative.h"

typedef struct {
  gboolean stylus_only;
} SitGestureStylusPrivate;

G_DEFINE_TYPE_WITH_PRIVATE (SitGestureStylus, sit_gesture_stylus, SIT_TYPE_GESTURE_SINGLE)

enum {
  PROP_STYLUS_ONLY = 1,
  N_PROPERTIES
};

enum {
  PROXIMITY,
  DOWN,
  MOTION,
  UP,
  N_SIGNALS
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };
static guint signals[N_SIGNALS] = { 0, };

static void sit_gesture_stylus_get_property (GObject    *object,
                                             guint       prop_id,
                                             GValue     *value,
                                             GParamSpec *pspec)
{
	SitGestureStylus *gesture = SIT_GESTURE_STYLUS (object);

    switch (prop_id)
      {
      case PROP_STYLUS_ONLY:
        g_value_set_boolean (value, sit_gesture_stylus_get_stylus_only (gesture));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      }
}

static void sit_gesture_stylus_set_property (GObject      *object,
                                             guint         prop_id,
                                             const GValue *value,
                                             GParamSpec   *pspec)
{
    SitGestureStylus *gesture = SIT_GESTURE_STYLUS (object);

    switch (prop_id)
      {
      case PROP_STYLUS_ONLY:
        sit_gesture_stylus_set_stylus_only (gesture, g_value_get_boolean (value));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      }
}

static gboolean
sit_gesture_stylus_handle_event (SitEventController *controller,
                                 SitEvent           *event,
                                 double              x,
                                 double              y)
{
  SitGestureStylusPrivate* priv;
  SitModifierType modifiers;
  guint n_signal;

  priv = sit_gesture_stylus_get_instance_private (SIT_GESTURE_STYLUS (controller));
  SIT_EVENT_CONTROLLER_CLASS (sit_gesture_stylus_parent_class)->handle_event (controller, event, x, y);

  if (priv->stylus_only && !sit_event_get_device_tool (event))
    return FALSE;

  switch ((guint) sit_event_get_event_type (event))
    {
    case SIT_BUTTON_PRESS:
      n_signal = DOWN;
      break;
    case SIT_BUTTON_RELEASE:
      n_signal = UP;
      break;
    case SIT_MOTION_NOTIFY:
      modifiers = sit_event_get_modifier_state (event);

      if (modifiers & SIT_BUTTON1_MASK)
        n_signal = MOTION;
      else
        n_signal = PROXIMITY;
      break;
    case SIT_TOUCH_BEGIN:
      n_signal = DOWN;
      break;
    case SIT_TOUCH_END:
      n_signal = UP;
      break;
    case SIT_TOUCH_UPDATE:
      n_signal = MOTION;
      break;
    default:
      return FALSE;
    }

  g_signal_emit (controller, signals[n_signal], 0, x, y);

  return TRUE;
}

static void
sit_gesture_stylus_class_init (SitGestureStylusClass *klass)
{
  GObjectClass* object_class;
  SitEventControllerClass *event_controller_class;

  object_class = G_OBJECT_CLASS (klass);
  object_class->get_property = sit_gesture_stylus_get_property;
  object_class->set_property = sit_gesture_stylus_set_property;

  /**
   * SitGestureStylus:stylus-only:
   *
   * If this gesture should exclusively react to stylus input devices.
   *
   * Since: 4.10
   */
  obj_properties[PROP_STYLUS_ONLY] = g_param_spec_boolean ("stylus-only", NULL, NULL,
                                                     TRUE,
                                                     G_PARAM_READWRITE |
                                                     G_PARAM_EXPLICIT_NOTIFY |
                                                     G_PARAM_CONSTRUCT);
  g_object_class_install_properties (object_class,  N_PROPERTIES, obj_properties);

  event_controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);
  event_controller_class->handle_event = sit_gesture_stylus_handle_event;

  /**
   * SitGestureStylus::proximity:
   * @gesture: the `SitGestureStylus` that emitted the signal
   * @x: the X coordinate of the stylus event
   * @y: the Y coordinate of the stylus event
   *
   * Emitted when the stylus is in proximity of the device.
   */
  signals[PROXIMITY] =
    g_signal_new (I_("proximity"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureStylusClass, proximity),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[PROXIMITY],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);

  /**
   * SitGestureStylus::down:
   * @gesture: the `SitGestureStylus` that emitted the signal
   * @x: the X coordinate of the stylus event
   * @y: the Y coordinate of the stylus event
   *
   * Emitted when the stylus touches the device.
   */
  signals[DOWN] =
    g_signal_new (I_("down"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureStylusClass, down),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[DOWN],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);

  /**
   * SitGestureStylus::motion:
   * @gesture: the `SitGestureStylus` that emitted the signal
   * @x: the X coordinate of the stylus event
   * @y: the Y coordinate of the stylus event
   *
   * Emitted when the stylus moves while touching the device.
   */
  signals[MOTION] =
    g_signal_new (I_("motion"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureStylusClass, motion),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[MOTION],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);

  /**
   * SitGestureStylus::up:
   * @gesture: the `SitGestureStylus` that emitted the signal
   * @x: the X coordinate of the stylus event
   * @y: the Y coordinate of the stylus event
   *
   * Emitted when the stylus no longer touches the device.
   */
  signals[UP] =
    g_signal_new (I_("up"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitGestureStylusClass, up),
                  NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[UP],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
}

static void
sit_gesture_stylus_init (SitGestureStylus *gesture)
{
  SitGestureStylusPrivate* priv = sit_gesture_stylus_get_instance_private(gesture);

  priv->stylus_only = TRUE;
}

/**
 * sit_gesture_stylus_new:
 *
 * Creates a new `SitGestureStylus`.
 *
 * Returns: a newly created stylus gesture
 **/
SitGesture *
sit_gesture_stylus_new (void)
{
  return g_object_new (SIT_TYPE_GESTURE_STYLUS,
                       NULL);
}

/**
 * sit_gesture_stylus_get_stylus_only:
 * @gesture: the gesture
 *
 * Checks whether the gesture is for styluses only.
 *
 * Stylus-only gestures will signal events exclusively from stylus
 * input devices.
 *
 * Returns: %TRUE if the gesture is only for stylus events
 *
 * Since: 4.10
 */
gboolean
sit_gesture_stylus_get_stylus_only (SitGestureStylus *gesture)
{
  SitGestureStylusPrivate *priv = sit_gesture_stylus_get_instance_private (gesture);

  g_return_val_if_fail (SIT_IS_GESTURE_STYLUS (gesture), FALSE);

  return priv->stylus_only;
}

/**
 * sit_gesture_stylus_set_stylus_only:
 * @gesture: the gesture
 * @stylus_only: whether the gesture is used exclusively for stylus events
 *
 * Sets the state of stylus-only
 *
 * If true, the gesture will exclusively handle events from stylus input devices,
 * otherwise it'll handle events from any pointing device.
 *
 * Since: 4.10
 */
void
sit_gesture_stylus_set_stylus_only (SitGestureStylus *gesture, gboolean stylus_only)
{
  SitGestureStylusPrivate *priv = sit_gesture_stylus_get_instance_private (gesture);

  g_return_if_fail (SIT_IS_GESTURE_STYLUS (gesture));

  if (priv->stylus_only == stylus_only)
    return;

  priv->stylus_only = stylus_only;

  g_object_notify_by_pspec (G_OBJECT (gesture), obj_properties[PROP_STYLUS_ONLY]);
}

/**
 * sit_gesture_stylus_get_axis:
 * @gesture: a `SitGestureStylus`
 * @axis: requested device axis
 * @value: (out): return location for the axis value
 *
 * Returns the current value for the requested @axis.
 *
 * This function must be called from the handler of one of the
 * [signal@Sit.GestureStylus::down], [signal@Sit.GestureStylus::motion],
 * [signal@Sit.GestureStylus::up] or [signal@Sit.GestureStylus::proximity]
 * signals.
 *
 * Returns: %TRUE if there is a current value for the axis
 **/
gboolean
sit_gesture_stylus_get_axis (SitGestureStylus *gesture,
			     SitAxisUse        axis,
			     double           *value)
{
  SitEvent *event;

  g_return_val_if_fail (SIT_IS_GESTURE_STYLUS (gesture), FALSE);
  g_return_val_if_fail (axis < SIT_AXIS_LAST, FALSE);
  g_return_val_if_fail (value != NULL, FALSE);

  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));
  if (!event)
    return FALSE;

  return sit_event_get_axis (event, axis, value);
}

/**
 * sit_gesture_stylus_get_axes:
 * @gesture: a `SitGestureStylus`
 * @axes: (array): array of requested axes, terminated with %SIT_AXIS_IGNORE
 * @values: (out) (array): return location for the axis values
 *
 * Returns the current values for the requested @axes.
 *
 * This function must be called from the handler of one of the
 * [signal@Sit.GestureStylus::down], [signal@Sit.GestureStylus::motion],
 * [signal@Sit.GestureStylus::up] or [signal@Sit.GestureStylus::proximity]
 * signals.
 *
 * Returns: %TRUE if there is a current value for the axes
 */
gboolean
sit_gesture_stylus_get_axes (SitGestureStylus  *gesture,
			     SitAxisUse         axes[],
			     double           **values)
{
  SitEvent *event;
  GArray *array;
  int i = 0;

  g_return_val_if_fail (SIT_IS_GESTURE_STYLUS (gesture), FALSE);
  g_return_val_if_fail (values != NULL, FALSE);

  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));
  if (!event)
    return FALSE;

  array = g_array_new (TRUE, FALSE, sizeof (double));

  while (axes[i] != SIT_AXIS_IGNORE)
    {
      double value;

      if (axes[i] >= SIT_AXIS_LAST)
        {
          g_warning ("Requesting unknown axis %d, did you "
                     "forget to add a last SIT_AXIS_IGNORE axis?",
                     axes[i]);
          g_array_free (array, TRUE);
          return FALSE;
        }

      sit_event_get_axis (event, axes[i], &value);
      g_array_append_val (array, value);
      i++;
    }

  *values = (double *) g_array_free (array, FALSE);
  return TRUE;
}

/**
 * sit_gesture_stylus_get_backlog:
 * @gesture: a `SitGestureStylus`
 * @backlog: (out) (array length=n_elems): coordinates and times for the backlog events
 * @n_elems: (out): return location for the number of elements
 *
 * Returns the accumulated backlog of tracking information.
 *
 * By default, SIT will limit rate of input events. On stylus input
 * where accuracy of strokes is paramount, this function returns the
 * accumulated coordinate/timing state before the emission of the
 * current [Sit.GestureStylus::motion] signal.
 *
 * This function may only be called within a [signal@Sit.GestureStylus::motion]
 * signal handler, the state given in this signal and obtainable through
 * [method@Sit.GestureStylus.get_axis] express the latest (most up-to-date)
 * state in motion history.
 *
 * The @backlog is provided in chronological order.
 *
 * Returns: %TRUE if there is a backlog to unfold in the current state.
 */
gboolean
sit_gesture_stylus_get_backlog (SitGestureStylus  *gesture,
                                SitTimeCoord     **backlog,
                                guint             *n_elems)
{
  SitEvent *event;
  GArray *backlog_array;
  SitTimeCoord *history = NULL;
  guint n_coords = 0, i;
  double surf_x, surf_y;
  SitNative *native;
  SitWidget *event_widget;
  SitWidget *controller_widget;

  g_return_val_if_fail (SIT_IS_GESTURE_STYLUS (gesture), FALSE);
  g_return_val_if_fail (backlog != NULL && n_elems != NULL, FALSE);

  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));

  if (event && SIT_IS_EVENT_TYPE (event, SIT_MOTION_NOTIFY))
    history = sit_event_get_history (event, &n_coords);

  if (!history)
    {
      *backlog = NULL;
      *n_elems = 0;
      return FALSE;
    }

  native = sit_widget_get_native (sit_get_event_widget (event));
  sit_native_get_surface_transform (native, &surf_x, &surf_y);

  backlog_array = g_array_new (FALSE, FALSE, sizeof (SitTimeCoord));
  event_widget = sit_get_event_widget (event);
  controller_widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  for (i = 0; i < n_coords; i++)
    {
      const SitTimeCoord *time_coord = &history[i];
      graphene_point_t p;

      if (sit_widget_compute_point (event_widget, controller_widget,
                                    &GRAPHENE_POINT_INIT (time_coord->axes[SIT_AXIS_X] - surf_x,
                                                          time_coord->axes[SIT_AXIS_Y] - surf_y),
                                    &p))
        {
          SitTimeCoord translated_coord = *time_coord;

          translated_coord.axes[SIT_AXIS_X] = p.x;
          translated_coord.axes[SIT_AXIS_Y] = p.y;

          g_array_append_val (backlog_array, translated_coord);
        }
      }

  *n_elems = backlog_array->len;
  *backlog = (SitTimeCoord *) g_array_free (backlog_array, FALSE);
  g_free (history);

  return TRUE;
}

/**
 * sit_gesture_stylus_get_device_tool:
 * @gesture: a `SitGestureStylus`
 *
 * Returns the `SitDeviceTool` currently driving input through this gesture.
 *
 * This function must be called from the handler of one of the
 * [signal@Sit.GestureStylus::down], [signal@Sit.GestureStylus::motion],
 * [signal@Sit.GestureStylus::up] or [signal@Sit.GestureStylus::proximity]
 * signals.
 *
 * Returns: (nullable) (transfer none): The current stylus tool
 */
SitDeviceTool *
sit_gesture_stylus_get_device_tool (SitGestureStylus *gesture)
{
  SitEvent *event;

  g_return_val_if_fail (SIT_IS_GESTURE_STYLUS (gesture), FALSE);

  event = sit_event_controller_get_current_event (SIT_EVENT_CONTROLLER (gesture));
  if (!event)
    return NULL;

  return sit_event_get_device_tool (event);
}
