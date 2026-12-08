/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2017,2020 Benjamin Otte <otte@gnome.org>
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

#include <gobject/gvaluecollector.h>

#include "sitcontentformats.h"
#include "sitcontentserializer.h"
#include <glib/gi18n-lib.h>
#include "sitcontentproviderimpl.h"

#include "sitdisplayprivate.h"

#define SIT_TYPE_CONTENT_PROVIDER_VALUE            (sit_content_provider_value_get_type ())
#define SIT_CONTENT_PROVIDER_VALUE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CONTENT_PROVIDER_VALUE, SitContentProviderValue))
#define SIT_IS_CONTENT_PROVIDER_VALUE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CONTENT_PROVIDER_VALUE))
#define SIT_CONTENT_PROVIDER_VALUE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_PROVIDER_VALUE, SitContentProviderValueClass))
#define SIT_IS_CONTENT_PROVIDER_VALUE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_PROVIDER_VALUE))
#define SIT_CONTENT_PROVIDER_VALUE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_PROVIDER_VALUE, SitContentProviderValueClass))

typedef struct _SitContentProviderValue SitContentProviderValue;
typedef struct _SitContentProviderValueClass SitContentProviderValueClass;

struct _SitContentProviderValue
{
  SitContentProvider parent;

  GValue value;
};

struct _SitContentProviderValueClass
{
  SitContentProviderClass parent_class;
};

GType sit_content_provider_value_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitContentProviderValue, sit_content_provider_value, SIT_TYPE_CONTENT_PROVIDER)

static void
sit_content_provider_value_finalize (GObject *object)
{
  SitContentProviderValue *content = SIT_CONTENT_PROVIDER_VALUE (object);

  g_value_unset (&content->value);

  G_OBJECT_CLASS (sit_content_provider_value_parent_class)->finalize (object);
}

static SitContentFormats *
sit_content_provider_value_ref_formats (SitContentProvider *provider)
{
  SitContentProviderValue *content = SIT_CONTENT_PROVIDER_VALUE (provider);

  return sit_content_formats_new_for_gtype (G_VALUE_TYPE (&content->value));
}

static gboolean
sit_content_provider_value_get_value (SitContentProvider  *provider,
                                      GValue              *value,
                                      GError             **error)
{
  SitContentProviderValue *content = SIT_CONTENT_PROVIDER_VALUE (provider);

  if (G_VALUE_HOLDS (&content->value, G_VALUE_TYPE (value)))
    {
      g_value_copy (&content->value, value);
      return TRUE;
    }

  return SIT_CONTENT_PROVIDER_CLASS (sit_content_provider_value_parent_class)->get_value (provider, value, error);
}

static void
sit_content_provider_value_class_init (SitContentProviderValueClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitContentProviderClass *provider_class = SIT_CONTENT_PROVIDER_CLASS (class);

  object_class->finalize = sit_content_provider_value_finalize;

  provider_class->ref_formats = sit_content_provider_value_ref_formats;
  provider_class->get_value = sit_content_provider_value_get_value;
}

static void
sit_content_provider_value_init (SitContentProviderValue *content)
{
}

/**
 * sit_content_provider_new_for_value:
 * @value: a `GValue`
 *
 * Create a content provider that provides the given @value.
 *
 * Returns: a new `SitContentProvider`
 */
SitContentProvider *
sit_content_provider_new_for_value (const GValue *value)
{
  SitContentProviderValue *content;

  g_return_val_if_fail (G_IS_VALUE (value), NULL);

  content = g_object_new (SIT_TYPE_CONTENT_PROVIDER_VALUE, NULL);
  g_value_init (&content->value, G_VALUE_TYPE (value));
  g_value_copy (value, &content->value);

  return SIT_CONTENT_PROVIDER (content);
}

/**
 * sit_content_provider_new_typed:
 * @type: Type of value to follow
 * @...: value
 *
 * Create a content provider that provides the value of the given
 * @type.
 *
 * The value is provided using G_VALUE_COLLECT(), so the same rules
 * apply as when calling g_object_new() or g_object_set().
 *
 * Returns: a new `SitContentProvider`
 */
SitContentProvider *
sit_content_provider_new_typed (GType type,
                                ...)
{
  SitContentProviderValue *content;
  va_list args;
  char *error;

  content = g_object_new (SIT_TYPE_CONTENT_PROVIDER_VALUE, NULL);

  va_start (args, type);
  G_VALUE_COLLECT_INIT (&content->value, type, args, 0, &error);
  if (error)
    {
      g_warning ("%s: %s", G_STRLOC, error);
      g_free (error);
      /* we purposely leak the value here, it might not be
       * in a sane state if an error condition occurred
       */
    }
  va_end (args);

  return SIT_CONTENT_PROVIDER (content);
}

#define SIT_TYPE_CONTENT_PROVIDER_UNION            (sit_content_provider_union_get_type ())
#define SIT_CONTENT_PROVIDER_UNION(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CONTENT_PROVIDER_UNION, SitContentProviderUnion))
#define SIT_IS_CONTENT_PROVIDER_UNION(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CONTENT_PROVIDER_UNION))
#define SIT_CONTENT_PROVIDER_UNION_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_PROVIDER_UNION, SitContentProviderUnionClass))
#define SIT_IS_CONTENT_PROVIDER_UNION_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_PROVIDER_UNION))
#define SIT_CONTENT_PROVIDER_UNION_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_PROVIDER_UNION, SitContentProviderUnionClass))

typedef struct _SitContentProviderUnion SitContentProviderUnion;
typedef struct _SitContentProviderUnionClass SitContentProviderUnionClass;

struct _SitContentProviderUnion
{
  SitContentProvider parent;

  SitContentProvider **providers;
  gsize n_providers;
};

struct _SitContentProviderUnionClass
{
  SitContentProviderClass parent_class;
};

GType sit_content_provider_union_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitContentProviderUnion, sit_content_provider_union, SIT_TYPE_CONTENT_PROVIDER)

static void
sit_content_provider_union_attach_clipboard (SitContentProvider *provider,
                                             SitClipboard       *clipboard)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  gsize i;

  for (i = 0; i < self->n_providers; i++)
    sit_content_provider_attach_clipboard (self->providers[i], clipboard);
}

static void
sit_content_provider_union_detach_clipboard (SitContentProvider *provider,
                                             SitClipboard       *clipboard)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  gsize i;

  for (i = 0; i < self->n_providers; i++)
    sit_content_provider_detach_clipboard (self->providers[i], clipboard);
}

static SitContentFormats *
sit_content_provider_union_ref_formats (SitContentProvider *provider)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  SitContentFormatsBuilder *builder;
  gsize i;

  builder = sit_content_formats_builder_new ();

  for (i = 0; i < self->n_providers; i++)
    {
      SitContentFormats *formats = sit_content_provider_ref_formats (self->providers[i]);
      sit_content_formats_builder_add_formats (builder, formats);
      sit_content_formats_unref (formats);
    }

  return sit_content_formats_builder_free_to_formats (builder);
}

static SitContentFormats *
sit_content_provider_union_ref_storable_formats (SitContentProvider *provider)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  SitContentFormatsBuilder *builder;
  gsize i;

  builder = sit_content_formats_builder_new ();

  for (i = 0; i < self->n_providers; i++)
    {
      SitContentFormats *formats = sit_content_provider_ref_storable_formats (self->providers[i]);
      sit_content_formats_builder_add_formats (builder, formats);
      sit_content_formats_unref (formats);
    }

  return sit_content_formats_builder_free_to_formats (builder);
}

static void
sit_content_provider_union_write_mime_type_done (GObject      *source_object,
                                                 GAsyncResult *res,
                                                 gpointer      data)
{
  GTask *task = data;
  GError *error = NULL;

  if (!sit_content_provider_write_mime_type_finish (SIT_CONTENT_PROVIDER (source_object), res, &error))
    {
      g_task_return_error (task, error);
    }
  else
    {
      g_task_return_boolean (task, TRUE);
    }

  g_object_unref (task);
}

static void
sit_content_provider_union_write_mime_type_async (SitContentProvider     *provider,
                                                  const char             *mime_type,
                                                  GOutputStream          *stream,
                                                  int                     io_priority,
                                                  GCancellable           *cancellable,
                                                  GAsyncReadyCallback     callback,
                                                  gpointer                user_data)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  GTask *task;
  gsize i;

  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_content_provider_union_write_mime_type_async);

  for (i = 0; i < self->n_providers; i++)
    {
      SitContentFormats *formats = sit_content_provider_ref_formats (self->providers[i]);

      if (sit_content_formats_contain_mime_type (formats, mime_type))
        {
          sit_content_provider_write_mime_type_async (self->providers[i],
                                                      mime_type,
                                                      stream,
                                                      io_priority,
                                                      cancellable,
                                                      sit_content_provider_union_write_mime_type_done,
                                                      task);
          sit_content_formats_unref (formats);
          return;
        }
      sit_content_formats_unref (formats);
    }

  g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                           _("Cannot provide contents as “%s”"), mime_type);
  g_object_unref (task);
}

static gboolean
sit_content_provider_union_write_mime_type_finish (SitContentProvider  *provider,
                                                   GAsyncResult        *result,
                                                   GError             **error)
{
  g_return_val_if_fail (g_task_is_valid (result, provider), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_content_provider_union_write_mime_type_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static gboolean
sit_content_provider_union_get_value (SitContentProvider  *provider,
                                      GValue              *value,
                                      GError             **error)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (provider);
  gsize i;

  for (i = 0; i < self->n_providers; i++)
    {
      GError *provider_error = NULL;

      if (sit_content_provider_get_value (self->providers[i], value, &provider_error))
        return TRUE;

      if (!g_error_matches (provider_error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED))
        {
          g_propagate_error (error, provider_error);
          return FALSE;
        }

      g_clear_error (&provider_error);
    }

  return SIT_CONTENT_PROVIDER_CLASS (sit_content_provider_union_parent_class)->get_value (provider, value, error);
}

static void
sit_content_provider_union_finalize (GObject *object)
{
  SitContentProviderUnion *self = SIT_CONTENT_PROVIDER_UNION (object);
  gsize i;

  for (i = 0; i < self->n_providers; i++)
    {
      g_signal_handlers_disconnect_by_func (self->providers[i], sit_content_provider_content_changed, self);
      g_object_unref (self->providers[i]);
    }

  g_free (self->providers);

  G_OBJECT_CLASS (sit_content_provider_union_parent_class)->finalize (object);
}

static void
sit_content_provider_union_class_init (SitContentProviderUnionClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitContentProviderClass *provider_class = SIT_CONTENT_PROVIDER_CLASS (class);

  object_class->finalize = sit_content_provider_union_finalize;

  provider_class->attach_clipboard = sit_content_provider_union_attach_clipboard;
  provider_class->detach_clipboard = sit_content_provider_union_detach_clipboard;
  provider_class->ref_formats = sit_content_provider_union_ref_formats;
  provider_class->ref_storable_formats = sit_content_provider_union_ref_storable_formats;
  provider_class->write_mime_type_async = sit_content_provider_union_write_mime_type_async;
  provider_class->write_mime_type_finish = sit_content_provider_union_write_mime_type_finish;
  provider_class->get_value = sit_content_provider_union_get_value;
}

static void
sit_content_provider_union_init (SitContentProviderUnion *self)
{
}

/**
 * sit_content_provider_new_union:
 * @providers: (nullable) (array length=n_providers) (transfer full):
 *   The `SitContentProvider`s to present the union of
 * @n_providers: the number of providers
 *
 * Creates a content provider that represents all the given @providers.
 *
 * Whenever data needs to be written, the union provider will try the given
 * @providers in the given order and the first one supporting a format will
 * be chosen to provide it.
 *
 * This allows an easy way to support providing data in different formats.
 * For example, an image may be provided by its file and by the image
 * contents with a call such as
 * ```c
 * sit_content_provider_new_union ((SitContentProvider *[2]) {
 *                                   sit_content_provider_new_typed (G_TYPE_FILE, file),
 *                                   sit_content_provider_new_typed (SIT_TYPE_TEXTURE, texture)
 *                                 }, 2);
 * ```
 *
 * Returns: a new `SitContentProvider`
 */
SitContentProvider *
sit_content_provider_new_union (SitContentProvider **providers,
                                gsize                n_providers)
{
  SitContentProviderUnion *result;
  gsize i;

  g_return_val_if_fail (providers != NULL || n_providers == 0, NULL);

  result = g_object_new (SIT_TYPE_CONTENT_PROVIDER_UNION, NULL);

  result->n_providers = n_providers;
  result->providers = g_memdup2 (providers, sizeof (SitContentProvider *) * n_providers);

  for (i = 0; i < n_providers; i++)
    {
      g_signal_connect_swapped (result->providers[i],
                                "content-changed",
                                G_CALLBACK (sit_content_provider_content_changed),
                                result);
    }

  return SIT_CONTENT_PROVIDER (result);
}

#define SIT_TYPE_CONTENT_PROVIDER_BYTES            (sit_content_provider_bytes_get_type ())
#define SIT_CONTENT_PROVIDER_BYTES(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CONTENT_PROVIDER_BYTES, SitContentProviderBytes))
#define SIT_IS_CONTENT_PROVIDER_BYTES(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CONTENT_PROVIDER_BYTES))
#define SIT_CONTENT_PROVIDER_BYTES_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CONTENT_PROVIDER_BYTES, SitContentProviderBytesClass))
#define SIT_IS_CONTENT_PROVIDER_BYTES_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CONTENT_PROVIDER_BYTES))
#define SIT_CONTENT_PROVIDER_BYTES_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CONTENT_PROVIDER_BYTES, SitContentProviderBytesClass))

typedef struct _SitContentProviderBytes SitContentProviderBytes;
typedef struct _SitContentProviderBytesClass SitContentProviderBytesClass;

struct _SitContentProviderBytes
{
  SitContentProvider parent;

  /* interned */const char *mime_type;
  GBytes *bytes;
};

struct _SitContentProviderBytesClass
{
  SitContentProviderClass parent_class;
};

GType sit_content_provider_bytes_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitContentProviderBytes, sit_content_provider_bytes, SIT_TYPE_CONTENT_PROVIDER)

static void
sit_content_provider_bytes_finalize (GObject *object)
{
  SitContentProviderBytes *content = SIT_CONTENT_PROVIDER_BYTES (object);

  g_bytes_unref (content->bytes);

  G_OBJECT_CLASS (sit_content_provider_bytes_parent_class)->finalize (object);
}

static SitContentFormats *
sit_content_provider_bytes_ref_formats (SitContentProvider *provider)
{
  SitContentProviderBytes *content = SIT_CONTENT_PROVIDER_BYTES (provider);
  SitContentFormatsBuilder *builder;

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_mime_type (builder, content->mime_type);
  return sit_content_formats_builder_free_to_formats (builder);
}

static void
sit_content_provider_bytes_write_mime_type_done (GObject      *stream,
                                                 GAsyncResult *result,
                                                 gpointer      task)
{
  GError *error = NULL;

  if (!g_output_stream_write_all_finish (G_OUTPUT_STREAM (stream),
                                         result,
                                         NULL,
                                         &error))
    {
      g_task_return_error (task, error);
    }
  else
    {
      g_task_return_boolean (task, TRUE);
    }

  g_object_unref (task);
}

static void
sit_content_provider_bytes_write_mime_type_async (SitContentProvider     *provider,
                                                  const char             *mime_type,
                                                  GOutputStream          *stream,
                                                  int                     io_priority,
                                                  GCancellable           *cancellable,
                                                  GAsyncReadyCallback     callback,
                                                  gpointer                user_data)
{
  SitContentProviderBytes *content = SIT_CONTENT_PROVIDER_BYTES (provider);
  GTask *task;

  task = g_task_new (content, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_content_provider_bytes_write_mime_type_async);

  if (mime_type != content->mime_type)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                               _("Cannot provide contents as “%s”"), mime_type);
      g_object_unref (task);
      return;
    }

  g_output_stream_write_all_async (stream,
                                   g_bytes_get_data (content->bytes, NULL),
                                   g_bytes_get_size (content->bytes),
                                   io_priority,
                                   cancellable,
                                   sit_content_provider_bytes_write_mime_type_done,
                                   task);
}

static gboolean
sit_content_provider_bytes_write_mime_type_finish (SitContentProvider *provider,
                                                   GAsyncResult       *result,
                                                   GError            **error)
{
  g_return_val_if_fail (g_task_is_valid (result, provider), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_content_provider_bytes_write_mime_type_async, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
sit_content_provider_bytes_class_init (SitContentProviderBytesClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitContentProviderClass *provider_class = SIT_CONTENT_PROVIDER_CLASS (class);

  object_class->finalize = sit_content_provider_bytes_finalize;

  provider_class->ref_formats = sit_content_provider_bytes_ref_formats;
  provider_class->write_mime_type_async = sit_content_provider_bytes_write_mime_type_async;
  provider_class->write_mime_type_finish = sit_content_provider_bytes_write_mime_type_finish;
}

static void
sit_content_provider_bytes_init (SitContentProviderBytes *content)
{
}

/**
 * sit_content_provider_new_for_bytes:
 * @mime_type: the mime type
 * @bytes: (transfer none): a `GBytes` with the data for @mime_type
 *
 * Create a content provider that provides the given @bytes as data for
 * the given @mime_type.
 *
 * Returns: a new `SitContentProvider`
 */
SitContentProvider *
sit_content_provider_new_for_bytes (const char *mime_type,
                                    GBytes     *bytes)
{
  SitContentProviderBytes *content;

  g_return_val_if_fail (mime_type != NULL, NULL);
  g_return_val_if_fail (bytes != NULL, NULL);

  content = g_object_new (SIT_TYPE_CONTENT_PROVIDER_BYTES, NULL);
  content->mime_type = g_intern_string (mime_type);
  content->bytes = g_bytes_ref (bytes);

  return SIT_CONTENT_PROVIDER (content);
}

