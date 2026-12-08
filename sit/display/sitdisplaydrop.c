/*
 * Copyright © 2018 Benjamin Otte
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
 * SitDropOperation:
 *
 * Represents the target of an ongoing DND operation.
 *
 * Possible drop sites get informed about the status of the ongoing drag
 * operation with events of type `SIT_DRAG_ENTER`, `SIT_DRAG_LEAVE`,
 * `SIT_DRAG_MOTION` and `SIT_DROP_START`. The `SitDropOperation` object can be obtained
 * from these [class@Sit.Event] types using [method@Sit.DNDEvent.get_drop].
 *
 * The actual data transfer is initiated from the target side via an async
 * read, using one of the `SitDropOperation` methods for this purpose:
 * [method@Sit.Drop.read_async] or [method@Sit.Drop.read_value_async].
 *
 * SIT provides a higher level abstraction based on top of these functions,
 * and so they are not normally needed in SIT applications. See the
 * "Drag and Drop" section of the SIT documentation for more information.
 */

#include "config.h"

#include "sitdisplaydropprivate.h"

#include "sitcontentdeserializer.h"
#include "sitcontentformats.h"
#include "sitcontentprovider.h"
#include "sitcontentserializer.h"
#include "sitcursor.h"
#include "sitdisplay.h"
#include "sitdragprivate.h"
#include "sitdisplayenumtypes.h"
#include "siteventsprivate.h"
#include <glib/gi18n-lib.h>
#include "sitpipeiostreamprivate.h"
#include "sitsurface.h"

typedef struct _SitDropOperationPrivate SitDropOperationPrivate;

struct _SitDropOperationPrivate {
  SitDevice *device;
  SitDragOperation *drag;
  SitContentFormats *formats;
  SitSurface *surface;
  SitDragAction actions;

  guint entered : 1;            /* TRUE if we got an enter event but not a leave event yet */
  enum {
    SIT_DROP_STATE_NONE,        /* pointer is dragging along */
    SIT_DROP_STATE_DROPPING,    /* DROP_START has been sent */
    SIT_DROP_STATE_FINISHED     /* sit_drop_operation_finish() has been called */
  } state : 2;
};

enum {
  PROP_0,
  PROP_ACTIONS,
  PROP_DEVICE,
  PROP_DISPLAY,
  PROP_DRAG,
  PROP_FORMATS,
  PROP_SURFACE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitDropOperation, sit_drop_operation, G_TYPE_OBJECT)

static void
sit_drop_operation_default_status (SitDropOperation       *self,
                         SitDragAction  actions,
                         SitDragAction  preferred)
{
}

static void
sit_drop_operation_read_local_write_done (GObject      *drag,
                                GAsyncResult *result,
                                gpointer      stream)
{
  /* we don't care about the error, we just want to clean up */
  sit_drag_operation_write_finish (SIT_DRAG_OPERATION (drag), result, NULL);

  /* XXX: Do we need to close_async() here? */
  g_output_stream_close (stream, NULL, NULL);

  g_object_unref (stream);
}

static void
sit_drop_operation_read_local_async (SitDropOperation             *self,
                           SitContentFormats   *formats,
                           int                  io_priority,
                           GCancellable        *cancellable,
                           GAsyncReadyCallback  callback,
                           gpointer             user_data)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitContentFormats *content_formats;
  const char *mime_type;
  GTask *task;
  SitContentProvider *content;

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_drop_operation_read_local_async);

  if (priv->drag == NULL)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                                     _("Drag’n’drop from other applications is not supported."));
      g_object_unref (task);
      return;
    }

  g_object_get (priv->drag, "content", &content, NULL);
  content_formats = sit_content_provider_ref_formats (content);
  g_object_unref (content);
  content_formats = sit_content_formats_union_serialize_mime_types (content_formats);
  mime_type = sit_content_formats_match_mime_type (content_formats, formats);

  if (mime_type != NULL)
    {
      GOutputStream *output_stream;
      GIOStream *stream;

      stream = sit_pipe_io_stream_new ();
      output_stream = g_io_stream_get_output_stream (stream);
      sit_drag_operation_write_async (priv->drag,
                                    mime_type,
                                    output_stream,
                                    io_priority,
                                    cancellable,
                                    sit_drop_operation_read_local_write_done,
                                    g_object_ref (output_stream));
      g_task_set_task_data (task, (gpointer) mime_type, NULL);
      g_task_return_pointer (task, g_object_ref (g_io_stream_get_input_stream (stream)), g_object_unref);

      g_object_unref (stream);
    }
  else
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                                     _("No compatible formats to transfer contents."));
    }

  sit_content_formats_unref (content_formats);
  g_object_unref (task);
}

static GInputStream *
sit_drop_operation_read_local_finish (SitDropOperation         *self,
                            GAsyncResult    *result,
                            const char     **out_mime_type,
                            GError         **error)
{
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_drop_operation_read_local_async, NULL);

  if (out_mime_type)
    *out_mime_type = g_task_get_task_data (G_TASK (result));

  return g_task_propagate_pointer (G_TASK (result), error);
}

static void
sit_drop_operation_add_formats (SitDropOperation           *self,
                      SitContentFormats *formats)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  formats = sit_content_formats_union_deserialize_gtypes (sit_content_formats_ref (formats));

  if (priv->formats)
    {
      formats = sit_content_formats_union (formats, priv->formats);
      sit_content_formats_unref (priv->formats);
    }

  priv->formats = formats;
}

static void
sit_drop_operation_set_property (GObject      *gobject,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitDropOperation *self = SIT_DROP_OPERATION (gobject);
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  switch (prop_id)
    {
    case PROP_ACTIONS:
      sit_drop_operation_set_actions (self, g_value_get_flags (value));
      break;

    case PROP_DEVICE:
      priv->device = g_value_dup_object (value);
      g_assert (priv->device != NULL);
      if (priv->surface)
        g_assert (sit_surface_get_display (priv->surface) == sit_device_get_display (priv->device));
      break;

    case PROP_DRAG:
      priv->drag = g_value_dup_object (value);
      if (priv->drag)
        sit_drop_operation_add_formats (self, sit_drag_operation_get_formats (priv->drag));
      break;

    case PROP_FORMATS:
      sit_drop_operation_add_formats (self, g_value_get_boxed (value));
      g_assert (priv->formats != NULL);
      break;

    case PROP_SURFACE:
      priv->surface = g_value_dup_object (value);
      g_assert (priv->surface != NULL);
      if (priv->device)
        g_assert (sit_surface_get_display (priv->surface) == sit_device_get_display (priv->device));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_drop_operation_get_property (GObject    *gobject,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitDropOperation *self = SIT_DROP_OPERATION (gobject);
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  switch (prop_id)
    {
    case PROP_ACTIONS:
      g_value_set_flags (value, priv->actions);
      break;

    case PROP_DEVICE:
      g_value_set_object (value, priv->device);
      break;

    case PROP_DISPLAY:
      g_value_set_object (value, sit_device_get_display (priv->device));
      break;

    case PROP_DRAG:
      g_value_set_object (value, priv->drag);
      break;

    case PROP_FORMATS:
      g_value_set_boxed (value, priv->formats);
      break;

    case PROP_SURFACE:
      g_value_set_object (value, priv->surface);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_drop_operation_finalize (GObject *object)
{
  SitDropOperation *self = SIT_DROP_OPERATION (object);
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  /* someone forgot to send a LEAVE signal */
  g_warn_if_fail (!priv->entered);

  /* Should we emit finish() here if necessary?
   * For now that's the backends' job
   */
  g_warn_if_fail (priv->state != SIT_DROP_STATE_DROPPING);

  g_clear_object (&priv->device);
  g_clear_object (&priv->drag);
  g_clear_object (&priv->surface);
  g_clear_pointer (&priv->formats, sit_content_formats_unref);

  G_OBJECT_CLASS (sit_drop_operation_parent_class)->finalize (object);
}

static void
sit_drop_operation_class_init (SitDropOperationClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  klass->status = sit_drop_operation_default_status;

  object_class->get_property = sit_drop_operation_get_property;
  object_class->set_property = sit_drop_operation_set_property;
  object_class->finalize = sit_drop_operation_finalize;

  /**
   * SitDropOperation:actions:
   *
   * The possible actions for this drop
   */
  properties[PROP_ACTIONS] =
    g_param_spec_flags ("actions", NULL, NULL,
                         SIT_TYPE_DRAG_ACTION,
                         SIT_ACTION_ALL,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropOperation:device:
   *
   * The `SitDevice` performing the drop
   */
  properties[PROP_DEVICE] =
    g_param_spec_object ("device", NULL, NULL,
                         SIT_TYPE_DEVICE,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropOperation:display:
   *
   * The `SitDisplay` that the drop belongs to.
   */
  properties[PROP_DISPLAY] =
    g_param_spec_object ("display", NULL, NULL,
                         SIT_TYPE_DISPLAY,
                         G_PARAM_READABLE |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropOperation:drag:
   *
   * The `SitDragOperation` that initiated this drop
   */
  properties[PROP_DRAG] =
    g_param_spec_object ("drag", NULL, NULL,
                         SIT_TYPE_DRAG_OPERATION,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropOperation:formats:
   *
   * The possible formats that the drop can provide its data in.
   */
  properties[PROP_FORMATS] =
    g_param_spec_boxed ("formats", NULL, NULL,
                        SIT_TYPE_CONTENT_FORMATS,
                        G_PARAM_READWRITE |
                        G_PARAM_CONSTRUCT_ONLY |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDropOperation:surface:
   *
   * The `SitSurface` the drop happens on
   */
  properties[PROP_SURFACE] =
    g_param_spec_object ("surface", NULL, NULL,
                         SIT_TYPE_SURFACE,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

static void
sit_drop_operation_init (SitDropOperation *self)
{
}

/**
 * sit_drop_operation_get_display:
 * @self: a `SitDropOperation`
 *
 * Gets the `SitDisplay` that @self was created for.
 *
 * Returns: (transfer none): a `SitDisplay`
 */
SitDisplay *
sit_drop_operation_get_display (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), NULL);

  return sit_device_get_display (priv->device);
}

/**
 * sit_drop_operation_get_device:
 * @self: a `SitDropOperation`
 *
 * Returns the `SitDevice` performing the drop.
 *
 * Returns: (transfer none): The `SitDevice` performing the drop.
 */
SitDevice *
sit_drop_operation_get_device (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), NULL);

  return priv->device;
}

/**
 * sit_drop_operation_get_formats:
 * @self: a `SitDropOperation`
 *
 * Returns the `SitContentFormats` that the drop offers the data
 * to be read in.
 *
 * Returns: (transfer none): The possible `SitContentFormats`
 */
SitContentFormats *
sit_drop_operation_get_formats (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), NULL);

  return priv->formats;
}

/**
 * sit_drop_operation_get_surface:
 * @self: a `SitDropOperation`
 *
 * Returns the `SitSurface` performing the drop.
 *
 * Returns: (transfer none): The `SitSurface` performing the drop.
 */
SitSurface *
sit_drop_operation_get_surface (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), NULL);

  return priv->surface;
}

/**
 * sit_drop_operation_get_actions:
 * @self: a `SitDropOperation`
 *
 * Returns the possible actions for this `SitDropOperation`.
 *
 * If this value contains multiple actions - i.e.
 * [func@Sit.DragAction.is_unique] returns false for the result -
 * [method@Sit.Drop.finish] must choose the action to use when
 * accepting the drop. This will only happen if you passed
 * `SIT_ACTION_ASK` as one of the possible actions in
 * [method@Sit.Drop.status]. `SIT_ACTION_ASK` itself will not
 * be included in the actions returned by this function.
 *
 * This value may change over the lifetime of the [class@Sit.Drop]
 * both as a response to source side actions as well as to calls to
 * [method@Sit.Drop.status] or [method@Sit.Drop.finish]. The source
 * side will not change this value anymore once a drop has started.
 *
 * Returns: The possible `SitDragActions`
 */
SitDragAction
sit_drop_operation_get_actions (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), SIT_ACTION_NONE);

  return priv->actions;
}

void
sit_drop_operation_set_actions (SitDropOperation       *self,
                      SitDragAction  actions)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_if_fail (SIT_IS_DROP_OPERATION (self));
  g_return_if_fail (priv->state == SIT_DROP_STATE_NONE);
  g_return_if_fail ((actions & SIT_ACTION_ASK) == 0);

  if (priv->actions == actions)
    return;

  priv->actions = actions;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ACTIONS]);
}

/**
 * sit_drop_operation_get_drag:
 * @self: a `SitDropOperation`
 *
 * If this is an in-app drag-and-drop operation, returns the `SitDragOperation`
 * that corresponds to this drop.
 *
 * If it is not, `NULL` is returned.
 *
 * Returns: (transfer none) (nullable): the corresponding `SitDragOperation`
 */
SitDragOperation *
sit_drop_operation_get_drag (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), 0);

  return priv->drag;
}

/**
 * sit_drop_operation_status:
 * @self: a `SitDropOperation`
 * @actions: Supported actions of the destination, or `SIT_ACTION_NONE` to
 *    indicate that a drop will not be accepted
 * @preferred: A unique action that's a member of @actions indicating the
 *    preferred action
 *
 * Selects all actions that are potentially supported by the destination.
 *
 * When calling this function, do not restrict the passed in actions to
 * the ones provided by [method@Sit.Drop.get_actions]. Those actions may
 * change in the future, even depending on the actions you provide here.
 *
 * The @preferred action is a hint to the drag-and-drop mechanism about which
 * action to use when multiple actions are possible.
 *
 * This function should be called by drag destinations in response to
 * `SIT_DRAG_ENTER` or `SIT_DRAG_MOTION` events. If the destination does
 * not yet know the exact actions it supports, it should set any possible
 * actions first and then later call this function again.
 */
void
sit_drop_operation_status (SitDropOperation       *self,
                 SitDragAction  actions,
                 SitDragAction  preferred)
{
#ifndef G_DISABLE_CHECKS
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
#endif

  g_return_if_fail (SIT_IS_DROP_OPERATION (self));
  g_return_if_fail (priv->state != SIT_DROP_STATE_FINISHED);
  g_return_if_fail (sit_drag_action_is_unique (preferred));
  g_return_if_fail ((preferred & actions) == preferred);

  SIT_DROP_OPERATION_GET_CLASS (self)->status (self, actions, preferred);
}

/**
 * sit_drop_operation_finish:
 * @self: a `SitDropOperation`
 * @action: the action performed by the destination or `SIT_ACTION_NONE` if the
 *   drop failed
 *
 * Ends the drag operation after a drop.
 *
 * The @action must be a single action selected from the actions
 * available via [method@Sit.Drop.get_actions].
 */
void
sit_drop_operation_finish (SitDropOperation       *self,
                 SitDragAction  action)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_if_fail (SIT_IS_DROP_OPERATION (self));
  g_return_if_fail (priv->state == SIT_DROP_STATE_DROPPING);
  g_return_if_fail (sit_drag_action_is_unique (action));

  SIT_DROP_OPERATION_GET_CLASS (self)->finish (self, action);

  priv->state = SIT_DROP_STATE_FINISHED;
}

gboolean
sit_drop_operation_is_finished (SitDropOperation *self)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), FALSE);

  return priv->state == SIT_DROP_STATE_FINISHED;
}

static void
sit_drop_operation_read_internal (SitDropOperation             *self,
                        SitContentFormats   *formats,
                        int                  io_priority,
                        GCancellable        *cancellable,
                        GAsyncReadyCallback  callback,
                        gpointer             user_data)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);

  g_return_if_fail (priv->state != SIT_DROP_STATE_FINISHED);

  if (priv->drag)
    {
      sit_drop_operation_read_local_async (self,
                                 formats,
                                 io_priority,
                                 cancellable,
                                 callback,
                                 user_data);
    }
  else
    {
      SIT_DROP_OPERATION_GET_CLASS (self)->read_async (self,
                                             formats,
                                             io_priority,
                                             cancellable,
                                             callback,
                                             user_data);
    }
}

/**
 * sit_drop_operation_read_async:
 * @self: a `SitDropOperation`
 * @mime_types: (array zero-terminated=1) (element-type utf8):
 *   pointer to an array of mime types
 * @io_priority: the I/O priority for the read operation
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): a `GAsyncReadyCallback` to call when
 *   the request is satisfied
 * @user_data: the data to pass to @callback
 *
 * Asynchronously read the dropped data from a `SitDropOperation`
 * in a format that complies with one of the mime types.
 */
void
sit_drop_operation_read_async (SitDropOperation             *self,
                     const char         **mime_types,
                     int                  io_priority,
                     GCancellable        *cancellable,
                     GAsyncReadyCallback  callback,
                     gpointer             user_data)
{
  SitContentFormats *formats;

  g_return_if_fail (SIT_IS_DROP_OPERATION (self));
  g_return_if_fail (mime_types != NULL && mime_types[0] != NULL);
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  formats = sit_content_formats_new (mime_types, g_strv_length ((char **) mime_types));

  sit_drop_operation_read_internal (self, formats, io_priority, cancellable, callback, user_data);

  sit_content_formats_unref (formats);
}

/**
 * sit_drop_operation_read_finish:
 * @self: a `SitDropOperation`
 * @result: a `GAsyncResult`
 * @out_mime_type: (out) (type utf8) (transfer none): return location for the used mime type
 * @error: (nullable): location to store error information on failure
 *
 * Finishes an async drop read operation.
 *
 * Note that you must not use blocking read calls on the returned stream
 * in the SIT thread, since some platforms might require communication with
 * SIT to complete the data transfer. You can use async APIs such as
 * g_input_stream_read_bytes_async().
 *
 * See [method@Sit.Drop.read_async].
 *
 * Returns: (nullable) (transfer full): the `GInputStream`
 */
GInputStream *
sit_drop_operation_read_finish (SitDropOperation       *self,
                      GAsyncResult  *result,
                      const char   **out_mime_type,
                      GError       **error)
{
  g_return_val_if_fail (SIT_IS_DROP_OPERATION (self), NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  if (g_async_result_is_tagged (result, sit_drop_operation_read_local_async))
    {
      return sit_drop_operation_read_local_finish (self, result, out_mime_type, error);
    }
  else
    {
      return SIT_DROP_OPERATION_GET_CLASS (self)->read_finish (self, result, out_mime_type, error);
    }
}

static void
sit_drop_operation_read_value_done (GObject      *source,
                          GAsyncResult *result,
                          gpointer      data)
{
  GTask *task = data;
  GError *error = NULL;
  GValue *value;

  value = g_task_get_task_data (task);

  if (!sit_content_deserialize_finish (result, value, &error))
    g_task_return_error (task, error);
  else
    g_task_return_pointer (task, value, NULL);

  g_object_unref (task);
}

static void
sit_drop_operation_read_value_got_stream (GObject      *source,
                                GAsyncResult *result,
                                gpointer      data)
{
  GInputStream *stream;
  GError *error = NULL;
  GTask *task = data;
  const char *mime_type;

  stream = sit_drop_operation_read_finish (SIT_DROP_OPERATION (source), result, &mime_type, &error);
  if (stream == NULL)
    {
      g_task_return_error (task, error);
      g_object_unref (task);
      return;
    }

  sit_content_deserialize_async (stream,
                                 mime_type,
                                 G_VALUE_TYPE (g_task_get_task_data (task)),
                                 g_task_get_priority (task),
                                 g_task_get_cancellable (task),
                                 sit_drop_operation_read_value_done,
                                 task);
  g_object_unref (stream);
}

static void
free_value (gpointer value)
{
  g_value_unset (value);
  g_free (value);
}

static void
sit_drop_operation_read_value_internal (SitDropOperation             *self,
                              GType                type,
                              gpointer             source_tag,
                              int                  io_priority,
                              GCancellable        *cancellable,
                              GAsyncReadyCallback  callback,
                              gpointer             user_data)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitContentFormatsBuilder *builder;
  SitContentFormats *formats;
  GValue *value;
  GTask *task;

  g_return_if_fail (priv->state != SIT_DROP_STATE_FINISHED);

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, source_tag);
  value = g_new0 (GValue, 1);
  g_value_init (value, type);
  g_task_set_task_data (task, value, free_value);

  if (priv->drag)
    {
      GError *error = NULL;
      gboolean res;

      res = sit_content_provider_get_value (sit_drag_operation_get_content (priv->drag),
                                            value,
                                            &error);

      if (res)
        {
          g_task_return_pointer (task, value, NULL);
          g_object_unref (task);
          return;
        }
      else if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED))
        {
          g_task_return_error (task, error);
          g_object_unref (task);
          return;
        }
      else
        {
          /* fall through to regular stream transfer */
          g_clear_error (&error);
        }
    }

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_gtype (builder, type);
  formats = sit_content_formats_builder_free_to_formats (builder);
  formats = sit_content_formats_union_deserialize_mime_types (formats);

  sit_drop_operation_read_internal (self,
                          formats,
                          io_priority,
                          cancellable,
                          sit_drop_operation_read_value_got_stream,
                          task);

  sit_content_formats_unref (formats);
}

/**
 * sit_drop_operation_read_value_async:
 * @self: a `SitDropOperation`
 * @type: a `GType` to read
 * @io_priority: the I/O priority of the request.
 * @cancellable: (nullable): optional `GCancellable` object, %NULL to ignore.
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously request the drag operation's contents converted
 * to the given @type.
 *
 * For local drag-and-drop operations that are available in the given
 * `GType`, the value will be copied directly. Otherwise, SIT will
 * try to use [func@Sit.content_deserialize_async] to convert the data.
 */
void
sit_drop_operation_read_value_async (SitDropOperation             *self,
                           GType                type,
                           int                  io_priority,
                           GCancellable        *cancellable,
                           GAsyncReadyCallback  callback,
                           gpointer             user_data)
{
  g_return_if_fail (SIT_IS_DROP_OPERATION (self));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  sit_drop_operation_read_value_internal (self,
                                type,
                                sit_drop_operation_read_value_async,
                                io_priority,
                                cancellable,
                                callback,
                                user_data);
}

/**
 * sit_drop_operation_read_value_finish:
 * @self: a `SitDropOperation`
 * @result: a `GAsyncResult`
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an async drop read.
 *
 * See [method@Sit.Drop.read_value_async].
 *
 * Returns: (transfer none): a `GValue` containing the result.
 */
const GValue *
sit_drop_operation_read_value_finish (SitDropOperation       *self,
                            GAsyncResult  *result,
                            GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_drop_operation_read_value_async, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

static void
sit_drop_operation_do_emit_event (SitEvent *event,
                        gboolean  dont_queue)
{
  if (dont_queue)
    {
      _sit_event_emit (event);
      sit_event_unref (event);
    }
  else
    {
      _sit_event_queue_append (sit_event_get_display (event), event);
    }
}
void
sit_drop_operation_emit_enter_event (SitDropOperation  *self,
                           gboolean  dont_queue,
                           double    x,
                           double    y,
                           guint32   time)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitEvent *event;

  g_warn_if_fail (!priv->entered);

  event = sit_dnd_event_new (SIT_DRAG_ENTER,
                             priv->surface,
                             priv->device,
                             self,
                             time,
                             0, 0);

  priv->entered = TRUE;

  sit_drop_operation_do_emit_event (event, dont_queue);
}

void
sit_drop_operation_emit_motion_event (SitDropOperation  *self,
                            gboolean  dont_queue,
                            double    x,
                            double    y,
                            guint32   time)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitEvent *event;

  g_warn_if_fail (priv->entered);

  event = sit_dnd_event_new (SIT_DRAG_MOTION,
                             priv->surface,
                             priv->device,
                             self,
                             time,
                             x, y);

  sit_drop_operation_do_emit_event (event, dont_queue);
}

void
sit_drop_operation_emit_leave_event (SitDropOperation  *self,
                           gboolean  dont_queue,
                           guint32   time)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitEvent *event;

  g_warn_if_fail (priv->entered);

  event = sit_dnd_event_new (SIT_DRAG_LEAVE,
                             priv->surface,
                             priv->device,
                             self,
                             time,
                             0, 0);

  priv->entered = FALSE;

  sit_drop_operation_do_emit_event (event, dont_queue);
}

void
sit_drop_operation_emit_drop_event (SitDropOperation  *self,
                          gboolean  dont_queue,
                          double    x,
                          double    y,
                          guint32   time)
{
  SitDropOperationPrivate *priv = sit_drop_operation_get_instance_private (self);
  SitEvent *event;

  g_warn_if_fail (priv->entered);
  g_warn_if_fail (priv->state == SIT_DROP_STATE_NONE);

  event = sit_dnd_event_new (SIT_DROP_START,
                             priv->surface,
                             priv->device,
                             self,
                             time,
                             x, y);

  priv->state = SIT_DROP_STATE_DROPPING;

  sit_drop_operation_do_emit_event (event, dont_queue);
}
