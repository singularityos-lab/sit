/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 Benjamin Otte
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

#include <gio/gio.h>

#include "sitcontentserializer.h"

#include "sitcontentformatsprivate.h"
#include "filetransferportalprivate.h"
#include "sittextureprivate.h"
#include "sitrgba.h"
#include "loaders/sitpngprivate.h"
#include "loaders/sittiffprivate.h"
#include "loaders/sitjpegprivate.h"
#include "sitmemorytextureprivate.h"
#include "sitdisplayprivate.h"

#include <string.h>


/**
 * SitContentSerializer:
 *
 * Serializes content for inter-application data transfers.
 *
 * The `SitContentSerializer` transforms an object that is identified
 * by a GType into a serialized form (i.e. a byte stream) that is
 * identified by a mime type.
 *
 * SIT provides serializers and deserializers for common data types
 * such as text, colors, images or file lists. To register your own
 * serialization functions, use [func@Sit.content_register_serializer].
 *
 * Also see [class@Sit.ContentDeserializer].
 */

typedef struct _Serializer Serializer;

struct _Serializer
{
  const char *                    mime_type; /* interned */
  GType                           type;
  SitContentSerializeFunc         serialize;
  gpointer                        data;
  GDestroyNotify                  notify;
};

GQueue serializers = G_QUEUE_INIT;

#define SIT_CONTENT_SERIALIZER_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_SERIALIZER, SitContentSerializerClass))
#define SIT_IS_CONTENT_SERIALIZER_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_SERIALIZER))
#define SIT_CONTENT_SERIALIZER_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_SERIALIZER, SitContentSerializerClass))

typedef struct _SitContentSerializerClass SitContentSerializerClass;

struct _SitContentSerializer
{
  GObject parent_instance;

  const char *mime_type; /* interned */
  GValue value;
  GOutputStream *stream;
  int priority;
  gboolean returned;
  GCancellable *cancellable;
  gpointer user_data;
  GAsyncReadyCallback callback;
  gpointer callback_data;

  gpointer task_data;
  GDestroyNotify task_notify;

  GError *error;
};

struct _SitContentSerializerClass
{
  GObjectClass parent_class;
};

static gpointer
sit_content_serializer_async_result_get_user_data (GAsyncResult *res)
{
  return SIT_CONTENT_SERIALIZER (res)->callback_data;
}

static GObject *
sit_content_serializer_async_result_get_source_object (GAsyncResult *res)
{
  return NULL;
}

static void
sit_content_serializer_async_result_iface_init (GAsyncResultIface *iface)
{
  iface->get_user_data = sit_content_serializer_async_result_get_user_data;
  iface->get_source_object = sit_content_serializer_async_result_get_source_object;
}

G_DEFINE_TYPE_WITH_CODE (SitContentSerializer, sit_content_serializer, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_ASYNC_RESULT, sit_content_serializer_async_result_iface_init))

static void
sit_content_serializer_finalize (GObject *object)
{
  SitContentSerializer *serializer = SIT_CONTENT_SERIALIZER (object);

  g_value_unset (&serializer->value);
  g_clear_object (&serializer->stream);
  g_clear_object (&serializer->cancellable);
  g_clear_error (&serializer->error);

  if (serializer->task_notify)
    serializer->task_notify (serializer->task_data);

  G_OBJECT_CLASS (sit_content_serializer_parent_class)->finalize (object);
}

static void
sit_content_serializer_class_init (SitContentSerializerClass *content_serializer_class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (content_serializer_class);

  object_class->finalize = sit_content_serializer_finalize;
}

static void
sit_content_serializer_init (SitContentSerializer *content_serializer)
{
}

static void
sit_content_serializer_run (const char              *mime_type,
                            const GValue            *value,
                            GOutputStream           *stream,
                            int                      priority,
                            GCancellable            *cancellable,
                            SitContentSerializeFunc  serialize_func,
                            gpointer                 user_data,
                            GAsyncReadyCallback      callback,
                            gpointer                 callback_data)
{
  SitContentSerializer *serializer;

  serializer = g_object_new (SIT_TYPE_CONTENT_SERIALIZER, NULL);

  serializer->mime_type = mime_type;
  g_value_init (&serializer->value, G_VALUE_TYPE (value));
  g_value_copy (value, &serializer->value);
  serializer->stream = g_object_ref (stream);
  serializer->priority = priority;
  if (cancellable)
    serializer->cancellable = g_object_ref (cancellable);
  serializer->user_data = user_data;
  serializer->callback = callback;
  serializer->callback_data = callback_data;

  serialize_func (serializer);
}

/**
 * sit_content_serializer_get_mime_type:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the mime type to serialize to.
 *
 * Returns: (transfer none): the mime type for the current operation
 */
const char *
sit_content_serializer_get_mime_type (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return serializer->mime_type;
}

/**
 * sit_content_serializer_get_gtype:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the `GType` to of the object to serialize.
 *
 * Returns: the `GType` for the current operation
 */
GType
sit_content_serializer_get_gtype (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), G_TYPE_INVALID);

  return G_VALUE_TYPE (&serializer->value);
}

/**
 * sit_content_serializer_get_value:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the `GValue` to read the object to serialize from.
 *
 * Returns: (transfer none): the `GValue` for the current operation
 */
const GValue *
sit_content_serializer_get_value (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return &serializer->value;
}

/**
 * sit_content_serializer_get_output_stream:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the output stream for the current operation.
 *
 * This is the stream that was passed to [func@content_serialize_async].
 *
 * Returns: (transfer none): the output stream for the current operation
 */
GOutputStream *
sit_content_serializer_get_output_stream (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return serializer->stream;
}

/**
 * sit_content_serializer_get_priority:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the I/O priority for the current operation.
 *
 * This is the priority that was passed to [func@content_serialize_async].
 *
 * Returns: the I/O priority for the current operation
 */
int
sit_content_serializer_get_priority (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), G_PRIORITY_DEFAULT);

  return serializer->priority;
}

/**
 * sit_content_serializer_get_cancellable:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the cancellable for the current operation.
 *
 * This is the `GCancellable` that was passed to [func@content_serialize_async].
 *
 * Returns: (transfer none) (nullable): the cancellable for the current operation
 */
GCancellable *
sit_content_serializer_get_cancellable (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return serializer->cancellable;
}

/**
 * sit_content_serializer_get_user_data:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the user data that was passed when the serializer was registered.
 *
 * Returns: (transfer none): the user data for this serializer
 */
gpointer
sit_content_serializer_get_user_data (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return serializer->user_data;
}

/**
 * sit_content_serializer_set_task_data:
 * @serializer: a `SitContentSerializer`
 * @data: data to associate with this operation
 * @notify: destroy notify for @data
 *
 * Associate data with the current serialization operation.
 */
void
sit_content_serializer_set_task_data (SitContentSerializer   *serializer,
                                      gpointer                data,
                                      GDestroyNotify          notify)
{
  g_return_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer));

  if (serializer->task_notify)
    serializer->task_notify (serializer->task_data);

  serializer->task_data = data;
  serializer->task_notify = notify;
}

/**
 * sit_content_serializer_get_task_data:
 * @serializer: a `SitContentSerializer`
 *
 * Gets the data that was associated with the current operation.
 *
 * See [method@Sit.ContentSerializer.set_task_data].
 *
 * Returns: (transfer none): the task data for @serializer
 */
gpointer
sit_content_serializer_get_task_data (SitContentSerializer *serializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer), NULL);

  return serializer->task_data;
}

static gboolean
sit_content_serializer_emit_callback (gpointer data)
{
  SitContentSerializer *serializer = data;

  if (serializer->callback)
    {
      serializer->callback (NULL, G_ASYNC_RESULT (serializer), serializer->callback_data);
    }

  return G_SOURCE_REMOVE;
}

/**
 * sit_content_serializer_return_success:
 * @serializer: a `SitContentSerializer`
 *
 * Indicate that the serialization has been successfully completed.
 */
void
sit_content_serializer_return_success (SitContentSerializer *serializer)
{
  g_return_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer));
  g_return_if_fail (!serializer->returned);
  guint source_id;

  serializer->returned = TRUE;
  source_id = g_idle_add_full (serializer->priority,
                               sit_content_serializer_emit_callback,
                               serializer,
                               g_object_unref);
  sit_source_set_static_name_by_id (source_id, "[sit] sit_content_serializer_emit_callback");
  /* NB: the idle will destroy our reference */
}

/**
 * sit_content_serializer_return_error:
 * @serializer: a `SitContentSerializer`
 * @error: (transfer full): a `GError`
 *
 * Indicate that the serialization has ended with an error.
 *
 * This function consumes @error.
 */
void
sit_content_serializer_return_error (SitContentSerializer *serializer,
                                     GError               *error)
{
  g_return_if_fail (SIT_IS_CONTENT_SERIALIZER (serializer));
  g_return_if_fail (!serializer->returned);
  g_return_if_fail (error != NULL);

  serializer->error = error;
  /* FIXME: naming */
  sit_content_serializer_return_success (serializer);
}

/**
 * sit_content_register_serializer:
 * @type: the type of objects that the function can serialize
 * @mime_type: the mime type to serialize to
 * @serialize: the callback
 * @data: data that @serialize can access
 * @notify: destroy notify for @data
 *
 * Registers a function to serialize objects of a given type.
 *
 * Since 4.20, when looking up a serializer to use, SIT will
 * use the last registered serializer for a given mime type,
 * so applications can override the built-in serializers.
 */
void
sit_content_register_serializer (GType                    type,
                                 const char              *mime_type,
                                 SitContentSerializeFunc  serialize,
                                 gpointer                 data,
                                 GDestroyNotify           notify)
{
  Serializer *serializer;

  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (serialize != NULL);

  serializer = g_new0 (Serializer, 1);

  serializer->mime_type = g_intern_string (mime_type);
  serializer->type = type;
  serializer->serialize = serialize;
  serializer->data = data;
  serializer->notify = notify;

  g_queue_push_tail (&serializers, serializer);
}

static Serializer *
lookup_serializer (const char *mime_type,
                   GType       type)
{
  GList *l;

  g_return_val_if_fail (mime_type != NULL, NULL);

  mime_type = g_intern_string (mime_type);

  for (l = g_queue_peek_tail_link (&serializers); l; l = l->prev)
    {
      Serializer *serializer = l->data;

      if (serializer->mime_type == mime_type &&
          serializer->type == type)
        return serializer;
    }

  return NULL;
}

/**
 * sit_content_formats_union_serialize_gtypes:
 * @formats: (transfer full): a `SitContentFormats`
 *
 * Add GTypes for the mime types in @formats for which serializers are
 * registered.
 *
 * Return: a new `SitContentFormats`
 */
SitContentFormats *
sit_content_formats_union_serialize_gtypes (SitContentFormats *formats)
{
  SitContentFormatsBuilder *builder;
  GList *l;

  g_return_val_if_fail (formats != NULL, NULL);

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_formats (builder, formats);

  for (l = g_queue_peek_head_link (&serializers); l; l = l->next)
    {
      Serializer *serializer = l->data;

      if (sit_content_formats_contain_mime_type (formats, serializer->mime_type))
        sit_content_formats_builder_add_gtype (builder, serializer->type);
    }

  sit_content_formats_unref (formats);

  return sit_content_formats_builder_free_to_formats (builder);
}

/**
 * sit_content_formats_union_serialize_mime_types:
 * @formats: (transfer full):  a `SitContentFormats`
 *
 * Add mime types for GTypes in @formats for which serializers are
 * registered.
 *
 * Return: a new `SitContentFormats`
 */
SitContentFormats *
sit_content_formats_union_serialize_mime_types (SitContentFormats *formats)
{
  SitContentFormatsBuilder *builder;
  GList *l;

  g_return_val_if_fail (formats != NULL, NULL);

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_formats (builder, formats);

  for (l = g_queue_peek_head_link (&serializers); l; l = l->next)
    {
      Serializer *serializer = l->data;

      if (sit_content_formats_contain_gtype (formats, serializer->type))
        sit_content_formats_builder_add_mime_type (builder, serializer->mime_type);
    }

  sit_content_formats_unref (formats);

  return sit_content_formats_builder_free_to_formats (builder);
}

static void
serialize_not_found (SitContentSerializer *serializer)
{
  GError *error = g_error_new (G_IO_ERROR,
                               G_IO_ERROR_NOT_FOUND,
                               "Could not convert data from %s to %s",
                               g_type_name (sit_content_serializer_get_gtype (serializer)),
                               sit_content_serializer_get_mime_type (serializer));
  sit_content_serializer_return_error (serializer, error);
}

/**
 * sit_content_serialize_async:
 * @stream: a `GOutputStream` to write the serialized content to
 * @mime_type: the mime type to serialize to
 * @value: the content to serialize
 * @io_priority: the I/O priority of the operation
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure): callback to call when the operation is done
 * @user_data: data to pass to the callback function
 *
 * Serialize content and write it to the given output stream, asynchronously.
 *
 * The default I/O priority is %G_PRIORITY_DEFAULT (i.e. 0), and lower numbers
 * indicate a higher priority.
 */
void
sit_content_serialize_async (GOutputStream       *stream,
                             const char          *mime_type,
                             const GValue        *value,
                             int                  io_priority,
                             GCancellable        *cancellable,
                             GAsyncReadyCallback  callback,
                             gpointer             user_data)
{
  Serializer *serializer;

  g_return_if_fail (G_IS_OUTPUT_STREAM (stream));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  serializer = lookup_serializer (mime_type, G_VALUE_TYPE (value));

  sit_content_serializer_run (mime_type,
                              value,
                              stream,
                              io_priority,
                              cancellable,
                              serializer ? serializer->serialize : serialize_not_found,
                              serializer ? serializer->data : NULL,
                              callback,
                              user_data);
}

/**
 * sit_content_serialize_finish:
 * @result: the `GAsyncResult`
 * @error: return location for an error
 *
 * Finishes a content serialization operation.
 *
 * Returns: %TRUE if the operation was successful, %FALSE if an
 *   error occurred. In this case, @error is set
 */
gboolean
sit_content_serialize_finish (GAsyncResult  *result,
                              GError       **error)
{
  SitContentSerializer *serializer;

  g_return_val_if_fail (SIT_IS_CONTENT_SERIALIZER (result), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  serializer = SIT_CONTENT_SERIALIZER (result);

  if (serializer->error)
    {
      if (error)
        *error = g_error_copy (serializer->error);
      return FALSE;
    }

  return TRUE;
}

/*** SERIALIZERS ***/


static void
texture_serializer_finish (GObject      *source,
                           GAsyncResult *res,
                           gpointer      user_data)
{
  SitContentSerializer *serializer = SIT_CONTENT_SERIALIZER (source);
  GError *error = NULL;

  if (!g_task_propagate_boolean (G_TASK (res), &error))
    sit_content_serializer_return_error (serializer, error);
  else
    sit_content_serializer_return_success (serializer);
}

static void
serialize_texture_in_thread (GTask        *task,
                             gpointer      source_object,
                             gpointer      task_data,
                             GCancellable *cancellable)
{
  SitContentSerializer *serializer = source_object;
  const GValue *value;
  SitTexture *texture;
  GBytes *bytes = NULL;
  GError *error = NULL;
  gboolean result = FALSE;
  GInputStream *input;
  gssize spliced;

  value = sit_content_serializer_get_value (serializer);
  texture = g_value_get_object (value);

  if (strcmp (sit_content_serializer_get_mime_type (serializer), "image/png") == 0)
    bytes = sit_save_png (texture, NULL);
  else if (strcmp (sit_content_serializer_get_mime_type (serializer), "image/tiff") == 0)
    bytes = sit_save_tiff (texture);
  else if (strcmp (sit_content_serializer_get_mime_type (serializer), "image/jpeg") == 0)
    bytes = sit_save_jpeg (texture);
  else
    g_assert_not_reached ();

  input = g_memory_input_stream_new_from_bytes (bytes);
  spliced = g_output_stream_splice (sit_content_serializer_get_output_stream (serializer),
                                    input,
                                    G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE,
                                    sit_content_serializer_get_cancellable (serializer),
                                    &error);
  g_object_unref (input);
  g_bytes_unref (bytes);

  result = spliced != -1;

  if (result)
    g_task_return_boolean (task, result);
  else
    g_task_return_error (task, error);
}

static void
texture_serializer (SitContentSerializer *serializer)
{
  GTask *task;

  task = g_task_new (serializer,
                     sit_content_serializer_get_cancellable (serializer),
                     texture_serializer_finish,
                     NULL);
  g_task_run_in_thread (task, serialize_texture_in_thread);
  g_object_unref (task);
}

static void
string_serializer_finish (GObject      *source,
                          GAsyncResult *result,
                          gpointer      serializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;

  if (!g_output_stream_write_all_finish (stream, result, NULL, &error))
    sit_content_serializer_return_error (serializer, error);
  else
    sit_content_serializer_return_success (serializer);
}

static void
string_serializer (SitContentSerializer *serializer)
{
  GOutputStream *filter;
  GCharsetConverter *converter;
  GError *error = NULL;
  const char *text;

  converter = g_charset_converter_new (sit_content_serializer_get_user_data (serializer),
                                       "utf-8",
                                       &error);
  if (converter == NULL)
    {
      sit_content_serializer_return_error (serializer, error);
      return;
    }
  g_charset_converter_set_use_fallback (converter, TRUE);

  filter = g_converter_output_stream_new (sit_content_serializer_get_output_stream (serializer),
                                          G_CONVERTER (converter));
  g_object_unref (converter);

  text = g_value_get_string (sit_content_serializer_get_value (serializer));
  if (text == NULL)
    text = "";

  g_output_stream_write_all_async (filter,
                                   text,
                                   strlen (text),
                                   sit_content_serializer_get_priority (serializer),
                                   sit_content_serializer_get_cancellable (serializer),
                                   string_serializer_finish,
                                   serializer);
  g_object_unref (filter);
}

static void
file_serializer_finish (GObject      *source,
                        GAsyncResult *result,
                        gpointer      serializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;

  if (!g_output_stream_write_all_finish (stream, result, NULL, &error))
    sit_content_serializer_return_error (serializer, error);
  else
    sit_content_serializer_return_success (serializer);
}


static const char *
file_force_uri_schemas[] = { "content", "http", "https" };
static char *
file_get_native_uri (GFile *file)
{
  char *path;

  /*
   * We want to convert URIs to file:// URIs, so other applications
   * that do not use GIO/GVFS can read text/uri-list from the clipboard.
   *
   * But we don't want to do that for URIs that are widely understood,
   * so for lack of better APIs, we whitelist those.
   */
  for (gsize i = 0; i < G_N_ELEMENTS (file_force_uri_schemas); i++)
    if (g_file_has_uri_scheme (file, file_force_uri_schemas[i]))
        return g_file_get_uri (file);

  path = g_file_get_path (file);
  if (path != NULL)
    {
      char *uri = g_filename_to_uri (path, NULL, NULL);
      g_free (path);
      return uri;
    }

  return g_file_get_uri (file);
}

static void
file_uri_serializer (SitContentSerializer *serializer)
{
  GFile *file;
  GString *str;
  const GValue *value;
  char *uri;

  str = g_string_new (NULL);
  value = sit_content_serializer_get_value (serializer);

  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      file = g_value_get_object (sit_content_serializer_get_value (serializer));
      if (file)
        {
          uri = file_get_native_uri (file);
          g_string_append (str, uri);
          g_free (uri);
        }
      else
        {
          g_string_append (str, "# SIT does not crash when copying a NULL GFile!");
        }
      g_string_append (str, "\r\n");
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_FILE_LIST))
    {
      GSList *l;

      for (l = g_value_get_boxed (value); l; l = l->next)
        {
          uri = file_get_native_uri (l->data);
          g_string_append (str, uri);
          g_free (uri);
          g_string_append (str, "\r\n");
        }
    }

  g_output_stream_write_all_async (sit_content_serializer_get_output_stream (serializer),
                                   str->str,
                                   str->len,
                                   sit_content_serializer_get_priority (serializer),
                                   sit_content_serializer_get_cancellable (serializer),
                                   file_serializer_finish,
                                   serializer);
  sit_content_serializer_set_task_data (serializer, g_string_free (str, FALSE), g_free);
}

static void
file_text_serializer (SitContentSerializer *serializer)
{
  const GValue *value;
  char *path = NULL;

  value = sit_content_serializer_get_value (serializer);

  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      GFile *file;

      file = g_value_get_object (value);
      if (file)
        {
          path = g_file_get_path (file);
          if (path == NULL)
            path = g_file_get_uri (file);
        }
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_FILE_LIST))
    {
      GString *str;
      GSList *l;

      str = g_string_new (NULL);

      for (l = g_value_get_boxed (value); l; l = l->next)
        {
          path = g_file_get_path (l->data);
          if (path == NULL)
            path = g_file_get_uri (l->data);
          g_string_append (str, path);
          g_free (path);
          if (l->next)
            g_string_append (str, "\n");
        }
      path = g_string_free (str, FALSE);
    }

  g_assert (path != NULL);

  g_output_stream_write_all_async (sit_content_serializer_get_output_stream (serializer),
                                   path,
                                   strlen (path),
                                   sit_content_serializer_get_priority (serializer),
                                   sit_content_serializer_get_cancellable (serializer),
                                   file_serializer_finish,
                                   serializer);
  sit_content_serializer_set_task_data (serializer, path, g_free);
}

static void
color_serializer_finish (GObject      *source,
                         GAsyncResult *result,
                         gpointer      serializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;

  if (!g_output_stream_write_all_finish (stream, result, NULL, &error))
    sit_content_serializer_return_error (serializer, error);
  else
    sit_content_serializer_return_success (serializer);
}

static void
color_serializer (SitContentSerializer *serializer)
{
  const GValue *value;
  SitRGBA *rgba;
  guint16 *data;

  value = sit_content_serializer_get_value (serializer);
  rgba = g_value_get_boxed (value);
  data = g_new0 (guint16, 4);
  if (rgba)
    {
      data[0] = (guint16) (rgba->red * 65535);
      data[1] = (guint16) (rgba->green * 65535);
      data[2] = (guint16) (rgba->blue * 65535);
      data[3] = (guint16) (rgba->alpha * 65535);
    }

  g_output_stream_write_all_async (sit_content_serializer_get_output_stream (serializer),
                                   data,
                                   4 * sizeof (guint16),
                                   sit_content_serializer_get_priority (serializer),
                                   sit_content_serializer_get_cancellable (serializer),
                                   color_serializer_finish,
                                   serializer);
  sit_content_serializer_set_task_data (serializer, data, g_free);
}

void
sit_content_init_serializers (void)
{
  static gboolean initialized = FALSE;
  const char *charset;

  if (initialized)
    return;

  initialized = TRUE;

  /* Textures */

  sit_content_register_serializer (SIT_TYPE_TEXTURE,
                                   "image/png",
                                   texture_serializer,
                                   NULL, NULL);

  sit_content_register_serializer (SIT_TYPE_TEXTURE,
                                   "image/tiff",
                                   texture_serializer,
                                   NULL, NULL);

  sit_content_register_serializer (SIT_TYPE_TEXTURE,
                                   "image/jpeg",
                                   texture_serializer,
                                   NULL, NULL);


  /* Files */

  sit_content_register_serializer (G_TYPE_FILE,
                                   "text/plain;charset=utf-8",
                                   file_text_serializer,
                                   NULL,
                                   NULL);
  sit_content_register_serializer (G_TYPE_FILE,
                                   "text/uri-list",
                                   file_uri_serializer,
                                   NULL,
                                   NULL);
  sit_content_register_serializer (SIT_TYPE_FILE_LIST,
                                   "text/plain;charset=utf-8",
                                   file_text_serializer,
                                   NULL,
                                   NULL);
  sit_content_register_serializer (SIT_TYPE_FILE_LIST,
                                   "text/uri-list",
                                   file_uri_serializer,
                                   NULL,
                                   NULL);

  file_transfer_portal_register ();

  /* Strings */

  sit_content_register_serializer (G_TYPE_STRING,
                                   "text/plain;charset=utf-8",
                                   string_serializer,
                                   (gpointer) "utf-8",
                                   NULL);

  if (!g_get_charset (&charset))
    {
      char *mime = g_strdup_printf ("text/plain;charset=%s", charset);
      sit_content_register_serializer (G_TYPE_STRING,
                                       mime,
                                       string_serializer,
                                       (gpointer) charset,
                                       NULL);
      g_free (mime);
    }

  sit_content_register_serializer (G_TYPE_STRING,
                                   "text/plain",
                                   string_serializer,
                                   (gpointer) "ASCII",
                                   NULL);

  /* Colors */

  sit_content_register_serializer (SIT_TYPE_RGBA,
                                   "application/x-color",
                                   color_serializer,
                                   NULL,
                                   NULL);
}

