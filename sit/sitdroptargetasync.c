/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1999 Peter Mattis, Spencer Kimball and Josh MacDonald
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
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitdroptargetasync.h"

#include "sitdropprivate.h"
#include "sit/display/sitdisplaydropprivate.h"
#include "siteventcontrollerprivate.h"
#include "sitmarshalers.h"
#include "sit/display/sitdisplaymarshalers.h"
#include "sitnative.h"
#include "sittypebuiltins.h"
#include "sitprivate.h"


/**
 * SitDropTargetAsync:
 *
 * An event controller to receive Drag-and-Drop operations, asynchronously.
 *
 * It is the more complete but also more complex method of handling drop
 * operations compared to [class@Sit.DropTarget], and you should only use
 * it if `SitDropTarget` doesn't provide all the features you need.
 *
 * To use a `SitDropTargetAsync` to receive drops on a widget, you create
 * a `SitDropTargetAsync` object, configure which data formats and actions
 * you support, connect to its signals, and then attach it to the widget
 * with [method@Sit.Widget.add_controller].
 *
 * During a drag operation, the first signal that a `SitDropTargetAsync`
 * emits is [signal@Sit.DropTargetAsync::accept], which is meant to determine
 * whether the target is a possible drop site for the ongoing drop. The
 * default handler for the ::accept signal accepts the drop if it finds
 * a compatible data format and an action that is supported on both sides.
 *
 * If it is, and the widget becomes a target, you will receive a
 * [signal@Sit.DropTargetAsync::drag-enter] signal, followed by
 * [signal@Sit.DropTargetAsync::drag-motion] signals as the pointer moves,
 * optionally a [signal@Sit.DropTargetAsync::drop] signal when a drop happens,
 * and finally a [signal@Sit.DropTargetAsync::drag-leave] signal when the
 * pointer moves off the widget.
 *
 * The ::drag-enter and ::drag-motion handler return a `SitDragAction`
 * to update the status of the ongoing operation. The ::drop handler
 * should decide if it ultimately accepts the drop and if it does, it
 * should initiate the data transfer and finish the operation by calling
 * [method@Sit.Drop.finish].
 *
 * Between the ::drag-enter and ::drag-leave signals the widget is a
 * current drop target, and will receive the %SIT_STATE_FLAG_DROP_ACTIVE
 * state, which can be used by themes to style the widget as a drop target.
 */

struct _SitDropTargetAsync
{
  SitEventController parent_object;

  SitContentFormats *formats;
  SitDragAction actions;

  SitDropOperation *drop;
  gboolean rejected;
};

struct _SitDropTargetAsyncClass
{
  SitEventControllerClass parent_class;

  gboolean              (* accept)                              (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop);
  SitDragAction         (* drag_enter)                          (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop,
                                                                 double                  x,
                                                                 double                  y);
  SitDragAction         (* drag_motion)                         (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop,
                                                                 double                  x,
                                                                 double                  y);
  void                  (* drag_leave)                          (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop);
  gboolean              (* drop)                                (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop,
                                                                 double                  x,
                                                                 double                  y);
};

enum {
  PROP_0,
  PROP_ACTIONS,
  PROP_FORMATS,
  NUM_PROPERTIES
};

static GParamSpec *properties[NUM_PROPERTIES];

enum {
  ACCEPT,
  DRAG_ENTER,
  DRAG_MOTION,
  DRAG_LEAVE,
  DROP,
  NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

G_DEFINE_TYPE (SitDropTargetAsync, sit_drop_target_async, SIT_TYPE_EVENT_CONTROLLER);

static gboolean
sit_drop_target_async_accept (SitDropTargetAsync *self,
                              SitDropOperation            *drop)
{
  if ((sit_drop_operation_get_actions (drop) & self->actions) == SIT_ACTION_NONE)
    return FALSE;

  if (self->formats == NULL)
    return TRUE;

  return sit_content_formats_match (self->formats, sit_drop_operation_get_formats (drop));
}

static SitDragAction
make_action_unique (SitDragAction actions)
{
  if (actions & SIT_ACTION_COPY)
    return SIT_ACTION_COPY;

  if (actions & SIT_ACTION_MOVE)
    return SIT_ACTION_MOVE;

  if (actions & SIT_ACTION_LINK)
    return SIT_ACTION_LINK;

  return SIT_ACTION_NONE;
}

static SitDragAction
sit_drop_target_async_drag_enter (SitDropTargetAsync *self,
                                  SitDropOperation            *drop,
                                  double              x,
                                  double              y)
{
  return make_action_unique (self->actions & sit_drop_operation_get_actions (drop));
}

static SitDragAction
sit_drop_target_async_drag_motion (SitDropTargetAsync *self,
                                   SitDropOperation            *drop,
                                   double              x,
                                   double              y)
{
  return make_action_unique (self->actions & sit_drop_operation_get_actions (drop));
}

static gboolean
sit_drop_target_async_drop (SitDropTargetAsync  *self,
                            SitDropOperation             *drop,
                            double               x,
                            double               y)
{
  return FALSE;
}

static gboolean
sit_drop_target_async_filter_event (SitEventController *controller,
                                    SitEvent           *event)
{
  switch ((int)sit_event_get_event_type (event))
    {
    case SIT_DRAG_ENTER:
    case SIT_DRAG_LEAVE:
    case SIT_DRAG_MOTION:
    case SIT_DROP_START:
      return SIT_EVENT_CONTROLLER_CLASS (sit_drop_target_async_parent_class)->filter_event (controller, event);

    default:;
    }

  return TRUE;
}

static gboolean
sit_drop_target_async_handle_event (SitEventController *controller,
                                    SitEvent           *event,
                                    double              x,
                                    double              y)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (controller);
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitDropOperation *drop;

  switch ((int) sit_event_get_event_type (event))
    {
    case SIT_DRAG_MOTION:
      {
        SitDragAction preferred_action;

        drop = sit_dnd_event_get_drop (event);
        /* sanity check */
        g_return_val_if_fail (self->drop == drop, FALSE);
        if (self->rejected)
          return FALSE;

        g_signal_emit (self, signals[DRAG_MOTION], 0, drop, x, y, &preferred_action);
        if (preferred_action && self->drop && !self->rejected &&
            sit_drop_status (self->drop, self->actions, preferred_action))
          {
            sit_widget_set_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE, FALSE);
          }
        else
          {
            sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE);
          }
      }
      return FALSE;

    case SIT_DROP_START:
      {
        gboolean handled;

        drop = sit_dnd_event_get_drop (event);
        /* sanity check */
        g_return_val_if_fail (self->drop == drop, FALSE);
        if (self->rejected)
          return FALSE;

        g_signal_emit (self, signals[DROP], 0, self->drop, x, y, &handled);

        g_clear_object (&self->drop);
        sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE);

        return handled;
      }

    default:
      return FALSE;
    }
}

static void
sit_drop_target_async_handle_crossing (SitEventController    *controller,
                                       const SitCrossingData *crossing,
                                       double                 x,
                                       double                 y)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (controller);
  SitWidget *widget = sit_event_controller_get_widget (controller);

  if (crossing->type != SIT_CROSSING_DROP)
    return;

  if (self->drop && sit_drop_operation_is_finished (self->drop))
    g_clear_object (&self->drop);

  /* sanity check */
  g_warn_if_fail (self->drop == NULL || self->drop == crossing->drop);

  if (crossing->direction == SIT_CROSSING_IN)
    {
      gboolean accept = FALSE;
      SitDragAction preferred_action;

      if (self->drop != NULL)
        return;

      self->drop = g_object_ref (crossing->drop);

      g_signal_emit (self, signals[ACCEPT], 0, self->drop, &accept);
      self->rejected = !accept;
      if (self->rejected || !self->drop)
        return;

      g_signal_emit (self, signals[DRAG_ENTER], 0, self->drop, x, y, &preferred_action);
      if (preferred_action && self->drop && !self->rejected &&
          sit_drop_status (self->drop, self->actions, preferred_action))
        {
          sit_widget_set_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE, FALSE);
        }
    }
  else
    {
      if (crossing->new_descendent != NULL ||
          crossing->new_target == widget ||
          self->drop == NULL)
        return;

      g_signal_emit (self, signals[DRAG_LEAVE], 0, self->drop);
      g_clear_object (&self->drop);
      sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE);
    }
}

static void
sit_drop_target_async_reset (SitEventController *controller)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (controller);
  SitWidget *widget = sit_event_controller_get_widget (controller);

  if (self->drop)
    {
      g_signal_emit (self, signals[DRAG_LEAVE], 0, self->drop);
      g_clear_object (&self->drop);
    }
  if (widget)
    sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_DROP_ACTIVE);
}

static void
sit_drop_target_async_finalize (GObject *object)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (object);

  g_clear_object (&self->drop);
  g_clear_pointer (&self->formats, sit_content_formats_unref);

  G_OBJECT_CLASS (sit_drop_target_async_parent_class)->finalize (object);
}

static void
sit_drop_target_async_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (object);

  switch (prop_id)
    {
    case PROP_ACTIONS:
      sit_drop_target_async_set_actions (self, g_value_get_flags (value));
      break;

    case PROP_FORMATS:
      sit_drop_target_async_set_formats (self, g_value_get_boxed (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_drop_target_async_get_property (GObject    *object,
                                    guint       prop_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  SitDropTargetAsync *self = SIT_DROP_TARGET_ASYNC (object);

  switch (prop_id)
    {
    case PROP_ACTIONS:
      g_value_set_flags (value, sit_drop_target_async_get_actions (self));
      break;

    case PROP_FORMATS:
      g_value_set_boxed (value, sit_drop_target_async_get_formats (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_drop_target_async_class_init (SitDropTargetAsyncClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (class);

  object_class->finalize = sit_drop_target_async_finalize;
  object_class->set_property = sit_drop_target_async_set_property;
  object_class->get_property = sit_drop_target_async_get_property;

  controller_class->handle_event = sit_drop_target_async_handle_event;
  controller_class->filter_event = sit_drop_target_async_filter_event;
  controller_class->handle_crossing = sit_drop_target_async_handle_crossing;
  controller_class->reset = sit_drop_target_async_reset;

  class->accept = sit_drop_target_async_accept;
  class->drag_enter = sit_drop_target_async_drag_enter;
  class->drag_motion = sit_drop_target_async_drag_motion;
  class->drop = sit_drop_target_async_drop;

  /**
   * SitDropTargetAsync:actions:
   *
   * The `SitDragActions` that this drop target supports.
   */
  properties[PROP_ACTIONS] =
       g_param_spec_flags ("actions", NULL, NULL,
                           SIT_TYPE_DRAG_ACTION, SIT_ACTION_NONE,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropTargetAsync:formats:
   *
   * The `SitContentFormats` that determines the supported data formats.
   */
  properties[PROP_FORMATS] =
       g_param_spec_boxed ("formats", NULL, NULL,
                           SIT_TYPE_CONTENT_FORMATS,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

 /**
   * SitDropTargetAsync::accept:
   * @self: the `SitDropTargetAsync`
   * @drop: the `SitDropOperation`
   *
   * Emitted on the drop site when a drop operation is about to begin.
   *
   * If the drop is not accepted, %FALSE will be returned and the drop target
   * will ignore the drop. If %TRUE is returned, the drop is accepted for now
   * but may be rejected later via a call to [method@Sit.DropTargetAsync.reject_drop]
   * or ultimately by returning %FALSE from a [signal@Sit.DropTargetAsync::drop]
   * handler.
   *
   * The default handler for this signal decides whether to accept the drop
   * based on the formats provided by the @drop.
   *
   * If the decision whether the drop will be accepted or rejected needs
   * further processing, such as inspecting the data, this function should
   * return %TRUE and proceed as is @drop was accepted and if it decides to
   * reject the drop later, it should call [method@Sit.DropTargetAsync.reject_drop].
   *
   * Returns: %TRUE if @drop is accepted
   */
  signals[ACCEPT] =
      g_signal_new (I_("accept"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (SitDropTargetAsyncClass, accept),
                    g_signal_accumulator_first_wins, NULL,
                    _sit_display_marshal_BOOLEAN__OBJECT,
                    G_TYPE_BOOLEAN, 1,
                    SIT_TYPE_DROP_OPERATION);
   g_signal_set_va_marshaller (signals[ACCEPT],
                               SIT_TYPE_DROP_TARGET_ASYNC,
                               _sit_display_marshal_BOOLEAN__OBJECTv);

  /**
   * SitDropTargetAsync::drag-enter:
   * @self: the `SitDropTargetAsync`
   * @drop: the `SitDropOperation`
   * @x: the x coordinate of the current pointer position
   * @y: the y coordinate of the current pointer position
   *
   * Emitted on the drop site when the pointer enters the widget.
   *
   * It can be used to set up custom highlighting.
   *
   * Returns: Preferred action for this drag operation.
   */
  signals[DRAG_ENTER] =
      g_signal_new (I_("drag-enter"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (SitDropTargetAsyncClass, drag_enter),
                    g_signal_accumulator_first_wins, NULL,
                    _sit_marshal_FLAGS__OBJECT_DOUBLE_DOUBLE,
                    SIT_TYPE_DRAG_ACTION, 3,
                    SIT_TYPE_DROP_OPERATION, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
   g_signal_set_va_marshaller (signals[DRAG_ENTER],
                               SIT_TYPE_DROP_TARGET_ASYNC,
                               _sit_marshal_FLAGS__OBJECT_DOUBLE_DOUBLEv);

  /**
   * SitDropTargetAsync::drag-motion:
   * @self: the `SitDropTargetAsync`
   * @drop: the `SitDropOperation`
   * @x: the x coordinate of the current pointer position
   * @y: the y coordinate of the current pointer position
   *
   * Emitted while the pointer is moving over the drop target.
   *
   * Returns: Preferred action for this drag operation.
   */
  signals[DRAG_MOTION] =
      g_signal_new (I_("drag-motion"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (SitDropTargetAsyncClass, drag_motion),
                    g_signal_accumulator_first_wins, NULL,
                    _sit_marshal_FLAGS__OBJECT_DOUBLE_DOUBLE,
                    SIT_TYPE_DRAG_ACTION, 3,
                    SIT_TYPE_DROP_OPERATION, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
   g_signal_set_va_marshaller (signals[DRAG_MOTION],
                               SIT_TYPE_DROP_TARGET_ASYNC,
                               _sit_marshal_FLAGS__OBJECT_DOUBLE_DOUBLEv);

  /**
   * SitDropTargetAsync::drag-leave:
   * @self: the `SitDropTargetAsync`
   * @drop: the `SitDropOperation`
   *
   * Emitted on the drop site when the pointer leaves the widget.
   *
   * Its main purpose it to undo things done in
   * `SitDropTargetAsync`::drag-enter.
   */
  signals[DRAG_LEAVE] =
      g_signal_new (I_("drag-leave"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (SitDropTargetAsyncClass, drag_leave),
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 1,
                    SIT_TYPE_DROP_OPERATION);

  /**
   * SitDropTargetAsync::drop:
   * @self: the `SitDropTargetAsync`
   * @drop: the `SitDropOperation`
   * @x: the x coordinate of the current pointer position
   * @y: the y coordinate of the current pointer position
   *
   * Emitted on the drop site when the user drops the data onto the widget.
   *
   * The signal handler must determine whether the pointer position is in a
   * drop zone or not. If it is not in a drop zone, it returns %FALSE and no
   * further processing is necessary.
   *
   * Otherwise, the handler returns %TRUE. In this case, this handler will
   * accept the drop. The handler must ensure that [method@Sit.Drop.finish]
   * is called to let the source know that the drop is done. The call to
   * [method@Sit.Drop.finish] must only be done when all data has been received.
   *
   * To receive the data, use one of the read functions provided by
   * [class@Sit.Drop] such as [method@Sit.Drop.read_async] or
   * [method@Sit.Drop.read_value_async].
   *
   * Returns: whether the drop is accepted at the given pointer position
   */
  signals[DROP] =
      g_signal_new (I_("drop"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    g_signal_accumulator_first_wins, NULL,
                    _sit_marshal_BOOLEAN__OBJECT_DOUBLE_DOUBLE,
                    G_TYPE_BOOLEAN, 3,
                    SIT_TYPE_DROP_OPERATION, G_TYPE_DOUBLE, G_TYPE_DOUBLE);
   g_signal_set_va_marshaller (signals[DROP],
                               SIT_TYPE_DROP_TARGET_ASYNC,
                               _sit_marshal_BOOLEAN__OBJECT_DOUBLE_DOUBLEv);
}

static void
sit_drop_target_async_init (SitDropTargetAsync *self)
{
}

/**
 * sit_drop_target_async_new:
 * @formats: (nullable) (transfer full): the supported data formats
 * @actions: the supported actions
 *
 * Creates a new `SitDropTargetAsync` object.
 *
 * Returns: the new `SitDropTargetAsync`
 */
SitDropTargetAsync *
sit_drop_target_async_new (SitContentFormats *formats,
                     SitDragAction      actions)
{
  SitDropTargetAsync *result;

  result = g_object_new (SIT_TYPE_DROP_TARGET_ASYNC,
                         "formats", formats,
                         "actions", actions,
                         NULL);

  g_clear_pointer (&formats, sit_content_formats_unref);

  return result;
}

/**
 * sit_drop_target_async_set_formats:
 * @self: a `SitDropTargetAsync`
 * @formats: (nullable): the supported data formats or %NULL for any format
 *
 * Sets the data formats that this drop target will accept.
 */
void
sit_drop_target_async_set_formats (SitDropTargetAsync *self,
                                   SitContentFormats  *formats)
{
  g_return_if_fail (SIT_IS_DROP_TARGET_ASYNC (self));

  if (self->formats == formats)
    return;

  if (self->formats)
    sit_content_formats_unref (self->formats);

  self->formats = formats;

  if (self->formats)
    sit_content_formats_ref (self->formats);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FORMATS]);
}

/**
 * sit_drop_target_async_get_formats:
 * @self: a `SitDropTargetAsync`
 *
 * Gets the data formats that this drop target accepts.
 *
 * If the result is %NULL, all formats are expected to be supported.
 *
 * Returns: (nullable) (transfer none): the supported data formats
 */
SitContentFormats *
sit_drop_target_async_get_formats (SitDropTargetAsync *self)
{
  g_return_val_if_fail (SIT_IS_DROP_TARGET_ASYNC (self), NULL);

  return self->formats;
}

/**
 * sit_drop_target_async_set_actions:
 * @self: a `SitDropTargetAsync`
 * @actions: the supported actions
 *
 * Sets the actions that this drop target supports.
 */
void
sit_drop_target_async_set_actions (SitDropTargetAsync *self,
                                   SitDragAction       actions)
{
  g_return_if_fail (SIT_IS_DROP_TARGET_ASYNC (self));

  if (self->actions == actions)
    return;

  self->actions = actions;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ACTIONS]);
}

/**
 * sit_drop_target_async_get_actions:
 * @self: a `SitDropTargetAsync`
 *
 * Gets the actions that this drop target supports.
 *
 * Returns: the actions that this drop target supports
 */
SitDragAction
sit_drop_target_async_get_actions (SitDropTargetAsync *self)
{
  g_return_val_if_fail (SIT_IS_DROP_TARGET_ASYNC (self), SIT_ACTION_NONE);

  return self->actions;
}

/**
 * sit_drop_target_async_reject_drop:
 * @self: a `SitDropTargetAsync`
 * @drop: the `SitDropOperation` of an ongoing drag operation
 *
 * Sets the @drop as not accepted on this drag site.
 *
 * This function should be used when delaying the decision
 * on whether to accept a drag or not until after reading
 * the data.
 */
void
sit_drop_target_async_reject_drop (SitDropTargetAsync *self,
                                   SitDropOperation            *drop)
{
  g_return_if_fail (SIT_IS_DROP_TARGET_ASYNC (self));
  g_return_if_fail (SIT_IS_DROP_OPERATION (drop));

  if (self->rejected)
    return;

  if (self->drop != drop)
    return;

  self->rejected = TRUE;
  sit_widget_unset_state_flags (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self)),
                                SIT_STATE_FLAG_DROP_ACTIVE);
}
