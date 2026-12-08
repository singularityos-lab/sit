/* SIT - The GIMP Drawing Kit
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

/**
 * SitDragOperation:
 *
 * Represents the source of an ongoing DND operation.
 *
 * A `SitDragOperation` is created when a drag is started, and stays alive for duration of
 * the DND operation. After a drag has been started with [func@Sit.Drag.begin],
 * the caller gets informed about the status of the ongoing drag operation
 * with signals on the `SitDragOperation` object.
 *
 * SIT provides a higher level abstraction based on top of these functions,
 * and so they are not normally needed in SIT applications. See the
 * "Drag and Drop" section of the SIT documentation for more information.
 */

#include "config.h"

#include "sitdragprivate.h"
#include "sitdisplay.h"
#include "sitsurface.h"
#include <glib/gi18n-lib.h>
#include "sitcontentformats.h"
#include "sitcontentprovider.h"
#include "sitcontentserializer.h"
#include "sitcursor.h"
#include "sitdisplayenumtypes.h"
#include "siteventsprivate.h"

enum {
  PROP_0,
  PROP_CONTENT,
  PROP_DEVICE,
  PROP_DISPLAY,
  PROP_FORMATS,
  PROP_SELECTED_ACTION,
  PROP_ACTIONS,
  PROP_SURFACE,
  N_PROPERTIES
};

enum {
  CANCEL,
  DROP_PERFORMED,
  DND_FINISHED,
  N_SIGNALS
};

typedef struct _SitDragOperationPrivate SitDragOperationPrivate;

struct _SitDragOperationPrivate {
  SitSurface *surface;

  SitDisplay *display;
  SitDevice *device;
  SitContentFormats *formats;
  SitContentProvider *content;

  SitDragAction actions;
  SitDragAction selected_action;

  guint drop_done : 1; /* Whether sit_drag_operation_drop_done() was performed */
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };
static guint signals[N_SIGNALS] = { 0 };
static GList *drags = NULL;

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitDragOperation, sit_drag_operation, G_TYPE_OBJECT)

/**
 * sit_drag_operation_get_display:
 * @drag: a `SitDragOperation`
 *
 * Gets the `SitDisplay` that the drag object was created for.
 *
 * Returns: (transfer none): a `SitDisplay`
 */
SitDisplay *
sit_drag_operation_get_display (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  return priv->display;
}

/**
 * sit_drag_operation_get_formats:
 * @drag: a `SitDragOperation`
 *
 * Retrieves the formats supported by this `SitDragOperation` object.
 *
 * Returns: (transfer none): a `SitContentFormats`
 */
SitContentFormats *
sit_drag_operation_get_formats (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  return priv->formats;
}

/**
 * sit_drag_operation_get_actions:
 * @drag: a `SitDragOperation`
 *
 * Determines the bitmask of possible actions proposed by the source.
 *
 * Returns: the `SitDragAction` flags
 */
SitDragAction
sit_drag_operation_get_actions (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), SIT_ACTION_NONE);

  return priv->actions;
}

/**
 * sit_drag_operation_get_selected_action:
 * @drag: a `SitDragOperation`
 *
 * Determines the action chosen by the drag destination.
 *
 * Returns: a `SitDragAction` value
 */
SitDragAction
sit_drag_operation_get_selected_action (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), SIT_ACTION_NONE);

  return priv->selected_action;
}

/**
 * sit_drag_operation_get_device:
 * @drag: a `SitDragOperation`
 *
 * Returns the `SitDevice` associated to the `SitDragOperation` object.
 *
 * Returns: (transfer none): The `SitDevice` associated to @drag.
 */
SitDevice *
sit_drag_operation_get_device (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  return priv->device;
}

/**
 * sit_drag_operation_get_content:
 * @drag: a `SitDragOperation`
 *
 * Returns the `SitContentProvider` associated to the `SitDragOperation` object.
 *
 * Returns: (transfer none): The `SitContentProvider` associated to @drag.
 */
SitContentProvider *
sit_drag_operation_get_content (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  return priv->content;
}

/**
 * sit_drag_operation_get_surface:
 * @drag: a `SitDragOperation`
 *
 * Returns the `SitSurface` where the drag originates.
 *
 * Returns: (transfer none): The `SitSurface` where the drag originates
 */
SitSurface *
sit_drag_operation_get_surface (SitDragOperation *drag)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  return priv->surface;
}

static void
sit_drag_operation_init (SitDragOperation *drag)
{
  drags = g_list_prepend (drags, drag);
}

static void
sit_drag_operation_set_property (GObject      *gobject,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitDragOperation *drag = SIT_DRAG_OPERATION (gobject);
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  switch (prop_id)
    {
    case PROP_CONTENT:
      priv->content = g_value_dup_object (value);
      if (priv->content)
        {
          g_assert (priv->formats == NULL);
          priv->formats = sit_content_provider_ref_formats (priv->content);
        }
      break;

    case PROP_DEVICE:
      priv->device = g_value_dup_object (value);
      g_assert (priv->device != NULL);
      priv->display = sit_device_get_display (priv->device);
      break;

    case PROP_FORMATS:
      if (priv->formats)
        {
          SitContentFormats *override = g_value_dup_boxed (value);
          if (override)
            {
              sit_content_formats_unref (priv->formats);
              priv->formats = override;
            }
        }
      else
        {
          priv->formats = g_value_dup_boxed (value);
          g_assert (priv->formats != NULL);
        }
      break;

    case PROP_SELECTED_ACTION:
      {
        SitDragAction action = g_value_get_flags (value);
        sit_drag_operation_set_selected_action (drag, action);
      }
    break;

    case PROP_ACTIONS:
      {
        SitDragAction actions = g_value_get_flags (value);
        sit_drag_operation_set_actions (drag, actions);
      }
    break;

    case PROP_SURFACE:
      priv->surface = g_value_dup_object (value);
      g_assert (priv->surface != NULL);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_drag_operation_get_property (GObject    *gobject,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitDragOperation *drag = SIT_DRAG_OPERATION (gobject);
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  switch (prop_id)
    {
    case PROP_CONTENT:
      g_value_set_object (value, priv->content);
      break;

    case PROP_DEVICE:
      g_value_set_object (value, priv->device);
      break;

    case PROP_DISPLAY:
      g_value_set_object (value, priv->display);
      break;

    case PROP_FORMATS:
      g_value_set_boxed (value, priv->formats);
      break;

    case PROP_SELECTED_ACTION:
      g_value_set_flags (value, priv->selected_action);
      break;

    case PROP_ACTIONS:
      g_value_set_flags (value, priv->actions);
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
sit_drag_operation_finalize (GObject *object)
{
  SitDragOperation *drag = SIT_DRAG_OPERATION (object);
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  drags = g_list_remove (drags, drag);

  g_clear_object (&priv->content);
  g_clear_pointer (&priv->formats, sit_content_formats_unref);

  g_clear_object (&priv->surface);

  G_OBJECT_CLASS (sit_drag_operation_parent_class)->finalize (object);
}

static void
sit_drag_operation_class_init (SitDragOperationClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = sit_drag_operation_get_property;
  object_class->set_property = sit_drag_operation_set_property;
  object_class->finalize = sit_drag_operation_finalize;

  /**
   * SitDragOperation:content:
   *
   * The `SitContentProvider`.
   */
  properties[PROP_CONTENT] =
    g_param_spec_object ("content", NULL, NULL,
                         SIT_TYPE_CONTENT_PROVIDER,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:device:
   *
   * The `SitDevice` that is performing the drag.
   */
  properties[PROP_DEVICE] =
    g_param_spec_object ("device", NULL, NULL,
                         SIT_TYPE_DEVICE,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:display:
   *
   * The `SitDisplay` that the drag belongs to.
   */
  properties[PROP_DISPLAY] =
    g_param_spec_object ("display", NULL, NULL,
                         SIT_TYPE_DISPLAY,
                         G_PARAM_READABLE |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:formats:
   *
   * The possible formats that the drag can provide its data in.
   */
  properties[PROP_FORMATS] =
    g_param_spec_boxed ("formats", NULL, NULL,
                        SIT_TYPE_CONTENT_FORMATS,
                        G_PARAM_READWRITE |
                        G_PARAM_CONSTRUCT_ONLY |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:selected-action:
   *
   * The currently selected action of the drag.
   */
  properties[PROP_SELECTED_ACTION] =
    g_param_spec_flags ("selected-action", NULL, NULL,
                        SIT_TYPE_DRAG_ACTION,
                        0,
                        G_PARAM_READWRITE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:actions:
   *
   * The possible actions of this drag.
   */
  properties[PROP_ACTIONS] =
    g_param_spec_flags ("actions", NULL, NULL,
                        SIT_TYPE_DRAG_ACTION,
                        SIT_ACTION_NONE,
                        G_PARAM_READWRITE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation:surface:
   *
   * The surface where the drag originates.
   */
  properties[PROP_SURFACE] =
    g_param_spec_object ("surface", NULL, NULL,
                         SIT_TYPE_SURFACE,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDragOperation::cancel:
   * @drag: The object on which the signal is emitted
   * @reason: The reason the drag was cancelled
   *
   * Emitted when the drag operation is cancelled.
   */
  signals[CANCEL] =
    g_signal_new (g_intern_static_string ("cancel"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitDragOperationClass, cancel),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_DRAG_CANCEL_REASON);

  /**
   * SitDragOperation::drop-performed:
   * @drag: The object on which the signal is emitted
   *
   * Emitted when the drop operation is performed on an accepting client.
   */
  signals[DROP_PERFORMED] =
    g_signal_new (g_intern_static_string ("drop-performed"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitDragOperationClass, drop_performed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitDragOperation::dnd-finished:
   * @drag: The object on which the signal is emitted
   *
   * Emitted when the destination side has finished reading all data.
   *
   * The drag object can now free all miscellaneous data.
   */
  signals[DND_FINISHED] =
    g_signal_new (g_intern_static_string ("dnd-finished"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitDragOperationClass, dnd_finished),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

static void
sit_drag_operation_write_done (GObject      *content,
                     GAsyncResult *result,
                     gpointer      task)
{
  GError *error = NULL;

  if (sit_content_provider_write_mime_type_finish (SIT_CONTENT_PROVIDER (content), result, &error))
    g_task_return_boolean (task, TRUE);
  else
    g_task_return_error (task, error);

  g_object_unref (task);
}

static void
sit_drag_operation_write_serialize_done (GObject      *content,
                               GAsyncResult *result,
                               gpointer      task)
{
  GError *error = NULL;

  if (sit_content_serialize_finish (result, &error))
    g_task_return_boolean (task, TRUE);
  else
    g_task_return_error (task, error);

  g_object_unref (task);
}

void
sit_drag_operation_write_async (SitDragOperation             *drag,
                      const char          *mime_type,
                      GOutputStream       *stream,
                      int                  io_priority,
                      GCancellable        *cancellable,
                      GAsyncReadyCallback  callback,
                      gpointer             user_data)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);
  SitContentFormats *formats, *mime_formats;
  GTask *task;
  GType gtype;

  g_return_if_fail (SIT_IS_DRAG_OPERATION (drag));
  g_return_if_fail (priv->content);
  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (mime_type == g_intern_string (mime_type));
  g_return_if_fail (G_IS_OUTPUT_STREAM (stream));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  task = g_task_new (drag, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_drag_operation_write_async);

  formats = sit_content_provider_ref_formats (priv->content);
  if (sit_content_formats_contain_mime_type (formats, mime_type))
    {
      sit_content_provider_write_mime_type_async (priv->content,
                                                  mime_type,
                                                  stream,
                                                  io_priority,
                                                  cancellable,
                                                  sit_drag_operation_write_done,
                                                  task);
      sit_content_formats_unref (formats);
      return;
    }

  mime_formats = sit_content_formats_new ((const char *[2]) { mime_type, NULL }, 1);
  mime_formats = sit_content_formats_union_serialize_gtypes (mime_formats);
  gtype = sit_content_formats_match_gtype (formats, mime_formats);
  if (gtype != G_TYPE_INVALID)
    {
      GValue value = G_VALUE_INIT;
      GError *error = NULL;

      g_assert (gtype != G_TYPE_INVALID);
      
      g_value_init (&value, gtype);
      if (sit_content_provider_get_value (priv->content, &value, &error))
        {
          sit_content_serialize_async (stream,
                                       mime_type,
                                       &value,
                                       io_priority,
                                       cancellable,
                                       sit_drag_operation_write_serialize_done,
                                       g_object_ref (task));
        }
      else
        {
          g_task_return_error (task, error);
        }
      
      g_value_unset (&value);
    }
  else
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                               _("No compatible formats to transfer clipboard contents."));
    }

  sit_content_formats_unref (mime_formats);
  sit_content_formats_unref (formats);
  g_object_unref (task);
}

gboolean
sit_drag_operation_write_finish (SitDragOperation       *drag,
                       GAsyncResult  *result,
                       GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, drag), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_drag_operation_write_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error); 
}

void
sit_drag_operation_set_actions (SitDragOperation       *drag,
                      SitDragAction  actions)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  if (priv->actions == actions)
    return;

  priv->actions = actions;

  g_object_notify_by_pspec (G_OBJECT (drag), properties[PROP_ACTIONS]);
}

void
sit_drag_operation_set_selected_action (SitDragOperation       *drag,
                              SitDragAction  action)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  if (priv->selected_action == action)
    return;

  priv->selected_action = action;

  sit_drag_operation_update_cursor (drag);

  g_object_notify_by_pspec (G_OBJECT (drag), properties[PROP_SELECTED_ACTION]);
}

/**
 * sit_drag_operation_get_drag_surface:
 * @drag: a `SitDragOperation`
 *
 * Returns the surface on which the drag icon should be rendered
 * during the drag operation.
 *
 * Note that the surface may not be available until the drag operation
 * has begun. SIT will move the surface in accordance with the ongoing
 * drag operation. The surface is owned by @drag and will be destroyed
 * when the drag operation is over.
 *
 * Returns: (nullable) (transfer none): the drag surface
 */
SitSurface *
sit_drag_operation_get_drag_surface (SitDragOperation *drag)
{
  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  if (SIT_DRAG_OPERATION_GET_CLASS (drag)->get_drag_surface)
    return SIT_DRAG_OPERATION_GET_CLASS (drag)->get_drag_surface (drag);

  return NULL;
}

/**
 * sit_drag_operation_set_hotspot:
 * @drag: a `SitDragOperation`
 * @hot_x: x coordinate of the drag surface hotspot
 * @hot_y: y coordinate of the drag surface hotspot
 *
 * Sets the position of the drag surface that will be kept
 * under the cursor hotspot.
 *
 * Initially, the hotspot is at the top left corner of the drag surface.
 */
void
sit_drag_operation_set_hotspot (SitDragOperation *drag,
                      int      hot_x,
                      int      hot_y)
{
  g_return_if_fail (SIT_IS_DRAG_OPERATION (drag));

  if (SIT_DRAG_OPERATION_GET_CLASS (drag)->set_hotspot)
    SIT_DRAG_OPERATION_GET_CLASS (drag)->set_hotspot (drag, hot_x, hot_y);
}

/**
 * sit_drag_operation_drop_done:
 * @drag: a `SitDragOperation`
 * @success: whether the drag was ultimatively successful
 *
 * Informs SIT that the drop ended.
 *
 * Passing %FALSE for @success may trigger a drag cancellation
 * animation.
 *
 * This function is called by the drag source, and should be the
 * last call before dropping the reference to the @drag.
 *
 * The `SitDragOperation` will only take the first [method@Sit.Drag.drop_done]
 * call as effective, if this function is called multiple times,
 * all subsequent calls will be ignored.
 */
void
sit_drag_operation_drop_done (SitDragOperation  *drag,
                    gboolean  success)
{
  SitDragOperationPrivate *priv = sit_drag_operation_get_instance_private (drag);

  g_return_if_fail (SIT_IS_DRAG_OPERATION (drag));

  if (priv->drop_done)
    return;

  priv->drop_done = TRUE;

  if (SIT_DRAG_OPERATION_GET_CLASS (drag)->drop_done)
    SIT_DRAG_OPERATION_GET_CLASS (drag)->drop_done (drag, success);
}

void
sit_drag_operation_update_cursor (SitDragOperation *drag)
{
  g_return_if_fail (SIT_IS_DRAG_OPERATION (drag));

  if (SIT_DRAG_OPERATION_GET_CLASS (drag)->update_cursor)
    SIT_DRAG_OPERATION_GET_CLASS (drag)->update_cursor (drag);
}

void
sit_drag_operation_cancel (SitDragOperation             *drag,
                 SitDragCancelReason  reason)
{
  g_return_if_fail (SIT_IS_DRAG_OPERATION (drag));

  g_signal_emit (drag, signals[CANCEL], 0, reason);
}

gboolean
sit_drag_operation_handle_source_event (SitEvent *event)
{
  SitDragOperation *drag;
  GList *l;

  for (l = drags; l; l = l->next)
    {
      drag = l->data;

      if (!SIT_DRAG_OPERATION_GET_CLASS (drag)->handle_event)
        continue;

      if (SIT_DRAG_OPERATION_GET_CLASS (drag)->handle_event (drag, event))
        return TRUE;
    }

  return FALSE;
}

static struct {
  SitDragAction action;
  const char   *name;
  SitCursor    *cursor;
} drag_cursors[] = {
  { 0,               "default",  NULL },
  { SIT_ACTION_ASK,  "dnd-ask",  NULL },
  { SIT_ACTION_COPY, "copy",     NULL },
  { SIT_ACTION_MOVE, "dnd-move", NULL }, /* Not using move here, since move is stuck using
                                          * a mismatched visual metaphor in Adwaita
                                          */
  { SIT_ACTION_LINK, "alias",    NULL },
};

SitCursor *
sit_drag_operation_get_cursor (SitDragOperation       *drag,
                     SitDragAction  action)
{
  int i;

  for (i = 0 ; i < G_N_ELEMENTS (drag_cursors) - 1; i++)
    if (drag_cursors[i].action == action)
      break;

  if (drag_cursors[i].cursor == NULL)
    drag_cursors[i].cursor = sit_cursor_new_from_name (drag_cursors[i].name, NULL);

  return drag_cursors[i].cursor;
}

/**
 * sit_drag_action_is_unique:
 * @action: a `SitDragAction`
 *
 * Checks if @action represents a single action or includes
 * multiple actions.
 *
 * When @action is `SIT_ACTION_NONE` - ie no action was given, `TRUE`
 * is returned.
 *
 * Returns: %TRUE if exactly one action was given
 */
gboolean
sit_drag_action_is_unique (SitDragAction action)
{
  return (action & (action - 1)) == 0;
}
