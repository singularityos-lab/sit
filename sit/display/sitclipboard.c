/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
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

#include "config.h"

#include "sitclipboardprivate.h"

#include "sitcontentdeserializer.h"
#include "sitcontentformats.h"
#include "sitcontentproviderimpl.h"
#include "sitcontentproviderprivate.h"
#include "sitcontentserializer.h"
#include "sitdisplay.h"
#include <glib/gi18n-lib.h>
#include "sitpipeiostreamprivate.h"
#include "sittexture.h"
#include "sitdisplayprivate.h"

#include <gobject/gvaluecollector.h>

/**
 * SitClipboard:
 *
 * Represents data shared between applications or inside an application.
 *
 * To get a `SitClipboard` object, use [method@Sit.Display.get_clipboard] or
 * [method@Sit.Display.get_primary_clipboard]. You can find out about the data
 * that is currently available in a clipboard using
 * [method@Sit.Clipboard.get_formats].
 *
 * To make text or image data available in a clipboard, use
 * [method@Sit.Clipboard.set_text] or [method@Sit.Clipboard.set_texture].
 * For other data, you can use [method@Sit.Clipboard.set_content], which
 * takes a [class@Sit.ContentProvider] object.
 *
 * To read textual or image data from a clipboard, use
 * [method@Sit.Clipboard.read_text_async] or
 * [method@Sit.Clipboard.read_texture_async]. For other data, use
 * [method@Sit.Clipboard.read_async], which provides a `GInputStream` object.
 */

typedef struct _SitClipboardPrivate SitClipboardPrivate;

struct _SitClipboardPrivate
{
  SitDisplay *display;
  SitContentFormats *formats;
  SitContentProvider *content;

  guint local : 1;
};

enum {
  PROP_0,
  PROP_DISPLAY,
  PROP_FORMATS,
  PROP_LOCAL,
  PROP_CONTENT,
  N_PROPERTIES
};

enum {
  CHANGED,
  N_SIGNALS
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };
static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitClipboard, sit_clipboard, G_TYPE_OBJECT)

static void
sit_clipboard_set_property (GObject      *gobject,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitClipboard *clipboard = SIT_CLIPBOARD (gobject);
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  switch (prop_id)
    {
    case PROP_DISPLAY:
      priv->display = g_value_get_object (value);
      g_assert (priv->display != NULL);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_clipboard_get_property (GObject    *gobject,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitClipboard *clipboard = SIT_CLIPBOARD (gobject);
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  switch (prop_id)
    {
    case PROP_DISPLAY:
      g_value_set_object (value, priv->display);
      break;

    case PROP_FORMATS:
      g_value_set_boxed (value, priv->formats);
      break;

    case PROP_CONTENT:
      g_value_set_object (value, priv->content);
      break;

    case PROP_LOCAL:
      g_value_set_boolean (value, priv->local);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_clipboard_finalize (GObject *object)
{
  SitClipboard *clipboard = SIT_CLIPBOARD (object);
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_clear_pointer (&priv->formats, sit_content_formats_unref);
  g_clear_object (&priv->content);

  G_OBJECT_CLASS (sit_clipboard_parent_class)->finalize (object);
}

static void
sit_clipboard_content_changed_cb (SitContentProvider *provider,
                                  SitClipboard       *clipboard);

static gboolean
sit_clipboard_real_claim (SitClipboard       *clipboard,
                          SitContentFormats  *formats,
                          gboolean            local,
                          SitContentProvider *content)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_object_freeze_notify (G_OBJECT (clipboard));

  sit_content_formats_unref (priv->formats);
  sit_content_formats_ref (formats);
  formats = sit_content_formats_union_deserialize_gtypes (formats);
  priv->formats = formats;
  g_object_notify_by_pspec (G_OBJECT (clipboard), properties[PROP_FORMATS]);
  if (priv->local != local)
    {
      priv->local = local;
      g_object_notify_by_pspec (G_OBJECT (clipboard), properties[PROP_LOCAL]);
    }

  if (priv->content != content)
    {
      SitContentProvider *old_content = priv->content;

      if (content)
        priv->content = g_object_ref (content);
      else
        priv->content = NULL;

      if (old_content)
        {
          g_signal_handlers_disconnect_by_func (old_content,
                                                sit_clipboard_content_changed_cb,
                                                clipboard);
          sit_content_provider_detach_clipboard (old_content, clipboard);
          g_object_unref (old_content);
        }
      if (content)
        {
          sit_content_provider_attach_clipboard (content, clipboard);
          g_signal_connect (content,
                            "content-changed",
                            G_CALLBACK (sit_clipboard_content_changed_cb),
                            clipboard);
        }

      g_object_notify_by_pspec (G_OBJECT (clipboard), properties[PROP_CONTENT]);
    }

  g_object_thaw_notify (G_OBJECT (clipboard));

  g_signal_emit (clipboard, signals[CHANGED], 0);

  return TRUE;
}

static void
sit_clipboard_store_default_async (SitClipboard        *clipboard,
                                   int                  io_priority,
                                   GCancellable        *cancellable,
                                   GAsyncReadyCallback  callback,
                                   gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);
  GTask *task;

  task = g_task_new (clipboard, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_clipboard_store_default_async);

  if (priv->local)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                               _("This clipboard cannot store data."));
    }
  else
    {
      g_task_return_boolean (task, TRUE);
    }

  g_object_unref (task);
}

static gboolean
sit_clipboard_store_default_finish (SitClipboard  *clipboard,
                                    GAsyncResult  *result,
                                    GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, clipboard), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_store_default_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
sit_clipboard_read_local_write_done (GObject      *clipboard,
                                     GAsyncResult *result,
                                     gpointer      stream)
{
  /* we don't care about the error, we just want to clean up */
  sit_clipboard_write_finish (SIT_CLIPBOARD (clipboard), result, NULL);

  /* XXX: Do we need to close_async() here? */
  g_output_stream_close (stream, NULL, NULL);

  g_object_unref (stream);
}

static void
sit_clipboard_read_local_async (SitClipboard        *clipboard,
                                SitContentFormats   *formats,
                                int                  io_priority,
                                GCancellable        *cancellable,
                                GAsyncReadyCallback  callback,
                                gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);
  SitContentFormats *content_formats;
  const char *mime_type;
  GTask *task;

  task = g_task_new (clipboard, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_clipboard_read_local_async);

  if (priv->content == NULL)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_FOUND,
                                     _("Cannot read from empty clipboard."));
      g_object_unref (task);
      return;
    }

  content_formats = sit_content_provider_ref_formats (priv->content);
  content_formats = sit_content_formats_union_serialize_mime_types (content_formats);
  mime_type = sit_content_formats_match_mime_type (formats, content_formats);

  if (mime_type != NULL)
    {
      GOutputStream *output_stream;
      GIOStream *stream;

      stream = sit_pipe_io_stream_new ();
      output_stream = g_io_stream_get_output_stream (stream);
      sit_clipboard_write_async (clipboard,
                                 mime_type,
                                 output_stream,
                                 io_priority,
                                 cancellable,
                                 sit_clipboard_read_local_write_done,
                                 g_object_ref (output_stream));
      g_task_set_task_data (task, (gpointer) mime_type, NULL);
      g_task_return_pointer (task, g_object_ref (g_io_stream_get_input_stream (stream)), g_object_unref);

      g_object_unref (stream);
    }
  else
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                                     _("No compatible formats to transfer clipboard contents."));
    }

  sit_content_formats_unref (content_formats);
  g_object_unref (task);
}

static GInputStream *
sit_clipboard_read_local_finish (SitClipboard  *clipboard,
                                 GAsyncResult  *result,
                                 const char   **out_mime_type,
                                 GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, clipboard), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_read_local_async, NULL);

  if (out_mime_type)
    *out_mime_type = g_task_get_task_data (G_TASK (result));

  return g_task_propagate_pointer (G_TASK (result), error);
}

static void
sit_clipboard_class_init (SitClipboardClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->get_property = sit_clipboard_get_property;
  object_class->set_property = sit_clipboard_set_property;
  object_class->finalize = sit_clipboard_finalize;

  class->claim = sit_clipboard_real_claim;
  class->store_async = sit_clipboard_store_default_async;
  class->store_finish = sit_clipboard_store_default_finish;
  class->read_async = sit_clipboard_read_local_async;
  class->read_finish = sit_clipboard_read_local_finish;

  /**
   * SitClipboard:display:
   *
   * The `SitDisplay` that the clipboard belongs to.
   */
  properties[PROP_DISPLAY] =
    g_param_spec_object ("display", NULL, NULL,
                         SIT_TYPE_DISPLAY,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitClipboard:formats:
   *
   * The possible formats that the clipboard can provide its data in.
   */
  properties[PROP_FORMATS] =
    g_param_spec_boxed ("formats", NULL, NULL,
                        SIT_TYPE_CONTENT_FORMATS,
                        G_PARAM_READABLE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitClipboard:local: (getter is_local)
   *
   * %TRUE if the contents of the clipboard are owned by this process.
   */
  properties[PROP_LOCAL] =
    g_param_spec_boolean ("local", NULL, NULL,
                          TRUE,
                          G_PARAM_READABLE |
                          G_PARAM_STATIC_STRINGS |
                          G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitClipboard:content:
   *
   * The `SitContentProvider` or %NULL if the clipboard is empty or contents are
   * provided otherwise.
   */
  properties[PROP_CONTENT] =
    g_param_spec_object ("content", NULL, NULL,
                         SIT_TYPE_CONTENT_PROVIDER,
                         G_PARAM_READABLE |
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitClipboard::changed:
   * @clipboard: the object on which the signal was emitted
   *
   * Emitted when the clipboard changes ownership.
   */
  signals[CHANGED] =
    g_signal_new (I_("changed"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitClipboardClass, changed),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 0);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

static void
sit_clipboard_init (SitClipboard *clipboard)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  priv->formats = sit_content_formats_new (NULL, 0);
  priv->local = TRUE;
}

/**
 * sit_clipboard_get_display:
 * @clipboard: a `SitClipboard`
 *
 * Gets the `SitDisplay` that the clipboard was created for.
 *
 * Returns: (transfer none): a `SitDisplay`
 */
SitDisplay *
sit_clipboard_get_display (SitClipboard *clipboard)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), NULL);

  return priv->display;
}

/**
 * sit_clipboard_get_formats:
 * @clipboard: a `SitClipboard`
 *
 * Gets the formats that the clipboard can provide its current contents in.
 *
 * Returns: (transfer none): The formats of the clipboard
 */
SitContentFormats *
sit_clipboard_get_formats (SitClipboard *clipboard)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), NULL);

  return priv->formats;
}

/**
 * sit_clipboard_is_local: (get-property local)
 * @clipboard: a `SitClipboard`
 *
 * Returns if the clipboard is local.
 *
 * A clipboard is considered local if it was last claimed
 * by the running application.
 *
 * Note that [method@Sit.Clipboard.get_content] may return %NULL
 * even on a local clipboard. In this case the clipboard is empty.
 *
 * Returns: %TRUE if the clipboard is local
 */
gboolean
sit_clipboard_is_local (SitClipboard *clipboard)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), FALSE);

  return priv->local;
}

/**
 * sit_clipboard_get_content:
 * @clipboard: a `SitClipboard`
 *
 * Returns the `SitContentProvider` currently set on @clipboard.
 *
 * If the @clipboard is empty or its contents are not owned by the
 * current process, %NULL will be returned.
 *
 * Returns: (transfer none) (nullable): The content of a clipboard
 *   if the clipboard does not maintain any content
 */
SitContentProvider *
sit_clipboard_get_content (SitClipboard *clipboard)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), NULL);

  return priv->content;
}

/**
 * sit_clipboard_store_async:
 * @clipboard: a `SitClipboard`
 * @io_priority: the I/O priority of the request
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data:: the data to pass to callback function
 *
 * Asynchronously instructs the @clipboard to store its contents remotely.
 *
 * If the clipboard is not local, this function does nothing but report success.
 *
 * The purpose of this call is to preserve clipboard contents beyond the
 * lifetime of an application, so this function is typically called on
 * exit. Depending on the platform, the functionality may not be available
 * unless a "clipboard manager" is running.
 *
 * This function is called automatically when a
 * [SitApplication](../sit/class.Application.html)
 * is shut down, so you likely don't need to call it.
 */
void
sit_clipboard_store_async (SitClipboard        *clipboard,
                           int                  io_priority,
                           GCancellable        *cancellable,
                           GAsyncReadyCallback  callback,
                           gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  if (priv->local)
    {
      SIT_CLIPBOARD_GET_CLASS (clipboard)->store_async (clipboard,
                                                        io_priority,
                                                        cancellable,
                                                        callback,
                                                        user_data);
    }
  else
    {
      sit_clipboard_store_default_async (clipboard,
                                         io_priority,
                                         cancellable,
                                         callback,
                                         user_data);
    }
}

/**
 * sit_clipboard_store_finish:
 * @clipboard: a `SitClipboard`
 * @result: a `GAsyncResult`
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an asynchronous clipboard store.
 *
 * See [method@Sit.Clipboard.store_async].
 *
 * Returns: %TRUE if storing was successful.
 */
gboolean
sit_clipboard_store_finish (SitClipboard  *clipboard,
                            GAsyncResult  *result,
                            GError       **error)
{
  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  /* don't check priv->local here because it might have changed while the
   * read was ongoing */
  if (g_async_result_is_tagged (result, sit_clipboard_store_default_async))
    {
      return sit_clipboard_store_default_finish (clipboard, result, error);
    }
  else
    {
      return SIT_CLIPBOARD_GET_CLASS (clipboard)->store_finish (clipboard, result, error);
    }
}

static void
sit_clipboard_read_internal (SitClipboard        *clipboard,
                             SitContentFormats   *formats,
                             int                  io_priority,
                             GCancellable        *cancellable,
                             GAsyncReadyCallback  callback,
                             gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);

  if (priv->local)
    {
      sit_clipboard_read_local_async (clipboard,
                                      formats,
                                      io_priority,
                                      cancellable,
                                      callback,
                                      user_data);
    }
  else
    {
      SIT_CLIPBOARD_GET_CLASS (clipboard)->read_async (clipboard,
                                                       formats,
                                                       io_priority,
                                                       cancellable,
                                                       callback,
                                                       user_data);
    }
}

/**
 * sit_clipboard_read_async:
 * @clipboard: a `SitClipboard`
 * @mime_types: (array zero-terminated=1): a %NULL-terminated array of mime types to choose from
 * @io_priority: the I/O priority of the request
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously requests an input stream to read the @clipboard's
 * contents from.
 *
 * The clipboard will choose the most suitable mime type from the given list
 * to fulfill the request, preferring the ones listed first.
 */
void
sit_clipboard_read_async (SitClipboard        *clipboard,
                          const char         **mime_types,
                          int                  io_priority,
                          GCancellable        *cancellable,
                          GAsyncReadyCallback  callback,
                          gpointer             user_data)
{
  SitContentFormats *formats;

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (mime_types != NULL && mime_types[0] != NULL);
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  formats = sit_content_formats_new (mime_types, g_strv_length ((char **) mime_types));

  sit_clipboard_read_internal (clipboard, formats, io_priority, cancellable, callback, user_data);

  sit_content_formats_unref (formats);
}

/**
 * sit_clipboard_read_finish:
 * @clipboard: a `SitClipboard`
 * @result: a `GAsyncResult`
 * @out_mime_type: (out) (optional) (transfer none): location to store
 *   the chosen mime type
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an asynchronous clipboard read.
 *
 * See [method@Sit.Clipboard.read_async].
 *
 * Returns: (transfer full) (nullable): a `GInputStream`
 */
GInputStream *
sit_clipboard_read_finish (SitClipboard  *clipboard,
                           GAsyncResult  *result,
                           const char   **out_mime_type,
                           GError       **error)
{
  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  /* don't check priv->local here because it might have changed while the
   * read was ongoing */
  if (g_async_result_is_tagged (result, sit_clipboard_read_local_async))
    {
      return sit_clipboard_read_local_finish (clipboard, result, out_mime_type, error);
    }
  else
    {
      return SIT_CLIPBOARD_GET_CLASS (clipboard)->read_finish (clipboard, result, out_mime_type, error);
    }
}

static void
sit_clipboard_read_value_done (GObject      *source,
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
sit_clipboard_read_value_got_stream (GObject      *source,
                                     GAsyncResult *result,
                                     gpointer      data)
{
  GInputStream *stream;
  GError *error = NULL;
  GTask *task = data;
  const char *mime_type;

  stream = sit_clipboard_read_finish (SIT_CLIPBOARD (source), result, &mime_type, &error);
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
                                 sit_clipboard_read_value_done,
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
sit_clipboard_read_value_internal (SitClipboard        *clipboard,
                                   GType                type,
                                   gpointer             source_tag,
                                   int                  io_priority,
                                   GCancellable        *cancellable,
                                   GAsyncReadyCallback  callback,
                                   gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);
  SitContentFormatsBuilder *builder;
  SitContentFormats *formats;
  GValue *value;
  GTask *task;

  task = g_task_new (clipboard, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, source_tag);
  value = g_new0 (GValue, 1);
  g_value_init (value, type);
  g_task_set_task_data (task, value, free_value);

  if (priv->local)
    {
      GError *error = NULL;

      if (priv->content == NULL)
        {
          g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_FOUND,
                                   _("Cannot read from empty clipboard."));
          g_object_unref (task);
          return;
        }

      if (sit_content_provider_get_value (priv->content, value, &error))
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

  sit_clipboard_read_internal (clipboard,
                               formats,
                               io_priority,
                               cancellable,
                               sit_clipboard_read_value_got_stream,
                               task);

  sit_content_formats_unref (formats);
}

/**
 * sit_clipboard_read_value_async:
 * @clipboard: a `SitClipboard`
 * @type: a `GType` to read
 * @io_priority: the I/O priority of the request
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously request the @clipboard contents converted to the given
 * @type.
 *
 * For local clipboard contents that are available in the given `GType`,
 * the value will be copied directly. Otherwise, SIT will try to use
 * [func@content_deserialize_async] to convert the clipboard's data.
 */
void
sit_clipboard_read_value_async (SitClipboard        *clipboard,
                                GType                type,
                                int                  io_priority,
                                GCancellable        *cancellable,
                                GAsyncReadyCallback  callback,
                                gpointer             user_data)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  sit_clipboard_read_value_internal (clipboard,
                                     type,
                                     sit_clipboard_read_value_async,
                                     io_priority,
                                     cancellable,
                                     callback,
                                     user_data);
}

/**
 * sit_clipboard_read_value_finish:
 * @clipboard: a `SitClipboard`
 * @result: a `GAsyncResult`
 * @error: a GError` location to store the error occurring
 *
 * Finishes an asynchronous clipboard read.
 *
 * See [method@Sit.Clipboard.read_value_async].
 *
 * Returns: (transfer none): a `GValue` containing the result.
 */
const GValue *
sit_clipboard_read_value_finish (SitClipboard  *clipboard,
                                 GAsyncResult  *result,
                                 GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, clipboard), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_read_value_async, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  return g_task_propagate_pointer (G_TASK (result), error);
}

/**
 * sit_clipboard_read_texture_async:
 * @clipboard: a `SitClipboard`
 * @cancellable: (nullable): optional `GCancellable` object, %NULL to ignore.
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously request the @clipboard contents converted to a `SitTexture`.
 *
 * This is a simple wrapper around [method@Sit.Clipboard.read_value_async].
 * Use that function or [method@Sit.Clipboard.read_async] directly if you
 * need more control over the operation.
 */
void
sit_clipboard_read_texture_async (SitClipboard        *clipboard,
                                  GCancellable        *cancellable,
                                  GAsyncReadyCallback  callback,
                                  gpointer             user_data)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  sit_clipboard_read_value_internal (clipboard,
                                     SIT_TYPE_TEXTURE,
                                     sit_clipboard_read_texture_async,
                                     G_PRIORITY_DEFAULT,
                                     cancellable,
                                     callback,
                                     user_data);
}

/**
 * sit_clipboard_read_texture_finish:
 * @clipboard: a `SitClipboard`
 * @result: a `GAsyncResult`
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an asynchronous clipboard read.
 *
 * See [method@Sit.Clipboard.read_texture_async].
 *
 * Returns: (transfer full) (nullable): a new `SitTexture`
 */
SitTexture *
sit_clipboard_read_texture_finish (SitClipboard  *clipboard,
                                   GAsyncResult  *result,
                                   GError       **error)
{
  const GValue *value;

  g_return_val_if_fail (g_task_is_valid (result, clipboard), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_read_texture_async, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  value = g_task_propagate_pointer (G_TASK (result), error);
  if (!value)
    return NULL;

  return g_value_dup_object (value);
}

/**
 * sit_clipboard_read_text_async:
 * @clipboard: a `SitClipboard`
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously request the @clipboard contents converted to a string.
 *
 * This is a simple wrapper around [method@Sit.Clipboard.read_value_async].
 * Use that function or [method@Sit.Clipboard.read_async] directly if you
 * need more control over the operation.
 */
void
sit_clipboard_read_text_async (SitClipboard        *clipboard,
                               GCancellable        *cancellable,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  sit_clipboard_read_value_internal (clipboard,
                                     G_TYPE_STRING,
                                     sit_clipboard_read_text_async,
                                     G_PRIORITY_DEFAULT,
                                     cancellable,
                                     callback,
                                     user_data);
}

/**
 * sit_clipboard_read_text_finish:
 * @clipboard: a `SitClipboard`
 * @result: a `GAsyncResult`
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an asynchronous clipboard read.
 *
 * See [method@Sit.Clipboard.read_text_async].
 *
 * Returns: (transfer full) (nullable): a new string
 */
char *
sit_clipboard_read_text_finish (SitClipboard  *clipboard,
                                GAsyncResult  *result,
                                GError       **error)
{
  const GValue *value;

  g_return_val_if_fail (g_task_is_valid (result, clipboard), NULL);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_read_text_async, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  value = g_task_propagate_pointer (G_TASK (result), error);
  if (!value)
    return NULL;

  return g_value_dup_string (value);
}

SitClipboard *
sit_clipboard_new (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_CLIPBOARD,
                       "display", display,
                       NULL);
}

static void
sit_clipboard_write_done (GObject      *content,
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
sit_clipboard_write_serialize_done (GObject      *content,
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
sit_clipboard_write_async (SitClipboard        *clipboard,
                           const char          *mime_type,
                           GOutputStream       *stream,
                           int                  io_priority,
                           GCancellable        *cancellable,
                           GAsyncReadyCallback  callback,
                           gpointer             user_data)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);
  SitContentFormats *formats, *mime_formats;
  GTask *task;
  GType gtype;

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (priv->local);
  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (mime_type == g_intern_string (mime_type));
  g_return_if_fail (G_IS_OUTPUT_STREAM (stream));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  task = g_task_new (clipboard, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_clipboard_write_async);

  if (priv->content == NULL)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_FOUND,
                               _("Cannot read from empty clipboard."));
      g_object_unref (task);
      return;
    }

  formats = sit_content_provider_ref_formats (priv->content);
  if (sit_content_formats_contain_mime_type (formats, mime_type))
    {
      sit_content_provider_write_mime_type_async (priv->content,
                                                  mime_type,
                                                  stream,
                                                  io_priority,
                                                  cancellable,
                                                  sit_clipboard_write_done,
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
                                       sit_clipboard_write_serialize_done,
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
sit_clipboard_write_finish (SitClipboard  *clipboard,
                            GAsyncResult  *result,
                            GError       **error)
{
  g_return_val_if_fail (g_task_is_valid (result, clipboard), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_clipboard_write_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static gboolean
sit_clipboard_claim (SitClipboard       *clipboard,
                     SitContentFormats  *formats,
                     gboolean            local,
                     SitContentProvider *content)
{
  return SIT_CLIPBOARD_GET_CLASS (clipboard)->claim (clipboard, formats, local, content);
}

static void
sit_clipboard_content_changed_cb (SitContentProvider *provider,
                                  SitClipboard       *clipboard)
{
  SitContentFormats *formats;

  formats = sit_content_provider_ref_formats (provider);
  formats = sit_content_formats_union_serialize_mime_types (formats);

  sit_clipboard_claim (clipboard, formats, TRUE, provider);

  sit_content_formats_unref (formats);
}

void
sit_clipboard_claim_remote (SitClipboard      *clipboard,
                            SitContentFormats *formats)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (formats != NULL);

  sit_clipboard_claim (clipboard, formats, FALSE, NULL);
}

/**
 * sit_clipboard_set_content:
 * @clipboard: a `SitClipboard`
 * @provider: (transfer none) (nullable): the new contents of @clipboard
 *   or %NULL to clear the clipboard
 *
 * Sets a new content provider on @clipboard.
 *
 * The clipboard will claim the `SitDisplay`'s resources and advertise
 * these new contents to other applications.
 *
 * In the rare case of a failure, this function will return %FALSE. The
 * clipboard will then continue reporting its old contents and ignore
 * @provider.
 *
 * If the contents are read by either an external application or the
 * @clipboard's read functions, @clipboard will select the best format to
 * transfer the contents and then request that format from @provider.
 *
 * Returns: %TRUE if setting the clipboard succeeded
 */
gboolean
sit_clipboard_set_content (SitClipboard       *clipboard,
                           SitContentProvider *provider)
{
  SitClipboardPrivate *priv = sit_clipboard_get_instance_private (clipboard);
  SitContentFormats *formats;
  gboolean result;

  g_return_val_if_fail (SIT_IS_CLIPBOARD (clipboard), FALSE);
  g_return_val_if_fail (provider == NULL || SIT_IS_CONTENT_PROVIDER (provider), FALSE);

  if (provider)
    {
      if (priv->content == provider)
        return TRUE;

      formats = sit_content_provider_ref_formats (provider);
      formats = sit_content_formats_union_serialize_mime_types (formats);
    }
  else
    {
      if (priv->content == NULL && priv->local)
        return TRUE;

      formats = sit_content_formats_new (NULL, 0);
    }

  result = sit_clipboard_claim (clipboard, formats, TRUE, provider);

  sit_content_formats_unref (formats);

  return result;
}

/**
 * sit_clipboard_set:
 * @clipboard: a `SitClipboard`
 * @type: type of value to set
 * @...: value contents conforming to @type
 *
 * Sets the clipboard to contain the value collected from the given varargs.
 *
 * Values should be passed the same way they are passed to other value
 * collecting APIs, such as [method@GObject.Object.set] or
 * [func@GObject.signal_emit].
 *
 * ```c
 * sit_clipboard_set (clipboard, G_TYPE_STRING, "Hello World");
 *
 * sit_clipboard_set (clipboard, SIT_TYPE_TEXTURE, some_texture);
 * ```
 */
void
sit_clipboard_set (SitClipboard *clipboard,
                   GType         type,
                   ...)
{
  va_list args;

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));

  va_start (args, type);
  sit_clipboard_set_valist (clipboard, type, args);
  va_end (args);
}

/**
 * sit_clipboard_set_valist: (skip)
 * @clipboard: a `SitClipboard`
 * @type: type of value to set
 * @args: varargs containing the value of @type
 *
 * Sets the clipboard to contain the value collected from the given @args.
 */
void
sit_clipboard_set_valist (SitClipboard *clipboard,
                          GType         type,
                          va_list       args)
{
  GValue value = G_VALUE_INIT;
  char *error;

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));

  G_VALUE_COLLECT_INIT (&value, type,
                        args, G_VALUE_NOCOPY_CONTENTS,
                        &error);
  if (error)
    {
      g_warning ("%s: %s", G_STRLOC, error);
      g_free (error);
      /* we purposely leak the value here, it might not be
       * in a sane state if an error condition occurred
       */
      return;
    }

  sit_clipboard_set_value (clipboard, &value);
  g_value_unset (&value);
}

/**
 * sit_clipboard_set_value: (rename-to sit_clipboard_set)
 * @clipboard: a `SitClipboard`
 * @value: a `GValue` to set
 *
 * Sets the @clipboard to contain the given @value.
 */
void
sit_clipboard_set_value (SitClipboard *clipboard,
                         const GValue *value)
{
  SitContentProvider *provider;

  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (G_IS_VALUE (value));

  provider = sit_content_provider_new_for_value (value);

  sit_clipboard_set_content (clipboard, provider);
  g_object_unref (provider);
}

/**
 * sit_clipboard_set_text: (skip)
 * @clipboard: a `SitClipboard`
 * @text: Text to put into the clipboard
 *
 * Puts the given @text into the clipboard.
 */
void
sit_clipboard_set_text (SitClipboard *clipboard,
                        const char   *text)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));

  sit_clipboard_set (clipboard, G_TYPE_STRING, text);
}

/**
 * sit_clipboard_set_texture: (skip)
 * @clipboard: a `SitClipboard`
 * @texture: a `SitTexture` to put into the clipboard
 *
 * Puts the given @texture into the clipboard.
 */
void
sit_clipboard_set_texture (SitClipboard *clipboard,
                           SitTexture   *texture)
{
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));
  g_return_if_fail (SIT_IS_TEXTURE (texture));

  sit_clipboard_set (clipboard, SIT_TYPE_TEXTURE, texture);
}
