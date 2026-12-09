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

#include "sitcontentproviderprivate.h"

#include "sitclipboard.h"
#include "sitcontentformats.h"
#include <glib/gi18n-lib.h>
#include "sitdisplayprivate.h"

/**
 * SitContentProvider:
 *
 * Provides content for the clipboard or for drag-and-drop operations
 * in a number of formats.
 *
 * To create a `SitContentProvider`, use [ctor@Sit.ContentProvider.new_for_value]
 * or [ctor@Sit.ContentProvider.new_for_bytes].
 *
 * SIT knows how to handle common text and image formats out-of-the-box. See
 * [class@Sit.ContentSerializer] and [class@Sit.ContentDeserializer] if you want
 * to add support for application-specific data formats.
 */

typedef struct _SitContentProviderPrivate SitContentProviderPrivate;

struct _SitContentProviderPrivate
{
  SitContentFormats *formats;
};

enum {
  PROP_0,
  PROP_FORMATS,
  PROP_STORABLE_FORMATS,
  N_PROPERTIES
};

enum {
  CONTENT_CHANGED,
  N_SIGNALS
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };
static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (SitContentProvider, sit_content_provider, G_TYPE_OBJECT)

static void
sit_content_provider_real_attach_clipboard (SitContentProvider *provider,
                                            SitClipboard       *clipboard)
{
}

static void
sit_content_provider_real_detach_clipboard (SitContentProvider *provider,
                                            SitClipboard       *clipboard)
{
}

static SitContentFormats *
sit_content_provider_real_ref_formats (SitContentProvider *provider)
{
  return sit_content_formats_new (NULL, 0);
}

static SitContentFormats *
sit_content_provider_real_ref_storable_formats (SitContentProvider *provider)
{
  return sit_content_provider_ref_formats (provider);
}

static void
sit_content_provider_real_write_mime_type_async (SitContentProvider  *provider,
                                                 const char          *mime_type,
                                                 GOutputStream       *stream,
                                                 int                  io_priority,
                                                 GCancellable        *cancellable,
                                                 GAsyncReadyCallback  callback,
                                                 gpointer             user_data)
{
  GTask *task;

  task = g_task_new (provider, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_content_provider_real_write_mime_type_async);

  g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                           _("Cannot provide contents as “%s”"), mime_type);
  g_object_unref (task);
}

static gboolean
sit_content_provider_real_write_mime_type_finish (SitContentProvider  *provider,
                                                  GAsyncResult        *result,
                                                  GError             **error)
{
  g_return_val_if_fail (g_task_is_valid (result, provider), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_content_provider_real_write_mime_type_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static gboolean
sit_content_provider_real_get_value (SitContentProvider  *provider,
                                     GValue              *value,
                                     GError             **error)
{
  g_set_error (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
               _("Cannot provide contents as %s"), G_VALUE_TYPE_NAME (value));

  return FALSE;
}

static void
sit_content_provider_get_property (GObject    *gobject,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitContentProvider *provider = SIT_CONTENT_PROVIDER (gobject);

  switch (prop_id)
    {
    case PROP_FORMATS:
      g_value_take_boxed (value, sit_content_provider_ref_formats (provider));
      break;

    case PROP_STORABLE_FORMATS:
      g_value_take_boxed (value, sit_content_provider_ref_storable_formats (provider));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
      break;
    }
}

static void
sit_content_provider_class_init (SitContentProviderClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->get_property = sit_content_provider_get_property;

  class->attach_clipboard = sit_content_provider_real_attach_clipboard;
  class->detach_clipboard = sit_content_provider_real_detach_clipboard;
  class->ref_formats = sit_content_provider_real_ref_formats;
  class->ref_storable_formats = sit_content_provider_real_ref_storable_formats;
  class->write_mime_type_async = sit_content_provider_real_write_mime_type_async;
  class->write_mime_type_finish = sit_content_provider_real_write_mime_type_finish;
  class->get_value = sit_content_provider_real_get_value;

  /**
   * SitContentProvider:formats: (getter ref_formats)
   *
   * The possible formats that the provider can provide its data in.
   */
  properties[PROP_FORMATS] =
    g_param_spec_boxed ("formats", NULL, NULL,
                        SIT_TYPE_CONTENT_FORMATS,
                        G_PARAM_READABLE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitContentProvider:storable-formats: (getter ref_storable_formats)
   *
   * The subset of formats that clipboard managers should store this provider's data in.
   */
  properties[PROP_STORABLE_FORMATS] =
    g_param_spec_boxed ("storable-formats", NULL, NULL,
                        SIT_TYPE_CONTENT_FORMATS,
                        G_PARAM_READABLE |
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitContentProvider::content-changed:
   *
   * Emitted whenever the content provided by this provider has changed.
   */
  signals[CONTENT_CHANGED] =
    g_signal_new (I_("content-changed"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitContentProviderClass, content_changed),
                  NULL, NULL, NULL,
                  G_TYPE_NONE, 0);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

static void
sit_content_provider_init (SitContentProvider *provider)
{
}

/**
 * sit_content_provider_ref_formats: (get-property formats)
 * @provider: a `SitContentProvider`
 *
 * Gets the formats that the provider can provide its current contents in.
 *
 * Returns: (transfer full): The formats of the provider
 */
SitContentFormats *
sit_content_provider_ref_formats (SitContentProvider *provider)
{
  g_return_val_if_fail (SIT_IS_CONTENT_PROVIDER (provider), NULL);

  return SIT_CONTENT_PROVIDER_GET_CLASS (provider)->ref_formats (provider);
}

/**
 * sit_content_provider_ref_storable_formats: (get-property storable-formats)
 * @provider: a `SitContentProvider`
 *
 * Gets the formats that the provider suggests other applications to store
 * the data in.
 *
 * An example of such an application would be a clipboard manager.
 *
 * This can be assumed to be a subset of [method@Sit.ContentProvider.ref_formats].
 *
 * Returns: (transfer full): The storable formats of the provider
 */
SitContentFormats *
sit_content_provider_ref_storable_formats (SitContentProvider *provider)
{
  g_return_val_if_fail (SIT_IS_CONTENT_PROVIDER (provider), NULL);

  return SIT_CONTENT_PROVIDER_GET_CLASS (provider)->ref_storable_formats (provider);
}

/**
 * sit_content_provider_content_changed:
 * @provider: a `SitContentProvider`
 *
 * Emits the ::content-changed signal.
 */
void
sit_content_provider_content_changed (SitContentProvider *provider)
{
  g_return_if_fail (SIT_IS_CONTENT_PROVIDER (provider));

  g_signal_emit (provider, signals[CONTENT_CHANGED], 0);

  g_object_notify_by_pspec (G_OBJECT (provider), properties[PROP_FORMATS]);
}

/**
 * sit_content_provider_write_mime_type_async:
 * @provider: a `SitContentProvider`
 * @mime_type: the mime type to provide the data in
 * @stream: the `GOutputStream` to write to
 * @io_priority: I/O priority of the request.
 * @cancellable: (nullable): optional `GCancellable` object, %NULL to ignore.
 * @callback: (scope async) (closure user_data): callback to call when the request is satisfied
 * @user_data: the data to pass to callback function
 *
 * Asynchronously writes the contents of @provider to @stream in the given
 * @mime_type.
 *
 * The given mime type does not need to be listed in the formats returned by
 * [method@Sit.ContentProvider.ref_formats]. However, if the given `GType` is
 * not supported, `G_IO_ERROR_NOT_SUPPORTED` will be reported.
 *
 * The given @stream will not be closed.
 */
void
sit_content_provider_write_mime_type_async (SitContentProvider  *provider,
                                            const char          *mime_type,
                                            GOutputStream       *stream,
                                            int                  io_priority,
                                            GCancellable        *cancellable,
                                            GAsyncReadyCallback  callback,
                                            gpointer             user_data)
{
  g_return_if_fail (SIT_IS_CONTENT_PROVIDER (provider));
  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (G_IS_OUTPUT_STREAM (stream));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));

  SIT_CONTENT_PROVIDER_GET_CLASS (provider)->write_mime_type_async (provider,
                                                                    g_intern_string (mime_type),
                                                                    stream,
                                                                    io_priority,
                                                                    cancellable,
                                                                    callback,
                                                                    user_data);
}

/**
 * sit_content_provider_write_mime_type_finish:
 * @provider: a `SitContentProvider`
 * @result: a `GAsyncResult`
 * @error: a `GError` location to store the error occurring
 *
 * Finishes an asynchronous write operation.
 *
 * See [method@Sit.ContentProvider.write_mime_type_async].
 *
 * Returns: %TRUE if the operation was completed successfully. Otherwise
 *   @error will be set to describe the failure.
 */
gboolean
sit_content_provider_write_mime_type_finish (SitContentProvider  *provider,
                                             GAsyncResult        *result,
                                             GError             **error)
{
  g_return_val_if_fail (SIT_IS_CONTENT_PROVIDER (provider), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  return SIT_CONTENT_PROVIDER_GET_CLASS (provider)->write_mime_type_finish (provider, result, error);
}

/**
 * sit_content_provider_get_value:
 * @provider: a `SitContentProvider`
 * @value: (out caller-allocates): the `GValue` to fill
 * @error: a `GError` location to store the error occurring
 *
 * Gets the contents of @provider stored in @value.
 *
 * The @value will have been initialized to the `GType` the value should be
 * provided in. This given `GType` does not need to be listed in the formats
 * returned by [method@Sit.ContentProvider.ref_formats]. However, if the
 * given `GType` is not supported, this operation can fail and
 * `G_IO_ERROR_NOT_SUPPORTED` will be reported.
 *
 * Returns: %TRUE if the value was set successfully. Otherwise
 *   @error will be set to describe the failure.
 */
gboolean
sit_content_provider_get_value (SitContentProvider  *provider,
                                GValue              *value,
                                GError             **error)
{
  g_return_val_if_fail (SIT_IS_CONTENT_PROVIDER (provider), FALSE);
  g_return_val_if_fail (G_IS_VALUE (value), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  return SIT_CONTENT_PROVIDER_GET_CLASS (provider)->get_value (provider,
                                                               value,
                                                               error);
}

void
sit_content_provider_attach_clipboard (SitContentProvider *provider,
                                       SitClipboard       *clipboard)
{
  g_return_if_fail (SIT_IS_CONTENT_PROVIDER (provider));
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));

  SIT_CONTENT_PROVIDER_GET_CLASS (provider)->attach_clipboard (provider, clipboard);
}

void
sit_content_provider_detach_clipboard (SitContentProvider *provider,
                                       SitClipboard       *clipboard)
{
  g_return_if_fail (SIT_IS_CONTENT_PROVIDER (provider));
  g_return_if_fail (SIT_IS_CLIPBOARD (clipboard));

  SIT_CONTENT_PROVIDER_GET_CLASS (provider)->detach_clipboard (provider, clipboard);
}
