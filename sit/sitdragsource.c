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

#include "sitdragsourceprivate.h"

#include "sitgesturedrag.h"
#include "sitgesturesingleprivate.h"
#include "sitimagedefinitionprivate.h"
#include "sitnative.h"
#include "sitwidgetprivate.h"
#include "sitimageprivate.h"
#include "sitdragicon.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitpicture.h"
#include "sitsettingsprivate.h"
#include "sitgesturesingle.h"

#define MIN_TIME_TO_DND 100

/**
 * SitDragSource:
 *
 * An event controller to initiate Drag-And-Drop operations.
 *
 * `SitDragSource` can be set up with the necessary
 * ingredients for a DND operation ahead of time. This includes
 * the source for the data that is being transferred, in the form
 * of a [class@Sit.ContentProvider], the desired action, and the icon to
 * use during the drag operation. After setting it up, the drag
 * source must be added to a widget as an event controller, using
 * [method@Sit.Widget.add_controller].
 *
 * ```c
 * static void
 * my_widget_init (MyWidget *self)
 * {
 *   SitDragSource *drag_source = sit_drag_source_new ();
 *
 *   g_signal_connect (drag_source, "prepare", G_CALLBACK (on_drag_prepare), self);
 *   g_signal_connect (drag_source, "drag-begin", G_CALLBACK (on_drag_begin), self);
 *
 *   sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (drag_source));
 * }
 * ```
 *
 * Setting up the content provider and icon ahead of time only makes
 * sense when the data does not change. More commonly, you will want
 * to set them up just in time. To do so, `SitDragSource` has
 * [signal@Sit.DragSource::prepare] and [signal@Sit.DragSource::drag-begin]
 * signals.
 *
 * The ::prepare signal is emitted before a drag is started, and
 * can be used to set the content provider and actions that the
 * drag should be started with.
 *
 * ```c
 * static SitContentProvider *
 * on_drag_prepare (SitDragSource *source,
 *                  double         x,
 *                  double         y,
 *                  MyWidget      *self)
 * {
 *   // This widget supports two types of content: GFile objects
 *   // and SitTexture objects; SIT will handle the serialization
 *   // of these types automatically
 *   GFile *file = my_widget_get_file (self);
 *   SitTexture *texture = my_widget_get_texture (self);
 *
 *   return sit_content_provider_new_union ((SitContentProvider *[2]) {
 *       sit_content_provider_new_typed (G_TYPE_FILE, file),
 *       sit_content_provider_new_typed (SIT_TYPE_TEXTURE, texture),
 *     }, 2);
 * }
 * ```
 *
 * The ::drag-begin signal is emitted after the `SitDragOperation` object has
 * been created, and can be used to set up the drag icon.
 *
 * ```c
 * static void
 * on_drag_begin (SitDragSource *source,
 *                SitDragOperation       *drag,
 *                MyWidget      *self)
 * {
 *   // Set the widget as the drag icon
 *   SitPaintable *paintable = sit_widget_paintable_new (SIT_WIDGET (self));
 *   sit_drag_source_set_icon (source, paintable, 0, 0);
 *   g_object_unref (paintable);
 * }
 * ```
 *
 * During the DND operation, `SitDragSource` emits signals that
 * can be used to obtain updates about the status of the operation,
 * but it is not normally necessary to connect to any signals,
 * except for one case: when the supported actions include
 * %SIT_ACTION_MOVE, you need to listen for the
 * [signal@Sit.DragSource::drag-end] signal and delete the
 * data after it has been transferred.
 */

struct _SitDragSource
{
  SitGestureSingle parent_instance;

  SitContentProvider *content;
  SitDragAction actions;

  SitPaintable *paintable;
  int hot_x;
  int hot_y;

  double start_x;
  double start_y;

  guint timeout_id;

  SitDragOperation *drag;
};

struct _SitDragSourceClass
{
  SitGestureSingleClass parent_class;

  SitContentProvider *(* prepare) (SitDragSource *source,
                                  double         x,
                                  double         y);
};

enum {
  PROP_CONTENT = 1,
  PROP_ACTIONS,
  NUM_PROPERTIES
};

static GParamSpec *properties[NUM_PROPERTIES];

enum {
  PREPARE,
  DRAG_BEGIN,
  DRAG_END,
  DRAG_CANCEL,
  NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

static void sit_drag_source_dnd_finished_cb   (SitDragOperation             *drag,
                                               SitDragSource       *source);
static void sit_drag_source_cancel_cb         (SitDragOperation             *drag,
                                               SitDragCancelReason  reason,
                                               SitDragSource       *source);

static SitContentProvider *sit_drag_source_prepare (SitDragSource *source,
                                                    double         x,
                                                    double         y);

static void sit_drag_source_drag_begin (SitDragSource *source);

G_DEFINE_TYPE (SitDragSource, sit_drag_source, SIT_TYPE_GESTURE_SINGLE);

static void
sit_drag_source_init (SitDragSource *source)
{
  source->actions = SIT_ACTION_COPY;
}

static void
sit_drag_source_finalize (GObject *object)
{
  SitDragSource *source = SIT_DRAG_SOURCE (object);

  g_clear_object (&source->content);
  g_clear_object (&source->paintable);
  g_clear_handle_id (&source->timeout_id, g_source_remove);

  G_OBJECT_CLASS (sit_drag_source_parent_class)->finalize (object);
}

static void
sit_drag_source_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitDragSource *source = SIT_DRAG_SOURCE (object);

  switch (prop_id)
    {
    case PROP_CONTENT:
      sit_drag_source_set_content (source, g_value_get_object (value));
      break;

    case PROP_ACTIONS:
      sit_drag_source_set_actions (source, g_value_get_flags (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_drag_source_get_property (GObject    *object,
                              guint       prop_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitDragSource *source = SIT_DRAG_SOURCE (object);

  switch (prop_id)
    {
    case PROP_CONTENT:
      g_value_set_object (value, sit_drag_source_get_content (source));
      break;

    case PROP_ACTIONS:
      g_value_set_flags (value, sit_drag_source_get_actions (source));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static gboolean
sit_drag_source_filter_event (SitEventController *controller,
                              SitEvent           *event)
{
  /* Let touchpad swipe events go through, only if they match n-points  */
  if (sit_event_get_event_type (event) == SIT_TOUCHPAD_SWIPE)
    {
      guint n_points;
      guint n_fingers;

      g_object_get (G_OBJECT (controller), "n-points", &n_points, NULL);
      n_fingers = sit_touchpad_event_get_n_fingers (event);

      if (n_fingers == n_points)
        return FALSE;
      else
        return TRUE;
    }

  return SIT_EVENT_CONTROLLER_CLASS (sit_drag_source_parent_class)->filter_event (controller, event);
}

static gboolean
drag_timeout (gpointer user_data)
{
  SitDragSource *source = user_data;

  source->timeout_id = 0;

  return G_SOURCE_REMOVE;
}

static void
sit_drag_source_begin (SitGesture       *gesture,
                       SitEventSequence *sequence)
{
  SitDragSource *source = SIT_DRAG_SOURCE (gesture);
  SitEventSequence *current;

  current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  source->timeout_id = g_timeout_add (MIN_TIME_TO_DND, drag_timeout, source);

  sit_gesture_get_point (gesture, current, &source->start_x, &source->start_y);
}

static void
sit_drag_source_update (SitGesture       *gesture,
                        SitEventSequence *sequence)
{
  SitDragSource *source = SIT_DRAG_SOURCE (gesture);
  SitWidget *widget;
  double x, y;

  if (!sit_gesture_is_recognized (gesture))
    return;

  sit_gesture_get_point (gesture, sequence, &x, &y);

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));

  if (sit_drag_check_threshold_double (widget, source->start_x, source->start_y, x, y) &&
      !source->timeout_id)
    {
      sit_drag_source_drag_begin (source);
    }
}

static void
sit_drag_source_class_init (SitDragSourceClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (class);
  SitGestureClass *gesture_class = SIT_GESTURE_CLASS (class);

  object_class->finalize = sit_drag_source_finalize;
  object_class->set_property = sit_drag_source_set_property;
  object_class->get_property = sit_drag_source_get_property;

  controller_class->filter_event = sit_drag_source_filter_event;

  gesture_class->begin = sit_drag_source_begin;
  gesture_class->update = sit_drag_source_update;
  gesture_class->end = NULL;

  class->prepare = sit_drag_source_prepare;

  /**
   * SitDragSource:content:
   *
   * The data that is offered by drag operations from this source.
   */
  properties[PROP_CONTENT] =
       g_param_spec_object ("content", NULL, NULL,
                           SIT_TYPE_CONTENT_PROVIDER,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragSource:actions:
   *
   * The actions that are supported by drag operations from the source.
   *
   * Note that you must handle the [signal@Sit.DragSource::drag-end] signal
   * if the actions include %SIT_ACTION_MOVE.
   */
  properties[PROP_ACTIONS] =
       g_param_spec_flags ("actions", NULL, NULL,
                           SIT_TYPE_DRAG_ACTION, SIT_ACTION_COPY,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  /**
   * SitDragSource::prepare:
   * @source: the `SitDragSource`
   * @x: the X coordinate of the drag starting point
   * @y: the Y coordinate of the drag starting point
   *
   * Emitted when a drag is about to be initiated.
   *
   * It returns the `SitContentProvider` to use for the drag that is about
   * to start. The default handler for this signal returns the value of
   * the [property@Sit.DragSource:content] property, so if you set up that
   * property ahead of time, you don't need to connect to this signal.
   *
   * Returns: (transfer full) (nullable): a `SitContentProvider`
   */
  signals[PREPARE] =
      g_signal_new (I_("prepare"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (SitDragSourceClass, prepare),
                    g_signal_accumulator_first_wins, NULL,
                    _sit_marshal_OBJECT__DOUBLE_DOUBLE,
                    SIT_TYPE_CONTENT_PROVIDER, 2,
                    G_TYPE_DOUBLE, G_TYPE_DOUBLE);
  g_signal_set_va_marshaller (signals[PREPARE],
                              SIT_TYPE_DRAG_SOURCE,
                              _sit_marshal_OBJECT__DOUBLE_DOUBLEv);

  /**
   * SitDragSource::drag-begin:
   * @source: the `SitDragSource`
   * @drag: the `SitDragOperation` object
   *
   * Emitted on the drag source when a drag is started.
   *
   * It can be used to e.g. set a custom drag icon with
   * [method@Sit.DragSource.set_icon].
   */
  signals[DRAG_BEGIN] =
      g_signal_new (I_("drag-begin"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 1,
                    SIT_TYPE_DRAG_OPERATION);

  /**
   * SitDragSource::drag-end:
   * @source: the `SitDragSource`
   * @drag: the `SitDragOperation` object
   * @delete_data: %TRUE if the drag was performing %SIT_ACTION_MOVE,
   *    and the data should be deleted
   *
   * Emitted on the drag source when a drag is finished.
   *
   * A typical reason to connect to this signal is to undo
   * things done in [signal@Sit.DragSource::prepare] or
   * [signal@Sit.DragSource::drag-begin] handlers.
   */
  signals[DRAG_END] =
      g_signal_new (I_("drag-end"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    _sit_marshal_VOID__OBJECT_BOOLEAN,
                    G_TYPE_NONE, 2,
                    SIT_TYPE_DRAG_OPERATION,
                    G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (signals[DRAG_END],
                              SIT_TYPE_DRAG_SOURCE,
                              _sit_marshal_VOID__OBJECT_BOOLEANv);

  /**
   * SitDragSource::drag-cancel:
   * @source: the `SitDragSource`
   * @drag: the `SitDragOperation` object
   * @reason: information on why the drag failed
   *
   * Emitted on the drag source when a drag has failed.
   *
   * The signal handler may handle a failed drag operation based on
   * the type of error. It should return %TRUE if the failure has been handled
   * and the default "drag operation failed" animation should not be shown.
   *
   * Returns: %TRUE if the failed drag operation has been already handled
   */
  signals[DRAG_CANCEL] =
      g_signal_new (I_("drag-cancel"),
                    G_TYPE_FROM_CLASS (class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    _sit_boolean_handled_accumulator, NULL,
                    _sit_marshal_BOOLEAN__OBJECT_ENUM,
                    G_TYPE_BOOLEAN, 2,
                    SIT_TYPE_DRAG_OPERATION,
                    SIT_TYPE_DRAG_CANCEL_REASON);
  g_signal_set_va_marshaller (signals[DRAG_CANCEL],
                              G_TYPE_FROM_CLASS (class),
                              _sit_marshal_BOOLEAN__OBJECT_ENUMv);
}

static SitContentProvider *
sit_drag_source_prepare (SitDragSource *source,
                         double         x,
                         double         y)
{
  if (source->actions == 0)
    return NULL;

  if (source->content == NULL)
    return NULL;

  return g_object_ref (source->content);
}

static void
drag_end (SitDragSource *source,
          gboolean       success)
{
  gboolean delete_data;

  g_signal_handlers_disconnect_by_func (source->drag, sit_drag_source_dnd_finished_cb, source);
  g_signal_handlers_disconnect_by_func (source->drag, sit_drag_source_cancel_cb, source);

  delete_data = success && sit_drag_operation_get_selected_action (source->drag) == SIT_ACTION_MOVE;

  g_signal_emit (source, signals[DRAG_END], 0, source->drag, delete_data);

  sit_drag_operation_drop_done (source->drag, success);
  g_clear_object (&source->drag);
  g_clear_handle_id (&source->timeout_id, g_source_remove);
  g_object_unref (source);
}

static void
sit_drag_source_dnd_finished_cb (SitDragOperation       *drag,
                                 SitDragSource *source)
{
  drag_end (source, TRUE);
}

static void
sit_drag_source_cancel_cb (SitDragOperation             *drag,
                           SitDragCancelReason  reason,
                           SitDragSource       *source)
{
  gboolean success = FALSE;

  g_signal_emit (source, signals[DRAG_CANCEL], 0, source->drag, reason, &success);
  drag_end (source, success);
}

static void
sit_drag_source_ensure_icon (SitDragSource *self,
                             SitDragOperation       *drag)
{
  SitContentProvider *provider;
  SitWidget *icon, *child;
  SitContentFormats *formats;
  const GType *types;
  gsize i, n_types;

  icon = sit_drag_icon_get_for_drag (drag);
  /* If an icon has been set already, we don't need to set one. */
  if (sit_drag_icon_get_child (SIT_DRAG_ICON (icon)))
    return;

  if (self->paintable)
    {
      sit_drag_icon_set_from_paintable (drag,
                                        self->paintable,
                                        self->hot_x,
                                        self->hot_y);
      return;
    }

  sit_drag_operation_set_hotspot (drag, -2, -2);

  provider = sit_drag_operation_get_content (drag);
  formats = sit_content_provider_ref_formats (provider);
  types = sit_content_formats_get_gtypes (formats, &n_types);
  for (i = 0; i < n_types; i++)
    {
      GValue value = G_VALUE_INIT;

      g_value_init (&value, types[i]);
      if (sit_content_provider_get_value (provider, &value, NULL))
        {
          child = sit_drag_icon_create_widget_for_value (&value);

          if (child)
            {
              sit_drag_icon_set_child (SIT_DRAG_ICON (icon), child);
              g_value_unset (&value);
              sit_content_formats_unref (formats);
              return;
            }
        }
      g_value_unset (&value);
    }

  sit_content_formats_unref (formats);
  child = sit_image_new_from_icon_name ("text-x-generic");
  sit_image_set_icon_size (SIT_IMAGE (child), SIT_ICON_SIZE_LARGE);
  sit_drag_icon_set_child (SIT_DRAG_ICON (icon), child);
}

static void
sit_drag_source_drag_begin (SitDragSource *source)
{
  SitWidget *widget;
  SitDevice *device, *pointer;
  SitSeat *seat;
  graphene_point_t p;
  SitNative *native;
  SitSurface *surface;
  double px, py;
  double dx, dy;
  SitContentProvider *content = NULL;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  device = sit_gesture_get_device (SIT_GESTURE (source));
  seat = sit_device_get_seat (device);

  if (device == sit_seat_get_keyboard (seat))
    pointer = sit_seat_get_pointer (seat);
  else
    pointer = device;

  native = sit_widget_get_native (widget);
  surface = sit_native_get_surface (native);

  if (!sit_widget_compute_point (widget, SIT_WIDGET (native),
                                 &GRAPHENE_POINT_INIT (source->start_x, source->start_y),
                                 &p))
    return;

  sit_surface_get_device_position (surface, pointer, &px, &py, NULL);

  dx = round (px - p.x);
  dy = round (py - p.y);

  g_signal_emit (source, signals[PREPARE], 0, source->start_x, source->start_y, &content);
  if (!content)
    return;

  source->drag = sit_drag_operation_begin (surface, pointer, content, source->actions, dx, dy);

  g_object_unref (content);

  if (source->drag == NULL)
    return;

  sit_widget_reset_controllers (widget);

  g_signal_emit (source, signals[DRAG_BEGIN], 0, source->drag);

  sit_drag_source_ensure_icon (source, source->drag);

  /* Keep the source alive until the drag is done */
  g_object_ref (source);

  g_signal_connect (source->drag, "dnd-finished",
                    G_CALLBACK (sit_drag_source_dnd_finished_cb), source);
  g_signal_connect (source->drag, "cancel",
                    G_CALLBACK (sit_drag_source_cancel_cb), source);
}

/**
 * sit_drag_source_new:
 *
 * Creates a new `SitDragSource` object.
 *
 * Returns: the new `SitDragSource`
 */
SitDragSource *
sit_drag_source_new (void)
{
  return g_object_new (SIT_TYPE_DRAG_SOURCE, NULL);
}

/**
 * sit_drag_source_get_content:
 * @source: a `SitDragSource`
 *
 * Gets the current content provider of a `SitDragSource`.
 *
 * Returns: (nullable) (transfer none): the `SitContentProvider` of @source
 */
SitContentProvider *
sit_drag_source_get_content (SitDragSource *source)
{
  g_return_val_if_fail (SIT_IS_DRAG_SOURCE (source), NULL);

  return source->content;
}

/**
 * sit_drag_source_set_content:
 * @source: a `SitDragSource`
 * @content: (nullable): a `SitContentProvider`
 *
 * Sets a content provider on a `SitDragSource`.
 *
 * When the data is requested in the cause of a DND operation,
 * it will be obtained from the content provider.
 *
 * This function can be called before a drag is started,
 * or in a handler for the [signal@Sit.DragSource::prepare] signal.
 *
 * You may consider setting the content provider back to
 * %NULL in a [signal@Sit.DragSource::drag-end] signal handler.
 */
void
sit_drag_source_set_content (SitDragSource      *source,
                             SitContentProvider *content)
{
  g_return_if_fail (SIT_IS_DRAG_SOURCE (source));

  if (!g_set_object (&source->content, content))
    return;

  g_object_notify_by_pspec (G_OBJECT (source), properties[PROP_CONTENT]);
}

/**
 * sit_drag_source_get_actions:
 * @source: a `SitDragSource`
 *
 * Gets the actions that are currently set on the `SitDragSource`.
 *
 * Returns: the actions set on @source
 */
SitDragAction
sit_drag_source_get_actions (SitDragSource *source)
{
  g_return_val_if_fail (SIT_IS_DRAG_SOURCE (source), SIT_ACTION_NONE);

  return source->actions;
}

/**
 * sit_drag_source_set_actions:
 * @source: a `SitDragSource`
 * @actions: the actions to offer
 *
 * Sets the actions on the `SitDragSource`.
 *
 * During a DND operation, the actions are offered to potential
 * drop targets. If @actions include %SIT_ACTION_MOVE, you need
 * to listen to the [signal@Sit.DragSource::drag-end] signal and
 * handle @delete_data being %TRUE.
 *
 * This function can be called before a drag is started,
 * or in a handler for the [signal@Sit.DragSource::prepare] signal.
 */
void
sit_drag_source_set_actions (SitDragSource *source,
                             SitDragAction  actions)
{
  g_return_if_fail (SIT_IS_DRAG_SOURCE (source));

  if (source->actions == actions)
    return;

  source->actions = actions;

  g_object_notify_by_pspec (G_OBJECT (source), properties[PROP_ACTIONS]);
}

/**
 * sit_drag_source_set_icon:
 * @source: a `SitDragSource`
 * @paintable: (nullable): the `SitPaintable` to use as icon
 * @hot_x: the hotspot X coordinate on the icon
 * @hot_y: the hotspot Y coordinate on the icon
 *
 * Sets a paintable to use as icon during DND operations.
 *
 * The hotspot coordinates determine the point on the icon
 * that gets aligned with the hotspot of the cursor.
 *
 * If @paintable is %NULL, a default icon is used.
 *
 * This function can be called before a drag is started, or in
 * a [signal@Sit.DragSource::prepare] or
 * [signal@Sit.DragSource::drag-begin] signal handler.
 */
void
sit_drag_source_set_icon (SitDragSource *source,
                          SitPaintable  *paintable,
                          int            hot_x,
                          int            hot_y)
{
  g_return_if_fail (SIT_IS_DRAG_SOURCE (source));

  g_set_object (&source->paintable, paintable);

  source->hot_x = hot_x;
  source->hot_y = hot_y;
}

/**
 * sit_drag_source_get_drag:
 * @source: a `SitDragSource`
 *
 * Returns the underlying `SitDragOperation` object for an ongoing drag.
 *
 * Returns: (nullable) (transfer none): the `SitDragOperation` of the current
 *   drag operation
 */
SitDragOperation *
sit_drag_source_get_drag (SitDragSource *source)
{
  g_return_val_if_fail (SIT_IS_DRAG_SOURCE (source), NULL);

  return source->drag;
}

/**
 * sit_drag_source_drag_cancel:
 * @source: a `SitDragSource`
 *
 * Cancels a currently ongoing drag operation.
 */
void
sit_drag_source_drag_cancel (SitDragSource *source)
{
  g_return_if_fail (SIT_IS_DRAG_SOURCE (source));

  if (source->drag)
    {
      gboolean success = FALSE;

      g_signal_emit (source, signals[DRAG_CANCEL], 0, source->drag, SIT_DRAG_CANCEL_ERROR, &success);
      drag_end (source, FALSE);
    }
}

/**
 * sit_drag_check_threshold: (method)
 * @widget: a widget
 * @start_x: X coordinate of start of drag
 * @start_y: Y coordinate of start of drag
 * @current_x: current X coordinate
 * @current_y: current Y coordinate
 *
 * Checks to see if a drag movement has passed the SIT drag threshold.
 *
 * Returns: true if the drag threshold has been passed
 */
gboolean
sit_drag_check_threshold (SitWidget *widget,
                          int        start_x,
                          int        start_y,
                          int        current_x,
                          int        current_y)
{
  int drag_threshold;

  g_return_val_if_fail (SIT_IS_WIDGET (widget), FALSE);

  drag_threshold = sit_settings_get_dnd_drag_threshold (sit_widget_get_settings (widget));

  return (ABS (current_x - start_x) > drag_threshold ||
          ABS (current_y - start_y) > drag_threshold);
}

gboolean
sit_drag_check_threshold_double (SitWidget *widget,
                                 double     start_x,
                                 double     start_y,
                                 double     current_x,
                                 double     current_y)
{
  int drag_threshold;

  g_return_val_if_fail (SIT_IS_WIDGET (widget), FALSE);

  drag_threshold = sit_settings_get_dnd_drag_threshold (sit_widget_get_settings (widget));

  return (ABS (current_x - start_x) > drag_threshold ||
          ABS (current_y - start_y) > drag_threshold);
}
