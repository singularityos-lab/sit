/* GTK - The GIMP Toolkit
 * Copyright (C) 2017, Red Hat, Inc.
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
 * Author(s): Matthias Clasen <mclasen@redhat.com>
 */

/**
 * SitEventControllerMotion:
 *
 * Tracks the pointer position.
 *
 * The event controller offers [signal@Sit.EventControllerMotion::enter]
 * and [signal@Sit.EventControllerMotion::leave] signals, as well as
 * [property@Sit.EventControllerMotion:is-pointer] and
 * [property@Sit.EventControllerMotion:contains-pointer] properties
 * which are updated to reflect changes in the pointer position as it
 * moves over the widget.
 */
#include "config.h"

#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitmarshalers.h"
#include "siteventcontrollerprivate.h"
#include "siteventcontrollermotion.h"
#include "sittypebuiltins.h"
#include "sitmarshalers.h"

struct _SitEventControllerMotion
{
  SitEventController parent_instance;

  guint is_pointer             : 1;
  guint contains_pointer       : 1;
};

struct _SitEventControllerMotionClass
{
  SitEventControllerClass parent_class;
};

enum {
  ENTER,
  LEAVE,
  MOTION,
  N_SIGNALS
};

enum {
  PROP_IS_POINTER = 1,
  PROP_CONTAINS_POINTER,
  NUM_PROPERTIES
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE (SitEventControllerMotion, sit_event_controller_motion, SIT_TYPE_EVENT_CONTROLLER)

static gboolean
sit_event_controller_motion_handle_event (SitEventController *controller,
                                          SitEvent           *event,
                                          double              x,
                                          double              y)
{
  SitEventControllerClass *parent_class;
  SitEventType type;

  type = sit_event_get_event_type (event);
  if (type == SIT_MOTION_NOTIFY)
    g_signal_emit (controller, signals[MOTION], 0, x, y);

  parent_class = SIT_EVENT_CONTROLLER_CLASS (sit_event_controller_motion_parent_class);

  return parent_class->handle_event (controller, event, x, y);
}

static void
update_pointer_focus (SitEventController    *controller,
                      const SitCrossingData *crossing,
                      double                 x,
                      double                 y)
{
  SitEventControllerMotion *motion = SIT_EVENT_CONTROLLER_MOTION (controller);
  SitWidget *widget = sit_event_controller_get_widget (controller);
  gboolean is_pointer = FALSE;
  gboolean contains_pointer = FALSE;
  gboolean enter = FALSE;
  gboolean leave = FALSE;

  if (crossing->direction == SIT_CROSSING_IN)
    {
     if (crossing->new_descendent != NULL)
        {
          contains_pointer = TRUE;
        }
      if (crossing->new_target == widget)
        {
          contains_pointer = TRUE;
          is_pointer = TRUE;
        }
    }
  else
    {
      if (crossing->new_descendent != NULL ||
          crossing->new_target == widget)
        contains_pointer = TRUE;
      is_pointer = FALSE;
    }

  if (motion->contains_pointer != contains_pointer)
    {
      enter = contains_pointer;
      leave = !contains_pointer;
    }

  if (leave)
    g_signal_emit (controller, signals[LEAVE], 0);

  g_object_freeze_notify (G_OBJECT (motion));
  if (motion->is_pointer != is_pointer)
    {
      motion->is_pointer = is_pointer;
      g_object_notify_by_pspec (G_OBJECT (motion), props[PROP_IS_POINTER]);
    }
  if (motion->contains_pointer != contains_pointer)
    {
      motion->contains_pointer = contains_pointer;
      g_object_notify_by_pspec (G_OBJECT (motion), props[PROP_CONTAINS_POINTER]);
    }
  g_object_thaw_notify (G_OBJECT (motion));

  if (enter)
    g_signal_emit (controller, signals[ENTER], 0, x, y);
}

static void
sit_event_controller_motion_handle_crossing (SitEventController    *controller,
                                             const SitCrossingData *crossing,
                                             double                 x,
                                             double                 y)
{
  if (crossing->type == SIT_CROSSING_POINTER)
    update_pointer_focus (controller, crossing, x, y);
}

static void
sit_event_controller_motion_get_property (GObject    *object,
                                          guint       prop_id,
                                          GValue     *value,
                                          GParamSpec *pspec)
{
  SitEventControllerMotion *controller = SIT_EVENT_CONTROLLER_MOTION (object);

  switch (prop_id)
    {
    case PROP_IS_POINTER:
      g_value_set_boolean (value, controller->is_pointer);
      break;

    case PROP_CONTAINS_POINTER:
      g_value_set_boolean (value, controller->contains_pointer);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_event_controller_motion_class_init (SitEventControllerMotionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  object_class->get_property = sit_event_controller_motion_get_property;

  controller_class->handle_event = sit_event_controller_motion_handle_event;
  controller_class->handle_crossing = sit_event_controller_motion_handle_crossing;

  /**
   * SitEventControllerMotion:is-pointer:
   *
   * Whether the pointer is in the controllers widget itself,
   * as opposed to in a descendent widget.
   *
   * See also [property@Sit.EventControllerMotion:contains-pointer].
   *
   * When handling crossing events, this property is updated
   * before [signal@Sit.EventControllerMotion::enter], but after
   * [signal@Sit.EventControllerMotion::leave] is emitted.
   */
  props[PROP_IS_POINTER] =
      g_param_spec_boolean ("is-pointer", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE);

  /**
   * SitEventControllerMotion:contains-pointer:
   *
   * Whether the pointer is in the controllers widget or a descendant.
   *
   * See also [property@Sit.EventControllerMotion:is-pointer].
   *
   * When handling crossing events, this property is updated
   * before [signal@Sit.EventControllerMotion::enter], but after
   * [signal@Sit.EventControllerMotion::leave] is emitted.
   */
  props[PROP_CONTAINS_POINTER] =
      g_param_spec_boolean ("contains-pointer", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);

  /**
   * SitEventControllerMotion::enter:
   * @controller: the object which received the signal
   * @x: coordinates of pointer location
   * @y: coordinates of pointer location
   *
   * Signals that the pointer has entered the widget.
   */
  signals[ENTER] =
    g_signal_new (I_("enter"),
                  SIT_TYPE_EVENT_CONTROLLER_MOTION,
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2,
                  G_TYPE_DOUBLE,
                  G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[ENTER],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);

  /**
   * SitEventControllerMotion::leave:
   * @controller: the object which received the signal
   *
   * Signals that the pointer has left the widget.
   */
  signals[LEAVE] =
    g_signal_new (I_("leave"),
                  SIT_TYPE_EVENT_CONTROLLER_MOTION,
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitEventControllerMotion::motion:
   * @controller: The object that received the signal
   * @x: the x coordinate
   * @y: the y coordinate
   *
   * Emitted when the pointer moves inside the widget.
   */
  signals[MOTION] =
    g_signal_new (I_("motion"),
                  SIT_TYPE_EVENT_CONTROLLER_MOTION,
                  G_SIGNAL_RUN_FIRST,
                  0, NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[MOTION],
                              SIT_TYPE_EVENT_CONTROLLER_MOTION,
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
}

static void
sit_event_controller_motion_init (SitEventControllerMotion *motion)
{
}

/**
 * sit_event_controller_motion_new:
 *
 * Creates a new event controller that will handle motion events.
 *
 * Returns: a new `SitEventControllerMotion`
 **/
SitEventController *
sit_event_controller_motion_new (void)
{
  return g_object_new (SIT_TYPE_EVENT_CONTROLLER_MOTION,
                       NULL);
}

/**
 * sit_event_controller_motion_contains_pointer:
 * @self: a `SitEventControllerMotion`
 *
 * Returns if a pointer is within @self or one of its children.
 *
 * Returns: %TRUE if a pointer is within @self or one of its children
 */
gboolean
sit_event_controller_motion_contains_pointer (SitEventControllerMotion *self)
{
  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER_MOTION (self), FALSE);

  return self->contains_pointer;
}

/**
 * sit_event_controller_motion_is_pointer:
 * @self: a `SitEventControllerMotion`
 *
 * Returns if a pointer is within @self, but not one of its children.
 *
 * Returns: %TRUE if a pointer is within @self but not one of its children
 */
gboolean
sit_event_controller_motion_is_pointer (SitEventControllerMotion *self)
{
  g_return_val_if_fail (SIT_IS_EVENT_CONTROLLER_MOTION (self), FALSE);

  return self->is_pointer;
}
