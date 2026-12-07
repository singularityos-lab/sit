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
 * SitEventController:
 *
 * The base class for event controllers.
 *
 * These are ancillary objects associated to widgets, which react
 * to `GdkEvents`, and possibly trigger actions as a consequence.
 *
 * Event controllers are added to a widget with
 * [method@Sit.Widget.add_controller]. It is rarely necessary to
 * explicitly remove a controller with [method@Sit.Widget.remove_controller].
 *
 * See the chapter on [input handling](input-handling.html) for
 * an overview of the basic concepts, such as the capture and bubble
 * phases of event propagation.
 */

#include "config.h"
#include "siteventcontroller.h"
#include "siteventcontrollerprivate.h"

#include "sitwidgetprivate.h"
#include "sittypebuiltins.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitnative.h"

typedef struct _SitEventControllerPrivate SitEventControllerPrivate;

enum {
  PROP_WIDGET = 1,
  PROP_PROPAGATION_PHASE,
  PROP_PROPAGATION_LIMIT,
  PROP_NAME,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP] = { NULL, };

struct _SitEventControllerPrivate
{
  SitWidget *widget;
  SitPropagationPhase phase;
  SitPropagationLimit limit;
  char *name;
  SitWidget *target;
  GdkEvent *event;
  unsigned int name_is_static : 1;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitEventController, sit_event_controller, G_TYPE_OBJECT)

static void
sit_event_controller_set_widget (SitEventController *self,
                                 SitWidget          *widget)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (self);

  priv->widget = widget;
}

static void
sit_event_controller_unset_widget (SitEventController *self)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (self);

  sit_event_controller_reset (self);
  priv->widget = NULL;
}

static gboolean
sit_event_controller_filter_event_default (SitEventController *self,
                                           GdkEvent           *event)
{
  return FALSE;
}

static gboolean
sit_event_controller_handle_event_default (SitEventController *self,
                                           GdkEvent           *event,
                                           double              x,
                                           double              y)
{
  return FALSE;
}

static void
sit_event_controller_handle_crossing_default (SitEventController    *self,
                                              const SitCrossingData *crossing,
                                              double                 x,
                                              double                 y)
{
}

static void
sit_event_controller_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  SitEventController *self = SIT_EVENT_CONTROLLER (object);
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (self);

  switch (prop_id)
    {
    case PROP_PROPAGATION_PHASE:
      sit_event_controller_set_propagation_phase (self,
                                                  g_value_get_enum (value));
      break;
    case PROP_PROPAGATION_LIMIT:
      sit_event_controller_set_propagation_limit (self,
                                                  g_value_get_enum (value));
      break;
    case PROP_NAME:
      g_free (priv->name);
      priv->name = g_value_dup_string (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_event_controller_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitEventController *self = SIT_EVENT_CONTROLLER (object);
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (self);

  switch (prop_id)
    {
    case PROP_WIDGET:
      g_value_set_object (value, priv->widget);
      break;
    case PROP_PROPAGATION_PHASE:
      g_value_set_enum (value, priv->phase);
      break;
    case PROP_PROPAGATION_LIMIT:
      g_value_set_enum (value, priv->limit);
      break;
    case PROP_NAME:
      g_value_set_string (value, priv->name);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_event_controller_finalize (GObject *object)
{
  SitEventController *self = SIT_EVENT_CONTROLLER (object);
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (self);

  if (!priv->name_is_static)
    g_free (priv->name);

  G_OBJECT_CLASS (sit_event_controller_parent_class)->finalize (object);
}

static void
sit_event_controller_class_init (SitEventControllerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  klass->set_widget = sit_event_controller_set_widget;
  klass->unset_widget = sit_event_controller_unset_widget;
  klass->filter_event = sit_event_controller_filter_event_default;
  klass->handle_event = sit_event_controller_handle_event_default;
  klass->handle_crossing = sit_event_controller_handle_crossing_default;

  object_class->finalize = sit_event_controller_finalize;
  object_class->set_property = sit_event_controller_set_property;
  object_class->get_property = sit_event_controller_get_property;

  /**
   * SitEventController:widget:
   *
   * The widget receiving the `GdkEvents` that the controller will handle.
   */
  properties[PROP_WIDGET] =
      g_param_spec_object ("widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READABLE);

  /**
   * SitEventController:propagation-phase:
   *
   * The propagation phase at which this controller will handle events.
   */
  properties[PROP_PROPAGATION_PHASE] =
      g_param_spec_enum ("propagation-phase", NULL, NULL,
                         SIT_TYPE_PROPAGATION_PHASE,
                         SIT_PHASE_BUBBLE,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEventController:propagation-limit:
   *
   * The limit for which events this controller will handle.
   */
  properties[PROP_PROPAGATION_LIMIT] =
      g_param_spec_enum ("propagation-limit", NULL, NULL,
                         SIT_TYPE_PROPAGATION_LIMIT,
                         SIT_LIMIT_SAME_NATIVE,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitEventController:name:
   *
   * The name for this controller, typically used for debugging purposes.
   */
  properties[PROP_NAME] =
      g_param_spec_string ("name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROP, properties);
}

static void
sit_event_controller_init (SitEventController *controller)
{
  SitEventControllerPrivate *priv;

  priv = sit_event_controller_get_instance_private (controller);
  priv->phase = SIT_PHASE_BUBBLE;
  priv->limit = SIT_LIMIT_SAME_NATIVE;
}

static inline gboolean
is_event_limit (SitWidget *widget)
{
  return SIT_IS_NATIVE (widget) ||
         sit_widget_get_limit_events (widget);
}

/* Variant of sit_widget_get_native() that respects SitWidget:limit-events
 */
static SitWidget *
get_event_limit (SitWidget *widget)
{
  while (widget && !is_event_limit (widget))
    widget = _sit_widget_get_parent (widget);

  return widget;
}

static gboolean
same_native (SitWidget *widget,
             SitWidget *target)
{
  SitWidget *limit1;
  SitWidget *limit2;

  if (!widget || !target)
    return TRUE;

  limit1 = get_event_limit (widget);
  limit2 = get_event_limit (target);

  return limit1 == limit2;
}

static gboolean
sit_event_controller_filter_event (SitEventController *controller,
                                   GdkEvent           *event,
                                   SitWidget          *target)
{
  SitEventControllerPrivate *priv;
  SitEventControllerClass *controller_class;

  priv = sit_event_controller_get_instance_private (controller);

  if (priv->widget && !sit_widget_is_sensitive (priv->widget))
    return TRUE;

  if (priv->limit == SIT_LIMIT_SAME_NATIVE &&
      !same_native (priv->widget, target))
    return TRUE;

  controller_class = SIT_EVENT_CONTROLLER_GET_CLASS (controller);

  return controller_class->filter_event (controller, event);
}

static gboolean
sit_event_controller_filter_crossing (SitEventController    *controller,
                                      const SitCrossingData *data)
{
  SitEventControllerPrivate *priv;
  SitWidget *old_target, *new_target;

  priv = sit_event_controller_get_instance_private (controller);

  if (priv->widget && !sit_widget_is_sensitive (priv->widget))
    return TRUE;

  old_target = data->old_target;
  new_target = data->new_target;

  if (priv->limit == SIT_LIMIT_SAME_NATIVE)
    {
      /* treat out-of-scope targets like NULL */

      if (!same_native (priv->widget, old_target))
        old_target = NULL;

      if (!same_native (priv->widget, new_target))
        new_target = NULL;
    }

  if (old_target == NULL && new_target == NULL)
    return TRUE;

  return FALSE;
}

/*< private >
 * sit_event_controller_handle_event:
 * @controller: a `SitEventController`
 * @event: a `GdkEvent`
 * @target: the target widget
 * @x: event position in widget coordinates, or 0 if not a pointer event
 * @y: event position in widget coordinates, or 0 if not a pointer event
 *
 * Feeds an event into @controller, so it can be interpreted
 * and the controller actions triggered.
 *
 * Returns: %TRUE if the event was potentially useful to trigger the
 *   controller action
 */
gboolean
sit_event_controller_handle_event (SitEventController *controller,
                                   GdkEvent           *event,
                                   SitWidget          *target,
                                   double              x,
                                   double              y)
{
  SitEventControllerClass *controller_class;
  SitEventControllerPrivate *priv;
  gboolean retval = FALSE;

  priv = sit_event_controller_get_instance_private (controller);

  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER (controller), FALSE);
  g_return_val_if_fail (event != NULL, FALSE);

  if (sit_event_controller_filter_event (controller, event, target))
    return retval;

  controller_class = SIT_EVENT_CONTROLLER_GET_CLASS (controller);

  priv->target = g_object_ref (target);
  priv->event = gdk_event_ref (event);

  g_object_ref (controller);
  retval = controller_class->handle_event (controller, event, x, y);

  g_clear_object (&priv->target);
  g_clear_pointer (&priv->event, gdk_event_unref);
  g_object_unref (controller);

  return retval;
}

/*< private >
 * sit_event_controller_handle_crossing:
 * @controller: a `SitEventController`
 * @crossing: a `SitCrossingData`
 * @x: translated event coordinates
 * @y: translated event coordinates
 *
 * Feeds a crossing event into @controller, so it can be interpreted
 * and the controller actions triggered.
 */
void
sit_event_controller_handle_crossing (SitEventController    *controller,
                                      const SitCrossingData *crossing,
                                      double                 x,
                                      double                 y)
{
  SitEventControllerClass *controller_class;

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));
  g_return_if_fail (crossing != NULL);

  if (sit_event_controller_filter_crossing (controller, crossing))
    return;

  controller_class = SIT_EVENT_CONTROLLER_GET_CLASS (controller);

  g_object_ref (controller);
  controller_class->handle_crossing (controller, crossing, x, y);
  g_object_unref (controller);
}

/**
 * sit_event_controller_get_widget:
 * @controller: a `SitEventController`
 *
 * Returns the `SitWidget` this controller relates to.
 *
 * Returns: (nullable) (transfer none): a `SitWidget`
 **/
SitWidget *
sit_event_controller_get_widget (SitEventController *controller)
{
  SitEventControllerPrivate *priv;

  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER (controller), 0);

  priv = sit_event_controller_get_instance_private (controller);

  return priv->widget;
}

/**
 * sit_event_controller_reset:
 * @controller: a `SitEventController`
 *
 * Resets the @controller to a clean state.
 */
void
sit_event_controller_reset (SitEventController *controller)
{
  SitEventControllerClass *controller_class;

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));

  controller_class = SIT_EVENT_CONTROLLER_GET_CLASS (controller);

  if (controller_class->reset)
    controller_class->reset (controller);
}

/**
 * sit_event_controller_get_propagation_phase:
 * @controller: a `SitEventController`
 *
 * Gets the propagation phase at which @controller handles events.
 *
 * Returns: the propagation phase
 */
SitPropagationPhase
sit_event_controller_get_propagation_phase (SitEventController *controller)
{
  SitEventControllerPrivate *priv;

  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER (controller), SIT_PHASE_NONE);

  priv = sit_event_controller_get_instance_private (controller);

  return priv->phase;
}

/**
 * sit_event_controller_set_propagation_phase:
 * @controller: a `SitEventController`
 * @phase: a propagation phase
 *
 * Sets the propagation phase at which a controller handles events.
 *
 * If @phase is %SIT_PHASE_NONE, no automatic event handling will be
 * performed, but other additional gesture maintenance will.
 */
void
sit_event_controller_set_propagation_phase (SitEventController  *controller,
                                            SitPropagationPhase  phase)
{
  SitEventControllerPrivate *priv;

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));
  g_return_if_fail (phase >= SIT_PHASE_NONE && phase <= SIT_PHASE_TARGET);

  priv = sit_event_controller_get_instance_private (controller);

  if (priv->phase == phase)
    return;

  priv->phase = phase;

  if (phase == SIT_PHASE_NONE)
    sit_event_controller_reset (controller);

  g_object_notify_by_pspec (G_OBJECT (controller), properties[PROP_PROPAGATION_PHASE]);
}

/**
 * sit_event_controller_get_propagation_limit:
 * @controller: a `SitEventController`
 *
 * Gets the propagation limit of the event controller.
 *
 * Returns: the propagation limit
 */
SitPropagationLimit
sit_event_controller_get_propagation_limit (SitEventController *controller)
{
  SitEventControllerPrivate *priv;

  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER (controller), SIT_LIMIT_SAME_NATIVE);

  priv = sit_event_controller_get_instance_private (controller);

  return priv->limit;
}

/**
 * sit_event_controller_set_propagation_limit:
 * @controller: a `SitEventController`
 * @limit: the propagation limit
 *
 * Sets the event propagation limit on the event controller.
 *
 * If the limit is set to %SIT_LIMIT_SAME_NATIVE, the controller
 * won't handle events that are targeted at widgets on a different
 * surface, such as popovers.
 */
void
sit_event_controller_set_propagation_limit (SitEventController  *controller,
                                            SitPropagationLimit  limit)
{
  SitEventControllerPrivate *priv;

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));

  priv = sit_event_controller_get_instance_private (controller);

  if (priv->limit == limit)
    return;

  priv->limit = limit;

  g_object_notify_by_pspec (G_OBJECT (controller), properties[PROP_PROPAGATION_LIMIT]);
}

/**
 * sit_event_controller_get_name:
 * @controller: a `SitEventController`
 *
 * Gets the name of @controller.
 *
 * Returns: (nullable): The controller name
 */
const char *
sit_event_controller_get_name (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER (controller), NULL);

  return priv->name;
}

/**
 * sit_event_controller_set_name:
 * @controller: a `SitEventController`
 * @name: (nullable): a name for @controller
 *
 * Sets a name on the controller that can be used for debugging.
 */
void
sit_event_controller_set_name (SitEventController *controller,
                               const char         *name)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));

  if (!priv->name_is_static)
    g_free (priv->name);
  priv->name = g_strdup (name);
  priv->name_is_static = FALSE;
}

/**
 * sit_event_controller_set_static_name:
 * @controller: a `SitEventController`
 * @name: (nullable): a name for @controller, must be a static string
 *
 * Sets a name on the controller that can be used for debugging.
 *
 * Since: 4.8
 */
void
sit_event_controller_set_static_name (SitEventController *controller,
                                      const char         *name)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  g_return_if_fail (SIT_IS_EVENT_CONTROLLER (controller));

  if (!priv->name_is_static)
    g_free (priv->name);
  priv->name = (char *)name;
  priv->name_is_static = TRUE;
}

SitWidget *
sit_event_controller_get_target (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  return priv->target;
}

/**
 * sit_event_controller_get_current_event:
 * @controller: a `SitEventController`
 *
 * Returns the event that is currently being handled by the controller.
 *
 * At other times, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): the event that is currently
 *   handled by @controller
 */
GdkEvent *
sit_event_controller_get_current_event (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  return priv->event;
}

/**
 * sit_event_controller_get_current_event_time:
 * @controller: a `SitEventController`
 *
 * Returns the timestamp of the event that is currently being
 * handled by the controller.
 *
 * At other times, 0 is returned.
 *
 * Returns: timestamp of the event is currently handled by @controller
 */
guint32
sit_event_controller_get_current_event_time (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  if (priv->event)
    return gdk_event_get_time (priv->event);

  return 0;
}

/**
 * sit_event_controller_get_current_event_device:
 * @controller: a `SitEventController`
 *
 * Returns the device of the event that is currently being
 * handled by the controller.
 *
 * At other times, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): device of the event is
 *   currently handled by @controller
 */
GdkDevice *
sit_event_controller_get_current_event_device (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  if (priv->event)
    return gdk_event_get_device (priv->event);

  return NULL;
}

/**
 * sit_event_controller_get_current_event_state:
 * @controller: a `SitEventController`
 *
 * Returns the modifier state of the event that is currently being
 * handled by the controller.
 *
 * At other times, 0 is returned.
 *
 * Returns: modifier state of the event is currently handled by @controller
 */
GdkModifierType
sit_event_controller_get_current_event_state (SitEventController *controller)
{
  SitEventControllerPrivate *priv = sit_event_controller_get_instance_private (controller);

  if (priv->event)
    return gdk_event_get_modifier_state (priv->event);

  return 0;
}
