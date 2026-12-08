/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

/**
 * SitDropControllerMotion:
 *
 * An event controller tracking the pointer during Drag-and-Drop operations.
 *
 * It is modeled after [class@Sit.EventControllerMotion] so if you
 * have used that, this should feel really familiar.
 *
 * This controller is not able to accept drops, use [class@Sit.DropTarget]
 * for that purpose.
 */

#include "config.h"

#include "sitdropcontrollermotion.h"

#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitmarshalers.h"
#include "siteventcontrollerprivate.h"
#include "sittypebuiltins.h"
#include "sitmarshalers.h"

struct _SitDropControllerMotion
{
  SitEventController parent_instance;

  SitDropOperation *drop;
  guint is_pointer             : 1;
  guint contains_pointer       : 1;
};

struct _SitDropControllerMotionClass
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
  PROP_0,
  PROP_CONTAINS_POINTER,
  PROP_DROP,
  PROP_IS_POINTER,
  NUM_PROPERTIES
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE (SitDropControllerMotion, sit_drop_controller_motion, SIT_TYPE_EVENT_CONTROLLER)

static gboolean
sit_drop_controller_motion_handle_event (SitEventController *controller,
                                         SitEvent           *event,
                                         double              x,
                                         double              y)
{
  SitEventControllerClass *parent_class;
  SitEventType type;

  type = sit_event_get_event_type (event);
  if (type == SIT_DRAG_MOTION)
    g_signal_emit (controller, signals[MOTION], 0, x, y);

  parent_class = SIT_EVENT_CONTROLLER_CLASS (sit_drop_controller_motion_parent_class);

  return parent_class->handle_event (controller, event, x, y);
}

static void
update_pointer_focus (SitEventController    *controller,
                      const SitCrossingData *crossing,
                      double                 x,
                      double                 y)
{
  SitDropControllerMotion *self = SIT_DROP_CONTROLLER_MOTION (controller);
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

  if (self->contains_pointer != contains_pointer)
    {
      enter = contains_pointer;
      leave = !contains_pointer;
    }

  if (leave)
    g_signal_emit (controller, signals[LEAVE], 0);

  g_object_freeze_notify (G_OBJECT (self));
  if (self->is_pointer != is_pointer)
    {
      self->is_pointer = is_pointer;
      g_object_notify (G_OBJECT (self), "is-pointer");
    }
  if (self->contains_pointer != contains_pointer)
    {
      self->contains_pointer = contains_pointer;
      if (contains_pointer)
        self->drop = g_object_ref (crossing->drop);
      else
        g_clear_object (&self->drop);
      g_object_notify (G_OBJECT (self), "contains-pointer");
      g_object_notify (G_OBJECT (self), "drop");
    }
  g_object_thaw_notify (G_OBJECT (self));

  if (enter)
    g_signal_emit (controller, signals[ENTER], 0, x, y);
}

static void
sit_drop_controller_motion_handle_crossing (SitEventController    *controller,
                                            const SitCrossingData *crossing,
                                            double                 x,
                                            double                 y)
{
  if (crossing->type == SIT_CROSSING_DROP)
    update_pointer_focus (controller, crossing, x, y);
}

static void
sit_drop_controller_motion_get_property (GObject    *object,
                                         guint       prop_id,
                                         GValue     *value,
                                         GParamSpec *pspec)
{
  SitDropControllerMotion *self = SIT_DROP_CONTROLLER_MOTION (object);

  switch (prop_id)
    {
    case PROP_CONTAINS_POINTER:
      g_value_set_boolean (value, self->contains_pointer);
      break;

    case PROP_DROP:
      g_value_set_object (value, self->drop);
      break;

    case PROP_IS_POINTER:
      g_value_set_boolean (value, self->is_pointer);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_drop_controller_motion_class_init (SitDropControllerMotionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  object_class->get_property = sit_drop_controller_motion_get_property;

  controller_class->handle_event = sit_drop_controller_motion_handle_event;
  controller_class->handle_crossing = sit_drop_controller_motion_handle_crossing;

  /**
   * SitDropControllerMotion:contains-pointer:
   *
   * Whether the pointer of a Drag-and-Drop operation is in
   * the controller's widget or a descendant.
   *
   * See also [property@Sit.DropControllerMotion:is-pointer].
   *
   * When handling crossing events, this property is updated
   * before [signal@Sit.DropControllerMotion::enter], but after
   * [signal@Sit.DropControllerMotion::leave] is emitted.
   */
  props[PROP_CONTAINS_POINTER] =
      g_param_spec_boolean ("contains-pointer", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE);

  /**
   * SitDropControllerMotion:drop:
   *
   * The ongoing drop operation over the controller's widget or
   * its descendant.
   *
   * If no drop operation is going on, this property returns %NULL.
   *
   * The event controller should not modify the @drop, but it might
   * want to query its properties.
   *
   * When handling crossing events, this property is updated
   * before [signal@Sit.DropControllerMotion::enter], but after
   * [signal@Sit.DropControllerMotion::leave] is emitted.
   */
  props[PROP_DROP] =
      g_param_spec_object ("drop", NULL, NULL,
                           SIT_TYPE_DROP_OPERATION,
                           G_PARAM_READABLE);

  /**
   * SitDropControllerMotion:is-pointer:
   *
   * Whether the pointer is in the controllers widget itself,
   * as opposed to in a descendent widget.
   *
   * See also [property@Sit.DropControllerMotion:contains-pointer].
   *
   * When handling crossing events, this property is updated
   * before [signal@Sit.DropControllerMotion::enter], but after
   * [signal@Sit.DropControllerMotion::leave] is emitted.
   */
  props[PROP_IS_POINTER] =
      g_param_spec_boolean ("is-pointer", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);

  /**
   * SitDropControllerMotion::enter:
   * @self: the object which received the signal
   * @x: coordinates of pointer location
   * @y: coordinates of pointer location
   *
   * Signals that the pointer has entered the widget.
   */
  signals[ENTER] =
    g_signal_new (I_("enter"),
                  SIT_TYPE_DROP_CONTROLLER_MOTION,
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
   * SitDropControllerMotion::leave:
   * @self: the object which received the signal
   *
   * Signals that the pointer has left the widget.
   */
  signals[LEAVE] =
    g_signal_new (I_("leave"),
                  SIT_TYPE_DROP_CONTROLLER_MOTION,
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitDropControllerMotion::motion:
   * @self: The object that received the signal
   * @x: the x coordinate
   * @y: the y coordinate
   *
   * Emitted when the pointer moves inside the widget.
   */
  signals[MOTION] =
    g_signal_new (I_("motion"),
                  SIT_TYPE_DROP_CONTROLLER_MOTION,
                  G_SIGNAL_RUN_FIRST,
                  0, NULL, NULL,
                  _sit_marshal_VOID__DOUBLE_DOUBLE,
                  G_TYPE_NONE, 2,
                  G_TYPE_DOUBLE,
                  G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[MOTION],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__DOUBLE_DOUBLEv);
}

static void
sit_drop_controller_motion_init (SitDropControllerMotion *self)
{
}

/**
 * sit_drop_controller_motion_new:
 *
 * Creates a new event controller that will handle pointer motion
 * events during drag and drop.
 *
 * Returns: a new `SitDropControllerMotion`
 **/
SitEventController *
sit_drop_controller_motion_new (void)
{
  return g_object_new (SIT_TYPE_DROP_CONTROLLER_MOTION,
                       NULL);
}

/**
 * sit_drop_controller_motion_contains_pointer:
 * @self: a `SitDropControllerMotion`
 *
 * Returns if a Drag-and-Drop operation is within the widget
 * @self or one of its children.
 *
 * Returns: %TRUE if a dragging pointer is within @self or one of its children.
 */
gboolean
sit_drop_controller_motion_contains_pointer (SitDropControllerMotion *self)
{
  g_return_val_if_fail (SIT_IS_DROP_CONTROLLER_MOTION (self), FALSE);

  return self->contains_pointer;
}

/**
 * sit_drop_controller_motion_get_drop:
 * @self: a `SitDropControllerMotion`
 *
 * Returns the `SitDropOperation` of a current Drag-and-Drop operation
 * over the widget of @self.
 *
 * Returns: (transfer none) (nullable): The `SitDropOperation` currently
 *   happening within @self
 */
SitDropOperation *
sit_drop_controller_motion_get_drop (SitDropControllerMotion *self)
{
  g_return_val_if_fail (SIT_IS_DROP_CONTROLLER_MOTION (self), FALSE);

  return self->drop;
}

/**
 * sit_drop_controller_motion_is_pointer:
 * @self: a `SitDropControllerMotion`
 *
 * Returns if a Drag-and-Drop operation is within the widget
 * @self, not one of its children.
 *
 * Returns: %TRUE if a dragging pointer is within @self but
 *   not one of its children
 */
gboolean
sit_drop_controller_motion_is_pointer (SitDropControllerMotion *self)
{
  g_return_val_if_fail (SIT_IS_DROP_CONTROLLER_MOTION (self), FALSE);

  return self->is_pointer;
}
