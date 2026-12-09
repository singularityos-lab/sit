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

#include "sitcontentdeserializer.h"

#include "sitcontentformatsprivate.h"
#include "filetransferportalprivate.h"
#include "sittexture.h"
#include "sitrgbaprivate.h"
#include "sitdisplayprivate.h"
#include "loaders/sitpngprivate.h"
#include "loaders/sittiffprivate.h"



/**
 * SitContentDeserializer:
 *
 * Deserializes content received via inter-application data transfers.
 *
 * The `SitContentDeserializer` transforms serialized content that is
 * identified by a mime type into an object identified by a GType.
 *
 * SIT provides serializers and deserializers for common data types
 * such as text, colors, images or file lists. To register your own
 * deserialization functions, use [func@content_register_deserializer].
 *
 * Also see [class@Sit.ContentSerializer].
 */

typedef struct _Deserializer Deserializer;

struct _Deserializer
{
  const char *                    mime_type; /* interned */
  GType                           type;
  SitContentDeserializeFunc       deserialize;
  gpointer                        data;
  GDestroyNotify                  notify;
};

GQueue deserializers = G_QUEUE_INIT;

#define SIT_CONTENT_DESERIALIZER_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_DESERIALIZER, SitContentDeserializerClass))
#define SIT_IS_CONTENT_DESERIALIZER_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_DESERIALIZER))
#define SIT_CONTENT_DESERIALIZER_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_DESERIALIZER, SitContentDeserializerClass))

typedef struct _SitContentDeserializerClass SitContentDeserializerClass;

struct _SitContentDeserializer
{
  GObject parent_instance;

  const char *mime_type; /* interned */
  GValue value;
  GInputStream *stream;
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

struct _SitContentDeserializerClass
{
  GObjectClass parent_class;
};

static gpointer
sit_content_deserializer_async_result_get_user_data (GAsyncResult *res)
{
  return SIT_CONTENT_DESERIALIZER (res)->callback_data;
}

static GObject *
sit_content_deserializer_async_result_get_source_object (GAsyncResult *res)
{
  return NULL;
}

static void
sit_content_deserializer_async_result_iface_init (GAsyncResultIface *iface)
{
  iface->get_user_data = sit_content_deserializer_async_result_get_user_data;
  iface->get_source_object = sit_content_deserializer_async_result_get_source_object;
}

G_DEFINE_TYPE_WITH_CODE (SitContentDeserializer, sit_content_deserializer, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_ASYNC_RESULT, sit_content_deserializer_async_result_iface_init))

static void
sit_content_deserializer_finalize (GObject *object)
{
  SitContentDeserializer *deserializer = SIT_CONTENT_DESERIALIZER (object);

  g_value_unset (&deserializer->value);
  g_clear_object (&deserializer->stream);
  g_clear_object (&deserializer->cancellable);
  g_clear_error (&deserializer->error);

  if (deserializer->task_notify)
    deserializer->task_notify (deserializer->task_data);

  G_OBJECT_CLASS (sit_content_deserializer_parent_class)->finalize (object);
}

static void
sit_content_deserializer_class_init (SitContentDeserializerClass *content_deserializer_class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (content_deserializer_class);

  object_class->finalize = sit_content_deserializer_finalize;
}

static void
sit_content_deserializer_init (SitContentDeserializer *content_deserializer)
{
}

static void
sit_content_deserializer_run (const char                *mime_type,
                              GType                      type,
                              GInputStream              *stream,
                              int                        priority,
                              GCancellable              *cancellable,
                              SitContentDeserializeFunc  deserialize_func,
                              gpointer                   user_data,
                              GAsyncReadyCallback        callback,
                              gpointer                   callback_data)
{
  SitContentDeserializer *deserializer;

  deserializer = g_object_new (SIT_TYPE_CONTENT_DESERIALIZER, NULL);

  deserializer->mime_type = mime_type;
  g_value_init (&deserializer->value, type);
  deserializer->stream = g_object_ref (stream);
  deserializer->priority = priority;
  if (cancellable)
    deserializer->cancellable = g_object_ref (cancellable);
  deserializer->user_data = user_data;
  deserializer->callback = callback;
  deserializer->callback_data = callback_data;

  deserialize_func (deserializer);
}

/**
 * sit_content_deserializer_get_mime_type:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the mime type to deserialize from.
 *
 * Returns: (transfer none): the mime type for the current operation
 */
const char *
sit_content_deserializer_get_mime_type (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return deserializer->mime_type;
}

/**
 * sit_content_deserializer_get_gtype:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the `GType` to create an instance of.
 *
 * Returns: the `GType` for the current operation
 */
GType
sit_content_deserializer_get_gtype (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), G_TYPE_INVALID);

  return G_VALUE_TYPE (&deserializer->value);
}

/**
 * sit_content_deserializer_get_value:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the `GValue` to store the deserialized object in.
 *
 * Returns: (transfer none): the `GValue` for the current operation
 */
GValue *
sit_content_deserializer_get_value (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return &deserializer->value;
}

/**
 * sit_content_deserializer_get_input_stream:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the input stream for the current operation.
 *
 * This is the stream that was passed to [func@Sit.content_deserialize_async].
 *
 * Returns: (transfer none): the input stream for the current operation
 */
GInputStream *
sit_content_deserializer_get_input_stream (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return deserializer->stream;
}

/**
 * sit_content_deserializer_get_priority:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the I/O priority for the current operation.
 *
 * This is the priority that was passed to [func@Sit.content_deserialize_async].
 *
 * Returns: the I/O priority for the current operation
 */
int
sit_content_deserializer_get_priority (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), G_PRIORITY_DEFAULT);

  return deserializer->priority;
}

/**
 * sit_content_deserializer_get_cancellable:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the cancellable for the current operation.
 *
 * This is the `GCancellable` that was passed to [func@Sit.content_deserialize_async].
 *
 * Returns: (transfer none) (nullable): the cancellable for the current operation
 */
GCancellable *
sit_content_deserializer_get_cancellable (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return deserializer->cancellable;
}

/**
 * sit_content_deserializer_get_user_data:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the user data that was passed when the deserializer was registered.
 *
 * Returns: (transfer none): the user data for this deserializer
 */
gpointer
sit_content_deserializer_get_user_data (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return deserializer->user_data;
}

/**
 * sit_content_deserializer_set_task_data:
 * @deserializer: a `SitContentDeserializer`
 * @data: data to associate with this operation
 * @notify: destroy notify for @data
 *
 * Associate data with the current deserialization operation.
 */
void
sit_content_deserializer_set_task_data (SitContentDeserializer *deserializer,
                                        gpointer                data,
                                        GDestroyNotify          notify)
{
  g_return_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer));

  if (deserializer->task_notify)
    deserializer->task_notify (deserializer->task_data);

  deserializer->task_data = data;
  deserializer->task_notify = notify;
}

/**
 * sit_content_deserializer_get_task_data:
 * @deserializer: a `SitContentDeserializer`
 *
 * Gets the data that was associated with the current operation.
 *
 * See [method@Sit.ContentDeserializer.set_task_data].
 *
 * Returns: (transfer none): the task data for @deserializer
 */
gpointer
sit_content_deserializer_get_task_data (SitContentDeserializer *deserializer)
{
  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer), NULL);

  return deserializer->task_data;
}

static gboolean
sit_content_deserializer_emit_callback (gpointer data)
{
  SitContentDeserializer *deserializer = data;

  if (deserializer->callback)
    {
      deserializer->callback (NULL, G_ASYNC_RESULT (deserializer), deserializer->callback_data);
    }

  return G_SOURCE_REMOVE;
}

/**
 * sit_content_deserializer_return_success:
 * @deserializer: a `SitContentDeserializer`
 *
 * Indicate that the deserialization has been successfully completed.
 */
void
sit_content_deserializer_return_success (SitContentDeserializer *deserializer)
{
  g_return_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer));
  g_return_if_fail (!deserializer->returned);
  guint source_id;

  deserializer->returned = TRUE;
  source_id = g_idle_add_full (deserializer->priority,
                               sit_content_deserializer_emit_callback,
                               deserializer,
                               g_object_unref);
  sit_source_set_static_name_by_id (source_id, "[sit] sit_content_deserializer_emit_callback");
  /* NB: the idle will destroy our reference */
}

/**
 * sit_content_deserializer_return_error:
 * @deserializer: a `SitContentDeserializer`
 * @error: (transfer full): a `GError`
 *
 * Indicate that the deserialization has ended with an error.
 *
 * This function consumes @error.
 */
void
sit_content_deserializer_return_error (SitContentDeserializer *deserializer,
                                       GError                 *error)
{
  g_return_if_fail (SIT_IS_CONTENT_DESERIALIZER (deserializer));
  g_return_if_fail (!deserializer->returned);
  g_return_if_fail (error != NULL);

  deserializer->error = error;
  /* FIXME: naming */
  sit_content_deserializer_return_success (deserializer);
}

/**
 * sit_content_register_deserializer:
 * @mime_type: the mime type which the function can deserialize from
 * @type: the type of objects that the function creates
 * @deserialize: the callback
 * @data: data that @deserialize can access
 * @notify: destroy notify for @data
 *
 * Registers a function to deserialize object of a given type.
 *
 * Since 4.20, when looking up a deserializer to use, SIT will
 * use the last registered deserializer for a given mime type,
 * so applications can override the built-in deserializers.
 */
void
sit_content_register_deserializer (const char                *mime_type,
                                   GType                      type,
                                   SitContentDeserializeFunc  deserialize,
                                   gpointer                   data,
                                   GDestroyNotify             notify)
{
  Deserializer *deserializer;

  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (deserialize != NULL);

  deserializer = g_new0 (Deserializer, 1);

  deserializer->mime_type = g_intern_string (mime_type);
  deserializer->type = type;
  deserializer->deserialize = deserialize;
  deserializer->data = data;
  deserializer->notify = notify;

  g_queue_push_tail (&deserializers, deserializer);
}

static Deserializer *
lookup_deserializer (const char *mime_type,
                     GType       type)
{
  GList *l;

  g_return_val_if_fail (mime_type != NULL, NULL);

  mime_type = g_intern_string (mime_type);

  for (l = g_queue_peek_tail_link (&deserializers); l; l = l->prev)
    {
      Deserializer *deserializer = l->data;

      if (deserializer->mime_type == mime_type &&
          deserializer->type == type)
        return deserializer;
    }

  return NULL;
}

/**
 * sit_content_formats_union_deserialize_gtypes:
 * @formats: (transfer full): a `SitContentFormats`
 *
 * Add GTypes for mime types in @formats for which deserializers are
 * registered.
 *
 * Return: a new `SitContentFormats`
 */
SitContentFormats *
sit_content_formats_union_deserialize_gtypes (SitContentFormats *formats)
{
  SitContentFormatsBuilder *builder;
  GList *l;

  g_return_val_if_fail (formats != NULL, NULL);

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_formats (builder, formats);

  if (!sit_content_formats_is_empty (formats))
    {
      for (l = g_queue_peek_head_link (&deserializers); l; l = l->next)
        {
          Deserializer *deserializer = l->data;

          if (sit_content_formats_contain_mime_type (formats, deserializer->mime_type))
            sit_content_formats_builder_add_gtype (builder, deserializer->type);
        }
    }

  sit_content_formats_unref (formats);

  return sit_content_formats_builder_free_to_formats (builder);
}

/**
 * sit_content_formats_union_deserialize_mime_types:
 * @formats: (transfer full): a `SitContentFormats`
 *
 * Add mime types for GTypes in @formats for which deserializers are
 * registered.
 *
 * Return: a new `SitContentFormats`
 */
SitContentFormats *
sit_content_formats_union_deserialize_mime_types (SitContentFormats *formats)
{
  SitContentFormatsBuilder *builder;
  GList *l;

  g_return_val_if_fail (formats != NULL, NULL);

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_formats (builder, formats);

  if (!sit_content_formats_is_empty (formats))
    {
      for (l = g_queue_peek_head_link (&deserializers); l; l = l->next)
        {
          Deserializer *deserializer = l->data;

          if (sit_content_formats_contain_gtype (formats, deserializer->type))
            sit_content_formats_builder_add_mime_type (builder, deserializer->mime_type);
        }
    }

  sit_content_formats_unref (formats);

  return sit_content_formats_builder_free_to_formats (builder);
}

static void
deserialize_not_found (SitContentDeserializer *deserializer)
{
  GError *error = g_error_new (G_IO_ERROR,
                               G_IO_ERROR_NOT_FOUND,
                               "Could not convert data from %s to %s",
                               sit_content_deserializer_get_mime_type (deserializer),
                               g_type_name (sit_content_deserializer_get_gtype (deserializer)));
  sit_content_deserializer_return_error (deserializer, error);
}

/**
 * sit_content_deserialize_async:
 * @stream: a `GInputStream` to read the serialized content from
 * @mime_type: the mime type to deserialize from
 * @type: the GType to deserialize from
 * @io_priority: the I/O priority of the operation
 * @cancellable: (nullable): optional `GCancellable` object
 * @callback: (scope async) (closure user_data): callback to call when the operation is done
 * @user_data: data to pass to the callback function
 *
 * Reads content from the given input stream and deserialize it, asynchronously.
 *
 * The default I/O priority is `G_PRIORITY_DEFAULT` (i.e. 0), and lower numbers
 * indicate a higher priority.
 */
void
sit_content_deserialize_async (GInputStream        *stream,
                               const char          *mime_type,
                               GType                type,
                               int                  io_priority,
                               GCancellable        *cancellable,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
  Deserializer *deserializer;

  g_return_if_fail (G_IS_INPUT_STREAM (stream));
  g_return_if_fail (mime_type != NULL);
  g_return_if_fail (G_TYPE_IS_VALUE_TYPE (type));
  g_return_if_fail (cancellable == NULL || G_IS_CANCELLABLE (cancellable));
  g_return_if_fail (callback != NULL);

  deserializer = lookup_deserializer (mime_type, type);

  sit_content_deserializer_run (mime_type,
                                type,
                                stream,
                                io_priority,
                                cancellable,
                                deserializer ? deserializer->deserialize : deserialize_not_found,
                                deserializer ? deserializer->data : NULL,
                                callback,
                                user_data);
}

/**
 * sit_content_deserialize_finish:
 * @result: the `GAsyncResult`
 * @value: (out): return location for the result of the operation
 * @error: return location for an error
 *
 * Finishes a content deserialization operation.
 *
 * Returns: %TRUE if the operation was successful. In this case,
 *   @value is set. %FALSE if an error occurred. In this case,
 *   @error is set
 */
gboolean
sit_content_deserialize_finish (GAsyncResult  *result,
                                GValue        *value,
                                GError       **error)
{
  SitContentDeserializer *deserializer;

  g_return_val_if_fail (SIT_IS_CONTENT_DESERIALIZER (result), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);
  deserializer = SIT_CONTENT_DESERIALIZER (result);
  if (G_VALUE_TYPE (value) == 0)
    g_value_init (value, G_VALUE_TYPE (&deserializer->value));
  else
    g_return_val_if_fail (G_VALUE_HOLDS (value, G_VALUE_TYPE (&deserializer->value)), FALSE);

  if (deserializer->error)
    {
      if (error)
        *error = g_error_copy (deserializer->error);
      return FALSE;
    }

  g_value_copy (&deserializer->value, value);
  return TRUE;
}

/*** DESERIALIZERS ***/

static void
string_deserializer_finish (GObject      *source,
                            GAsyncResult *result,
                            gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;
  gssize written;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }
  else if (written == 0)
    {
      /* Never return NULL, we only return that on error */
      g_value_set_string (sit_content_deserializer_get_value (deserializer), "");
    }
  else
    {
      GOutputStream *mem_stream = g_filter_output_stream_get_base_stream (G_FILTER_OUTPUT_STREAM (stream));

      /* write a terminating NULL byte */
      if (g_output_stream_write (mem_stream, "", 1, NULL, &error) < 0 ||
          !g_output_stream_close (mem_stream, NULL, &error))
        {
          sit_content_deserializer_return_error (deserializer, error);
          return;
        }

      g_value_take_string (sit_content_deserializer_get_value (deserializer),
                           g_memory_output_stream_steal_data (G_MEMORY_OUTPUT_STREAM (mem_stream)));
    }
  sit_content_deserializer_return_success (deserializer);
}

static void
string_deserializer (SitContentDeserializer *deserializer)
{
  GOutputStream *output, *filter;
  GCharsetConverter *converter;
  GError *error = NULL;

  converter = g_charset_converter_new ("utf-8",
                                       sit_content_deserializer_get_user_data (deserializer),
                                       &error);
  if (converter == NULL)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }
  g_charset_converter_set_use_fallback (converter, TRUE);

  output = g_memory_output_stream_new_resizable ();
  filter = g_converter_output_stream_new (output, G_CONVERTER (converter));
  g_object_unref (output);
  g_object_unref (converter);

  g_output_stream_splice_async (filter,
                                sit_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE,
                                sit_content_deserializer_get_priority (deserializer),
                                sit_content_deserializer_get_cancellable (deserializer),
                                string_deserializer_finish,
                                deserializer);
  g_object_unref (filter);
}

static void
file_uri_deserializer_finish (GObject      *source,
                              GAsyncResult *result,
                              gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;
  gssize written;
  GValue *value;
  char *str;
  char **uris;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }

  /* write terminating NULL */
  if (g_output_stream_write (stream, "", 1, NULL, &error) < 0 ||
      !g_output_stream_close (stream, NULL, &error))
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }

  str = g_memory_output_stream_steal_data (G_MEMORY_OUTPUT_STREAM (stream));
  uris = g_uri_list_extract_uris (str);
  g_free (str);

  value = sit_content_deserializer_get_value (deserializer);
  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      if (uris[0] != NULL)
        g_value_take_object (value, g_file_new_for_uri (uris[0]));
    }
  else
    {
      GSList *l = NULL;
      gsize i;

      for (i = 0; uris[i] != NULL; i++)
        l = g_slist_prepend (l, g_file_new_for_uri (uris[i]));

      g_value_take_boxed (value, g_slist_reverse (l));
    }
  g_strfreev (uris);

  sit_content_deserializer_return_success (deserializer);
}

static void
file_uri_deserializer (SitContentDeserializer *deserializer)
{
  GOutputStream *output;

  output = g_memory_output_stream_new_resizable ();

  g_output_stream_splice_async (output,
                                sit_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE,
                                sit_content_deserializer_get_priority (deserializer),
                                sit_content_deserializer_get_cancellable (deserializer),
                                file_uri_deserializer_finish,
                                deserializer);
  g_object_unref (output);
}

static void
color_deserializer_finish (GObject      *source,
                           GAsyncResult *result,
                           gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;
  gssize written;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }
  else if (written == 0)
    {
      SitRGBA black = SIT_RGBA ("000");

      /* Never return NULL, we only return that on error */
      g_value_set_boxed (sit_content_deserializer_get_value (deserializer), &black);
    }
  else
    {
      guint16 *data;
      SitRGBA rgba;

      data = (guint16 *)g_memory_output_stream_get_data (G_MEMORY_OUTPUT_STREAM (stream));
      rgba.red = data[0] / 65535.0;
      rgba.green = data[1] / 65535.0;
      rgba.blue = data[2] / 65535.0;
      rgba.alpha = data[3] / 65535.0;

      g_value_set_boxed (sit_content_deserializer_get_value (deserializer), &rgba);
    }
  sit_content_deserializer_return_success (deserializer);
}

static void
color_deserializer (SitContentDeserializer *deserializer)
{
  GOutputStream *output;
  guint16 *data;

  data = g_new0 (guint16, 4);
  output = g_memory_output_stream_new (data, 4 * sizeof (guint16), NULL, g_free);

  g_output_stream_splice_async (output,
                                sit_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET,
                                sit_content_deserializer_get_priority (deserializer),
                                sit_content_deserializer_get_cancellable (deserializer),
                                color_deserializer_finish,
                                deserializer);
  g_object_unref (output);
}

void
sit_content_init_deserializers (void)
{
  static gboolean initialized = FALSE;
  const char *charset;

  if (initialized)
    return;

  initialized = TRUE;

  /* Files */

  sit_content_register_deserializer ("text/uri-list",
                                     SIT_TYPE_FILE_LIST,
                                     file_uri_deserializer,
                                     NULL,
                                     NULL);

  sit_content_register_deserializer ("text/uri-list",
                                     G_TYPE_FILE,
                                     file_uri_deserializer,
                                     NULL,
                                     NULL);

  file_transfer_portal_register ();

  /* Strings */

  sit_content_register_deserializer ("text/plain;charset=utf-8",
                                     G_TYPE_STRING,
                                     string_deserializer,
                                     (gpointer) "utf-8",
                                     NULL);

  if (!g_get_charset (&charset))
    {
      char *mime = g_strdup_printf ("text/plain;charset=%s", charset);

      sit_content_register_deserializer (mime,
                                         G_TYPE_STRING,
                                         string_deserializer,
                                         (gpointer) charset,
                                         g_free);
      g_free (mime);
    }
  sit_content_register_deserializer ("text/plain",
                                     G_TYPE_STRING,
                                     string_deserializer,
                                     (gpointer) "ASCII",
                                     NULL);

  /* Colors */

  sit_content_register_deserializer ("application/x-color",
                                     SIT_TYPE_RGBA,
                                     color_deserializer,
                                     NULL,
                                     NULL);
}
