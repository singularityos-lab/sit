/* GTK - The GIMP Toolkit
 * sittextbuffer.c Copyright (C) 2000 Red Hat, Inc.
 *                 Copyright (C) 2004 Nokia Corporation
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"
#include <string.h>
#include <stdarg.h>

#include "sitmarshalers.h"
#include "sittextbuffer.h"
#include "sittexthistoryprivate.h"
#include "sitextras.h"
#include "sittextbufferprivate.h"
#include "sittextbtreeprivate.h"
#include "sittextiterprivate.h"
#include "sittexttagprivate.h"
#include "sittexttagtableprivate.h"
#include "sitpangoprivate.h"
#include "sitprivate.h"

#define DEFAULT_MAX_UNDO 200

/**
 * SitTextBuffer:
 *
 * Stores text and attributes for display in a `SitTextView`.
 *
 * You may wish to begin by reading the
 * [text widget conceptual overview](section-text-widget.html),
 * which gives an overview of all the objects and data types
 * related to the text widget and how they work together.
 *
 * SitTextBuffer can support undoing changes to the buffer
 * content, see [method@Sit.TextBuffer.set_enable_undo].
 */

typedef struct _SitTextLogAttrCache SitTextLogAttrCache;

struct _SitTextBufferPrivate
{
  SitTextTagTable *tag_table;
  SitTextBTree *btree;

  GSList *selection_clipboards;
  GdkContentProvider *selection_content;

  SitTextLogAttrCache *log_attr_cache;

  SitTextHistory *history;

  GArray *commit_funcs;
  guint last_commit_handler;

  guint user_action_count;

  /* Whether the buffer has been modified since last save */
  guint modified : 1;
  guint has_selection : 1;
  guint can_undo : 1;
  guint can_redo : 1;
  guint in_commit_notify : 1;
};

typedef struct _ClipboardRequest ClipboardRequest;

struct _ClipboardRequest
{
  SitTextBuffer *buffer;
  guint interactive : 1;
  guint default_editable : 1;
  guint replace_selection : 1;
};

typedef struct _CommitFunc
{
  SitTextBufferCommitNotify callback;
  gpointer user_data;
  GDestroyNotify user_data_destroy;
  SitTextBufferNotifyFlags flags;
  guint handler_id;
} CommitFunc;

enum {
  INSERT_TEXT,
  INSERT_PAINTABLE,
  INSERT_CHILD_ANCHOR,
  DELETE_RANGE,
  CHANGED,
  MODIFIED_CHANGED,
  MARK_SET,
  MARK_DELETED,
  APPLY_TAG,
  REMOVE_TAG,
  BEGIN_USER_ACTION,
  END_USER_ACTION,
  PASTE_DONE,
  UNDO,
  REDO,
  LAST_SIGNAL
};

enum {
  PROP_0,

  /* Construct */
  PROP_TAG_TABLE,

  /* Normal */
  PROP_TEXT,
  PROP_HAS_SELECTION,
  PROP_CURSOR_POSITION,
  PROP_CAN_UNDO,
  PROP_CAN_REDO,
  PROP_ENABLE_UNDO,
  LAST_PROP
};

static void sit_text_buffer_finalize   (GObject            *object);

static void sit_text_buffer_real_insert_text           (SitTextBuffer     *buffer,
                                                        SitTextIter       *iter,
                                                        const char        *text,
                                                        int                len);
static void sit_text_buffer_real_insert_paintable      (SitTextBuffer     *buffer,
                                                        SitTextIter       *iter,
                                                        GdkPaintable      *paintable);
static void sit_text_buffer_real_insert_anchor         (SitTextBuffer     *buffer,
                                                        SitTextIter       *iter,
                                                        SitTextChildAnchor *anchor);
static void sit_text_buffer_real_delete_range          (SitTextBuffer     *buffer,
                                                        SitTextIter       *start,
                                                        SitTextIter       *end);
static void sit_text_buffer_real_apply_tag             (SitTextBuffer     *buffer,
                                                        SitTextTag        *tag,
                                                        const SitTextIter *start_char,
                                                        const SitTextIter *end_char);
static void sit_text_buffer_real_remove_tag            (SitTextBuffer     *buffer,
                                                        SitTextTag        *tag,
                                                        const SitTextIter *start_char,
                                                        const SitTextIter *end_char);
static void sit_text_buffer_real_changed               (SitTextBuffer     *buffer);
static void sit_text_buffer_real_mark_set              (SitTextBuffer     *buffer,
                                                        const SitTextIter *iter,
                                                        SitTextMark       *mark);
static void sit_text_buffer_real_undo                  (SitTextBuffer     *buffer);
static void sit_text_buffer_real_redo                  (SitTextBuffer     *buffer);
static void sit_text_buffer_commit_notify              (SitTextBuffer     *buffer,
                                                        SitTextBufferNotifyFlags flags,
                                                        guint              position,
                                                        guint              length);

static SitTextBTree* get_btree (SitTextBuffer *buffer);
static void          free_log_attr_cache (SitTextLogAttrCache *cache);

static void remove_all_selection_clipboards       (SitTextBuffer *buffer);
static void update_selection_clipboards           (SitTextBuffer *buffer);

static void sit_text_buffer_set_property (GObject         *object,
				          guint            prop_id,
				          const GValue    *value,
				          GParamSpec      *pspec);
static void sit_text_buffer_get_property (GObject         *object,
				          guint            prop_id,
				          GValue          *value,
				          GParamSpec      *pspec);

static void sit_text_buffer_history_change_state (gpointer     funcs_data,
                                                  gboolean     is_modified,
                                                  gboolean     can_undo,
                                                  gboolean     can_redo);
static void sit_text_buffer_history_insert       (gpointer     funcs_data,
                                                  guint        begin,
                                                  guint        end,
                                                  const char  *text,
                                                  guint        len);
static void sit_text_buffer_history_delete       (gpointer     funcs_data,
                                                  guint        begin,
                                                  guint        end,
                                                  const char  *expected_text,
                                                  guint        len);
static void sit_text_buffer_history_select       (gpointer     funcs_data,
                                                  int          selection_insert,
                                                  int          selection_bound);

static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *text_buffer_props[LAST_PROP];

G_DEFINE_TYPE_WITH_PRIVATE (SitTextBuffer, sit_text_buffer, G_TYPE_OBJECT)

#define SIT_TYPE_TEXT_BUFFER_CONTENT            (sit_text_buffer_content_get_type ())
#define SIT_TEXT_BUFFER_CONTENT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_BUFFER_CONTENT, SitTextBufferContent))
#define SIT_IS_TEXT_BUFFER_CONTENT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_BUFFER_CONTENT))
#define SIT_TEXT_BUFFER_CONTENT_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_BUFFER_CONTENT, SitTextBufferContentClass))
#define SIT_IS_TEXT_BUFFER_CONTENT_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_BUFFER_CONTENT))
#define SIT_TEXT_BUFFER_CONTENT_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_BUFFER_CONTENT, SitTextBufferContentClass))

typedef struct _SitTextBufferContent SitTextBufferContent;
typedef struct _SitTextBufferContentClass SitTextBufferContentClass;

struct _SitTextBufferContent
{
  GdkContentProvider parent;

  SitTextBuffer *text_buffer;
};

struct _SitTextBufferContentClass
{
  GdkContentProviderClass parent_class;
};

GType sit_text_buffer_content_get_type (void) G_GNUC_CONST;

G_DEFINE_TYPE (SitTextBufferContent, sit_text_buffer_content, GDK_TYPE_CONTENT_PROVIDER)

static SitTextHistoryFuncs history_funcs = {
  sit_text_buffer_history_change_state,
  sit_text_buffer_history_insert,
  sit_text_buffer_history_delete,
  sit_text_buffer_history_select,
};

static GdkContentFormats *
sit_text_buffer_content_ref_formats (GdkContentProvider *provider)
{
  SitTextBufferContent *content = SIT_TEXT_BUFFER_CONTENT (provider);

  if (content->text_buffer)
    return gdk_content_formats_new_for_gtype (SIT_TYPE_TEXT_BUFFER);
  else
    return gdk_content_formats_new (NULL, 0);
}

static gboolean
sit_text_buffer_content_get_value (GdkContentProvider  *provider,
                                   GValue              *value,
                                   GError             **error)
{
  SitTextBufferContent *content = SIT_TEXT_BUFFER_CONTENT (provider);

  if (G_VALUE_HOLDS (value, SIT_TYPE_TEXT_BUFFER) &&
      content->text_buffer != NULL)
    {
      g_value_set_object (value, content->text_buffer);
      return TRUE;
    }

  return GDK_CONTENT_PROVIDER_CLASS (sit_text_buffer_content_parent_class)->get_value (provider, value, error);
}

static void
sit_text_buffer_content_detach (GdkContentProvider *provider,
                                GdkClipboard       *clipboard)
{
  SitTextBufferContent *content = SIT_TEXT_BUFFER_CONTENT (provider);
  SitTextIter insert;
  SitTextIter selection_bound;

  if (content->text_buffer == NULL)
    return;

  /* Move selection_bound to the insertion point */
  sit_text_buffer_get_iter_at_mark (content->text_buffer, &insert,
                                    sit_text_buffer_get_insert (content->text_buffer));
  sit_text_buffer_get_iter_at_mark (content->text_buffer, &selection_bound,
                                    sit_text_buffer_get_selection_bound (content->text_buffer));

  if (!sit_text_iter_equal (&insert, &selection_bound))
    sit_text_buffer_move_mark (content->text_buffer,
                               sit_text_buffer_get_selection_bound (content->text_buffer),
                               &insert);
}

static void
sit_text_buffer_content_class_init (SitTextBufferContentClass *class)
{
  GdkContentProviderClass *provider_class = GDK_CONTENT_PROVIDER_CLASS (class);

  provider_class->ref_formats = sit_text_buffer_content_ref_formats;
  provider_class->get_value = sit_text_buffer_content_get_value;
  provider_class->detach_clipboard = sit_text_buffer_content_detach;
}

static void
sit_text_buffer_content_init (SitTextBufferContent *content)
{
}

static GdkContentProvider *
sit_text_buffer_content_new (SitTextBuffer *buffer)
{
  SitTextBufferContent *content;

  content = g_object_new (SIT_TYPE_TEXT_BUFFER_CONTENT, NULL);
  content->text_buffer = g_object_ref (buffer);

  return GDK_CONTENT_PROVIDER (content);
}

static void
sit_text_buffer_deserialize_text_plain_finish (GObject      *source,
                                               GAsyncResult *result,
                                               gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  SitTextBuffer *buffer;
  SitTextIter start, end;
  GError *error = NULL;
  gssize written;
  gsize size;
  char *data;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      gdk_content_deserializer_return_error (deserializer, error);
      return;
    }

  size = g_memory_output_stream_get_size (G_MEMORY_OUTPUT_STREAM (
                               g_filter_output_stream_get_base_stream (G_FILTER_OUTPUT_STREAM (stream))));
  data = g_memory_output_stream_steal_data (G_MEMORY_OUTPUT_STREAM (
                               g_filter_output_stream_get_base_stream (G_FILTER_OUTPUT_STREAM (stream))));

  if (data)
    {
      if (memchr (data, '\0', size))
        size = -1;
      buffer = g_value_get_object (gdk_content_deserializer_get_value (deserializer));
      sit_text_buffer_get_end_iter (buffer, &end);
      sit_text_buffer_insert (buffer, &end, data, size);
      sit_text_buffer_get_bounds (buffer, &start, &end);
      sit_text_buffer_select_range (buffer, &start, &end);

      g_free (data);
    }

  gdk_content_deserializer_return_success (deserializer);
}

static void
sit_text_buffer_deserialize_text_plain (GdkContentDeserializer *deserializer)
{
  GOutputStream *output, *filter;
  GCharsetConverter *converter;
  SitTextBuffer *buffer;
  GError *error = NULL;

  buffer = sit_text_buffer_new (NULL);
  g_value_set_object (gdk_content_deserializer_get_value (deserializer),
                      buffer);

  /* validates the stream */
  converter = g_charset_converter_new ("utf-8",
                                       gdk_content_deserializer_get_user_data (deserializer),
                                       &error);
  if (converter == NULL)
    {
      gdk_content_deserializer_return_error (deserializer, error);
      return;
    }
  g_charset_converter_set_use_fallback (converter, TRUE);

  output = g_memory_output_stream_new_resizable ();
  filter = g_converter_output_stream_new (output, G_CONVERTER (converter));
  g_object_unref (output);
  g_object_unref (converter);

  g_output_stream_splice_async (filter,
                                gdk_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET,
                                gdk_content_deserializer_get_priority (deserializer),
                                gdk_content_deserializer_get_cancellable (deserializer),
                                sit_text_buffer_deserialize_text_plain_finish,
                                deserializer);
  g_object_unref (filter);
}

static void
sit_text_buffer_serialize_text_plain_finish (GObject      *source,
                                             GAsyncResult *result,
                                             gpointer      serializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;

  if (!g_output_stream_write_all_finish (stream, result, NULL, &error))
    gdk_content_serializer_return_error (serializer, error);
  else
    gdk_content_serializer_return_success (serializer);
}

static void
sit_text_buffer_serialize_text_plain (GdkContentSerializer *serializer)
{
  SitTextBuffer *buffer;
  SitTextIter start, end;
  char *str;
  GOutputStream *filter;
  GCharsetConverter *converter;
  GError *error = NULL;

  converter = g_charset_converter_new (gdk_content_serializer_get_user_data (serializer),
                                       "utf-8",
                                       &error);
  if (converter == NULL)
    {
      gdk_content_serializer_return_error (serializer, error);
      return;
    }
  g_charset_converter_set_use_fallback (converter, TRUE);

  filter = g_converter_output_stream_new (gdk_content_serializer_get_output_stream (serializer),
                                          G_CONVERTER (converter));
  g_object_unref (converter);

  buffer = g_value_get_object (gdk_content_serializer_get_value (serializer));

  if (sit_text_buffer_get_selection_bounds (buffer, &start, &end))
    {
      str = sit_text_iter_get_visible_text (&start, &end);
    }
  else
    {
      str = g_strdup ("");
    }
  gdk_content_serializer_set_task_data (serializer, str, g_free);

  g_output_stream_write_all_async (filter,
                                   str,
                                   strlen (str),
                                   gdk_content_serializer_get_priority (serializer),
                                   gdk_content_serializer_get_cancellable (serializer),
                                   sit_text_buffer_serialize_text_plain_finish,
                                   serializer);
  g_object_unref (filter);
}

static void
sit_text_buffer_register_serializers (void)
{
  const char *charset;

  gdk_content_register_deserializer ("text/plain;charset=utf-8",
                                     SIT_TYPE_TEXT_BUFFER,
                                     sit_text_buffer_deserialize_text_plain,
                                     (gpointer) "utf-8",
                                     NULL);
  gdk_content_register_serializer (SIT_TYPE_TEXT_BUFFER,
                                   "text/plain;charset=utf-8",
                                   sit_text_buffer_serialize_text_plain,
                                   (gpointer) "utf-8",
                                   NULL);
  gdk_content_register_deserializer ("text/plain",
                                     SIT_TYPE_TEXT_BUFFER,
                                     sit_text_buffer_deserialize_text_plain,
                                     (gpointer) "ASCII",
                                     NULL);
  gdk_content_register_serializer (SIT_TYPE_TEXT_BUFFER,
                                   "text/plain",
                                   sit_text_buffer_serialize_text_plain,
                                   (gpointer) "ASCII",
                                   NULL);
  if (!g_get_charset (&charset))
    {
      char *mime = g_strdup_printf ("text/plain;charset=%s", charset);
      gdk_content_register_serializer (SIT_TYPE_TEXT_BUFFER,
                                       mime,
                                       sit_text_buffer_serialize_text_plain,
                                       (gpointer) charset,
                                       NULL);
      gdk_content_register_deserializer (mime,
                                         SIT_TYPE_TEXT_BUFFER,
                                         sit_text_buffer_deserialize_text_plain,
                                         (gpointer) charset,
                                         NULL);
      g_free (mime);
    }

}

static void
sit_text_buffer_class_init (SitTextBufferClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_text_buffer_finalize;
  object_class->set_property = sit_text_buffer_set_property;
  object_class->get_property = sit_text_buffer_get_property;

  klass->insert_text = sit_text_buffer_real_insert_text;
  klass->insert_paintable = sit_text_buffer_real_insert_paintable;
  klass->insert_child_anchor = sit_text_buffer_real_insert_anchor;
  klass->delete_range = sit_text_buffer_real_delete_range;
  klass->apply_tag = sit_text_buffer_real_apply_tag;
  klass->remove_tag = sit_text_buffer_real_remove_tag;
  klass->changed = sit_text_buffer_real_changed;
  klass->mark_set = sit_text_buffer_real_mark_set;
  klass->undo = sit_text_buffer_real_undo;
  klass->redo = sit_text_buffer_real_redo;

  /* Construct */
  /**
   * SitTextBuffer:tag-table:
   *
   * The SitTextTagTable for the buffer.
   */
  text_buffer_props[PROP_TAG_TABLE] =
      g_param_spec_object ("tag-table", NULL, NULL,
                           SIT_TYPE_TEXT_TAG_TABLE,
                           SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY);

  /* Normal properties */

  /**
   * SitTextBuffer:text:
   *
   * The text content of the buffer.
   *
   * Without child widgets and images,
   * see [method@Sit.TextBuffer.get_text] for more information.
   */
  text_buffer_props[PROP_TEXT] =
      g_param_spec_string ("text", NULL, NULL,
                           "",
                           SIT_PARAM_READWRITE);

  /**
   * SitTextBuffer:has-selection:
   *
   * Whether the buffer has some text currently selected.
   */
  text_buffer_props[PROP_HAS_SELECTION] =
      g_param_spec_boolean ("has-selection", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE);

  /**
   * SitTextBuffer:can-undo:
   *
   * Denotes that the buffer can undo the last applied action.
   */
  text_buffer_props[PROP_CAN_UNDO] =
    g_param_spec_boolean ("can-undo", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READABLE);

  /**
   * SitTextBuffer:can-redo:
   *
   * Denotes that the buffer can reapply the last undone action.
   */
  text_buffer_props[PROP_CAN_REDO] =
    g_param_spec_boolean ("can-redo", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READABLE);

  /**
   * SitTextBuffer:enable-undo:
   *
   * Denotes if support for undoing and redoing changes to the buffer is allowed.
   */
  text_buffer_props[PROP_ENABLE_UNDO] =
    g_param_spec_boolean ("enable-undo", NULL, NULL,
                          TRUE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitTextBuffer:cursor-position:
   *
   * The position of the insert mark.
   *
   * This is an offset from the beginning of the buffer.
   * It is useful for getting notified when the cursor moves.
   */
  text_buffer_props[PROP_CURSOR_POSITION] =
      g_param_spec_int ("cursor-position", NULL, NULL,
			0, G_MAXINT,
                        0,
                        SIT_PARAM_READABLE);

  g_object_class_install_properties (object_class, LAST_PROP, text_buffer_props);

  /**
   * SitTextBuffer::insert-text:
   * @textbuffer: the object which received the signal
   * @location: position to insert @text in @textbuffer
   * @text: the UTF-8 text to be inserted
   * @len: length of the inserted text in bytes
   *
   * Emitted to insert text in a `SitTextBuffer`.
   *
   * Insertion actually occurs in the default handler.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @location iter (or has to
   * revalidate it). The default signal handler revalidates
   * it to point to the end of the inserted text.
   *
   * See also: [method@Sit.TextBuffer.insert],
   * [method@Sit.TextBuffer.insert_range].
   */
  signals[INSERT_TEXT] =
    g_signal_new (I_("insert-text"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, insert_text),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_STRING_INT,
                  G_TYPE_NONE,
                  3,
                  SIT_TYPE_TEXT_ITER | G_SIGNAL_TYPE_STATIC_SCOPE,
                  G_TYPE_STRING | G_SIGNAL_TYPE_STATIC_SCOPE,
                  G_TYPE_INT);
  g_signal_set_va_marshaller (signals[INSERT_TEXT], G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_STRING_INTv);

  /**
   * SitTextBuffer::insert-paintable:
   * @textbuffer: the object which received the signal
   * @location: position to insert @paintable in @textbuffer
   * @paintable: the `GdkPaintable` to be inserted
   *
   * Emitted to insert a `GdkPaintable` in a `SitTextBuffer`.
   *
   * Insertion actually occurs in the default handler.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @location iter (or has to
   * revalidate it). The default signal handler revalidates
   * it to be placed after the inserted @paintable.
   *
   * See also: [method@Sit.TextBuffer.insert_paintable].
   */
  signals[INSERT_PAINTABLE] =
    g_signal_new (I_("insert-paintable"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, insert_paintable),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_OBJECT,
                  G_TYPE_NONE,
                  2,
                  SIT_TYPE_TEXT_ITER | G_SIGNAL_TYPE_STATIC_SCOPE,
                  GDK_TYPE_PAINTABLE);
  g_signal_set_va_marshaller (signals[INSERT_PAINTABLE],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_OBJECTv);


  /**
   * SitTextBuffer::insert-child-anchor:
   * @textbuffer: the object which received the signal
   * @location: position to insert @anchor in @textbuffer
   * @anchor: the `SitTextChildAnchor` to be inserted
   *
   * Emitted to insert a `SitTextChildAnchor` in a `SitTextBuffer`.
   *
   * Insertion actually occurs in the default handler.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @location iter (or has to
   * revalidate it). The default signal handler revalidates
   * it to be placed after the inserted @anchor.
   *
   * See also: [method@Sit.TextBuffer.insert_child_anchor].
   */
  signals[INSERT_CHILD_ANCHOR] =
    g_signal_new (I_("insert-child-anchor"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, insert_child_anchor),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_OBJECT,
                  G_TYPE_NONE,
                  2,
                  SIT_TYPE_TEXT_ITER | G_SIGNAL_TYPE_STATIC_SCOPE,
                  SIT_TYPE_TEXT_CHILD_ANCHOR);
  g_signal_set_va_marshaller (signals[INSERT_CHILD_ANCHOR],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_OBJECTv);

  /**
   * SitTextBuffer::delete-range:
   * @textbuffer: the object which received the signal
   * @start: the start of the range to be deleted
   * @end: the end of the range to be deleted
   *
   * Emitted to delete a range from a `SitTextBuffer`.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @start and @end iters (or has
   * to revalidate them). The default signal handler revalidates
   * the @start and @end iters to both point to the location
   * where text was deleted. Handlers which run after the default
   * handler (see g_signal_connect_after()) do not have access to
   * the deleted text.
   *
   * See also: [method@Sit.TextBuffer.delete].
   */
  signals[DELETE_RANGE] =
    g_signal_new (I_("delete-range"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, delete_range),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_BOXED,
                  G_TYPE_NONE,
                  2,
                  SIT_TYPE_TEXT_ITER | G_SIGNAL_TYPE_STATIC_SCOPE,
                  SIT_TYPE_TEXT_ITER | G_SIGNAL_TYPE_STATIC_SCOPE);
  g_signal_set_va_marshaller (signals[DELETE_RANGE],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_BOXEDv);

  /**
   * SitTextBuffer::changed:
   * @textbuffer: the object which received the signal
   *
   * Emitted when the content of a `SitTextBuffer` has changed.
   */
  signals[CHANGED] =
    g_signal_new (I_("changed"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitTextBuffer::modified-changed:
   * @textbuffer: the object which received the signal
   *
   * Emitted when the modified bit of a `SitTextBuffer` flips.
   *
   * See also: [method@Sit.TextBuffer.set_modified].
   */
  signals[MODIFIED_CHANGED] =
    g_signal_new (I_("modified-changed"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, modified_changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitTextBuffer::mark-set:
   * @textbuffer: the object which received the signal
   * @location: The location of @mark in @textbuffer
   * @mark: The mark that is set
   *
   * Emitted as notification after a `SitTextMark` is set.
   *
   * See also:
   * [method@Sit.TextBuffer.create_mark],
   * [method@Sit.TextBuffer.move_mark].
   */
  signals[MARK_SET] =
    g_signal_new (I_("mark-set"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, mark_set),
                  NULL, NULL,
                  _sit_marshal_VOID__BOXED_OBJECT,
                  G_TYPE_NONE,
                  2,
                  SIT_TYPE_TEXT_ITER,
                  SIT_TYPE_TEXT_MARK);
  g_signal_set_va_marshaller (signals[MARK_SET],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__BOXED_OBJECTv);

  /**
   * SitTextBuffer::mark-deleted:
   * @textbuffer: the object which received the signal
   * @mark: The mark that was deleted
   *
   * Emitted as notification after a `SitTextMark` is deleted.
   *
   * See also: [method@Sit.TextBuffer.delete_mark].
   */
  signals[MARK_DELETED] =
    g_signal_new (I_("mark-deleted"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, mark_deleted),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_TEXT_MARK);

   /**
   * SitTextBuffer::apply-tag:
   * @textbuffer: the object which received the signal
   * @tag: the applied tag
   * @start: the start of the range the tag is applied to
   * @end: the end of the range the tag is applied to
   *
   * Emitted to apply a tag to a range of text in a `SitTextBuffer`.
   *
   * Applying actually occurs in the default handler.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @start and @end iters (or has to
   * revalidate them).
   *
   * See also:
   * [method@Sit.TextBuffer.apply_tag],
   * [method@Sit.TextBuffer.insert_with_tags],
   * [method@Sit.TextBuffer.insert_range].
   */
  signals[APPLY_TAG] =
    g_signal_new (I_("apply-tag"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, apply_tag),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_BOXED_BOXED,
                  G_TYPE_NONE,
                  3,
                  SIT_TYPE_TEXT_TAG,
                  SIT_TYPE_TEXT_ITER,
                  SIT_TYPE_TEXT_ITER);
  g_signal_set_va_marshaller (signals[APPLY_TAG],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__OBJECT_BOXED_BOXEDv);

   /**
   * SitTextBuffer::remove-tag:
   * @textbuffer: the object which received the signal
   * @tag: the tag to be removed
   * @start: the start of the range the tag is removed from
   * @end: the end of the range the tag is removed from
   *
   * Emitted to remove all occurrences of @tag from a range
   * of text in a `SitTextBuffer`.
   *
   * Removal actually occurs in the default handler.
   *
   * Note that if your handler runs before the default handler
   * it must not invalidate the @start and @end iters (or has
   * to revalidate them).
   *
   * See also: [method@Sit.TextBuffer.remove_tag].
   */
  signals[REMOVE_TAG] =
    g_signal_new (I_("remove-tag"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, remove_tag),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_BOXED_BOXED,
                  G_TYPE_NONE,
                  3,
                  SIT_TYPE_TEXT_TAG,
                  SIT_TYPE_TEXT_ITER,
                  SIT_TYPE_TEXT_ITER);
  g_signal_set_va_marshaller (signals[REMOVE_TAG],
                              G_TYPE_FROM_CLASS (klass),
                              _sit_marshal_VOID__OBJECT_BOXED_BOXEDv);

   /**
   * SitTextBuffer::begin-user-action:
   * @textbuffer: the object which received the signal
   *
   * Emitted at the beginning of a single user-visible
   * operation on a `SitTextBuffer`.
   *
   * See also:
   * [method@Sit.TextBuffer.begin_user_action],
   * [method@Sit.TextBuffer.insert_interactive],
   * [method@Sit.TextBuffer.insert_range_interactive],
   * [method@Sit.TextBuffer.delete_interactive],
   * [method@Sit.TextBuffer.backspace],
   * [method@Sit.TextBuffer.delete_selection].
   */
  signals[BEGIN_USER_ACTION] =
    g_signal_new (I_("begin-user-action"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, begin_user_action),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

   /**
   * SitTextBuffer::end-user-action:
   * @textbuffer: the object which received the signal
   *
   * Emitted at the end of a single user-visible
   * operation on the `SitTextBuffer`.
   *
   * See also:
   * [method@Sit.TextBuffer.end_user_action],
   * [method@Sit.TextBuffer.insert_interactive],
   * [method@Sit.TextBuffer.insert_range_interactive],
   * [method@Sit.TextBuffer.delete_interactive],
   * [method@Sit.TextBuffer.backspace],
   * [method@Sit.TextBuffer.delete_selection],
   * [method@Sit.TextBuffer.backspace].
   */
  signals[END_USER_ACTION] =
    g_signal_new (I_("end-user-action"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, end_user_action),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

   /**
   * SitTextBuffer::paste-done:
   * @textbuffer: the object which received the signal
   * @clipboard: the `GdkClipboard` pasted from
   *
   * Emitted after paste operation has been completed.
   *
   * This is useful to properly scroll the view to the end
   * of the pasted text. See [method@Sit.TextBuffer.paste_clipboard]
   * for more details.
   */
  signals[PASTE_DONE] =
    g_signal_new (I_("paste-done"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, paste_done),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  GDK_TYPE_CLIPBOARD);

  /**
   * SitTextBuffer::redo:
   * @buffer: a `SitTextBuffer`
   *
   * Emitted when a request has been made to redo the
   * previously undone operation.
   */
  signals[REDO] =
    g_signal_new (I_("redo"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, redo),
                  NULL, NULL, NULL, G_TYPE_NONE, 0);

  /**
   * SitTextBuffer::undo:
   * @buffer: a `SitTextBuffer`
   *
   * Emitted when a request has been made to undo the
   * previous operation or set of operations that have
   * been grouped together.
   */
  signals[UNDO] =
    g_signal_new (I_("undo"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitTextBufferClass, undo),
                  NULL, NULL, NULL, G_TYPE_NONE, 0);

  sit_text_buffer_register_serializers ();
}

static void
sit_text_buffer_init (SitTextBuffer *buffer)
{
  buffer->priv = sit_text_buffer_get_instance_private (buffer);
  buffer->priv->tag_table = NULL;
  buffer->priv->history = sit_text_history_new (&history_funcs, buffer);

  sit_text_history_set_max_undo_levels (buffer->priv->history, DEFAULT_MAX_UNDO);
}

static void
set_table (SitTextBuffer *buffer, SitTextTagTable *table)
{
  SitTextBufferPrivate *priv = buffer->priv;

  g_return_if_fail (priv->tag_table == NULL);

  if (table)
    {
      priv->tag_table = table;
      g_object_ref (priv->tag_table);
      _sit_text_tag_table_add_buffer (table, buffer);
    }
}

static SitTextTagTable*
get_table (SitTextBuffer *buffer)
{
  SitTextBufferPrivate *priv = buffer->priv;

  if (priv->tag_table == NULL)
    {
      priv->tag_table = sit_text_tag_table_new ();
      _sit_text_tag_table_add_buffer (priv->tag_table, buffer);
    }

  return priv->tag_table;
}

static void
sit_text_buffer_set_property (GObject         *object,
                              guint            prop_id,
                              const GValue    *value,
                              GParamSpec      *pspec)
{
  SitTextBuffer *text_buffer;

  text_buffer = SIT_TEXT_BUFFER (object);

  switch (prop_id)
    {
    case PROP_ENABLE_UNDO:
      sit_text_buffer_set_enable_undo (text_buffer, g_value_get_boolean (value));
      break;

    case PROP_TAG_TABLE:
      set_table (text_buffer, g_value_get_object (value));
      break;

    case PROP_TEXT:
      sit_text_buffer_set_text (text_buffer,
                                g_value_get_string (value), -1);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_text_buffer_get_property (GObject         *object,
                              guint            prop_id,
                              GValue          *value,
                              GParamSpec      *pspec)
{
  SitTextBuffer *text_buffer;
  SitTextIter iter;

  text_buffer = SIT_TEXT_BUFFER (object);

  switch (prop_id)
    {
    case PROP_ENABLE_UNDO:
      g_value_set_boolean (value, sit_text_buffer_get_enable_undo (text_buffer));
      break;

    case PROP_TAG_TABLE:
      g_value_set_object (value, get_table (text_buffer));
      break;

    case PROP_TEXT:
      {
        SitTextIter start, end;

        sit_text_buffer_get_start_iter (text_buffer, &start);
        sit_text_buffer_get_end_iter (text_buffer, &end);

        g_value_take_string (value,
                            sit_text_buffer_get_text (text_buffer,
                                                      &start, &end, FALSE));
        break;
      }

    case PROP_HAS_SELECTION:
      g_value_set_boolean (value, text_buffer->priv->has_selection);
      break;

    case PROP_CURSOR_POSITION:
      sit_text_buffer_get_iter_at_mark (text_buffer, &iter,
    				        sit_text_buffer_get_insert (text_buffer));
      g_value_set_int (value, sit_text_iter_get_offset (&iter));
      break;

    case PROP_CAN_UNDO:
      g_value_set_boolean (value, sit_text_buffer_get_can_undo (text_buffer));
      break;

    case PROP_CAN_REDO:
      g_value_set_boolean (value, sit_text_buffer_get_can_redo (text_buffer));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/**
 * sit_text_buffer_new:
 * @table: (nullable): a tag table, or %NULL to create a new one
 *
 * Creates a new text buffer.
 *
 * Returns: a new text buffer
 */
SitTextBuffer*
sit_text_buffer_new (SitTextTagTable *table)
{
  SitTextBuffer *text_buffer;

  text_buffer = g_object_new (SIT_TYPE_TEXT_BUFFER, "tag-table", table, NULL);

  return text_buffer;
}

static void
sit_text_buffer_finalize (GObject *object)
{
  SitTextBuffer *buffer;
  SitTextBufferPrivate *priv;

  buffer = SIT_TEXT_BUFFER (object);
  priv = buffer->priv;

  remove_all_selection_clipboards (buffer);

  g_clear_pointer (&buffer->priv->commit_funcs, g_array_unref);

  g_clear_object (&buffer->priv->history);

  if (priv->tag_table)
    {
      _sit_text_tag_table_remove_buffer (priv->tag_table, buffer);
      g_object_unref (priv->tag_table);
      priv->tag_table = NULL;
    }

  if (priv->btree)
    {
      _sit_text_btree_unref (priv->btree);
      priv->btree = NULL;
    }

  if (priv->log_attr_cache)
    free_log_attr_cache (priv->log_attr_cache);

  priv->log_attr_cache = NULL;

  G_OBJECT_CLASS (sit_text_buffer_parent_class)->finalize (object);
}

static SitTextBTree*
get_btree (SitTextBuffer *buffer)
{
  SitTextBufferPrivate *priv = buffer->priv;

  if (priv->btree == NULL)
    priv->btree = _sit_text_btree_new (sit_text_buffer_get_tag_table (buffer),
                                       buffer);

  return priv->btree;
}

SitTextBTree*
_sit_text_buffer_get_btree (SitTextBuffer *buffer)
{
  return get_btree (buffer);
}

/**
 * sit_text_buffer_get_tag_table:
 * @buffer: a `SitTextBuffer`
 *
 * Get the `SitTextTagTable` associated with this buffer.
 *
 * Returns: (transfer none): the buffer’s tag table
 **/
SitTextTagTable*
sit_text_buffer_get_tag_table (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  return get_table (buffer);
}

/**
 * sit_text_buffer_set_text:
 * @buffer: a `SitTextBuffer`
 * @text: UTF-8 text to insert
 * @len: length of @text in bytes
 *
 * Deletes current contents of @buffer, and inserts @text instead. This is
 * automatically marked as an irreversible action in the undo stack. If you
 * wish to mark this action as part of a larger undo operation, call
 * [method@TextBuffer.delete] and [method@TextBuffer.insert] directly instead.
 *
 * If @len is -1, @text must be nul-terminated.
 * @text must be valid UTF-8.
 */
void
sit_text_buffer_set_text (SitTextBuffer *buffer,
                          const char    *text,
                          int            len)
{
  SitTextIter start, end;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (text != NULL);

  if (len < 0)
    len = strlen (text);

  sit_text_history_begin_irreversible_action (buffer->priv->history);

  sit_text_buffer_get_bounds (buffer, &start, &end);

  sit_text_buffer_delete (buffer, &start, &end);

  if (len > 0)
    {
      sit_text_buffer_get_iter_at_offset (buffer, &start, 0);
      sit_text_buffer_insert (buffer, &start, text, len);
    }

  sit_text_history_end_irreversible_action (buffer->priv->history);
}

/*
 * Insertion
 */

static void
sit_text_buffer_real_insert_text (SitTextBuffer *buffer,
                                  SitTextIter   *iter,
                                  const char    *text,
                                  int            len)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);

  sit_text_history_text_inserted (buffer->priv->history,
                                  sit_text_iter_get_offset (iter),
                                  text,
                                  len);

  if (buffer->priv->commit_funcs == NULL)
    {
      _sit_text_btree_insert (iter, text, len);
    }
  else
    {
      guint position;
      guint n_chars;

      if (len < 0)
        len = strlen (text);

      position = sit_text_iter_get_offset (iter);
      n_chars = g_utf8_strlen (text, len);

      sit_text_buffer_commit_notify (buffer,
                                     SIT_TEXT_BUFFER_NOTIFY_BEFORE_INSERT,
                                     position, n_chars);
      _sit_text_btree_insert (iter, text, len);
      sit_text_buffer_commit_notify (buffer,
                                     SIT_TEXT_BUFFER_NOTIFY_AFTER_INSERT,
                                     position, n_chars);
    }

  g_signal_emit (buffer, signals[CHANGED], 0);
  g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_CURSOR_POSITION]);
}

static void
sit_text_buffer_emit_insert (SitTextBuffer *buffer,
                             SitTextIter   *iter,
                             const char    *text,
                             int            len)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (buffer->priv->in_commit_notify == FALSE);
  g_return_if_fail (iter != NULL);
  g_return_if_fail (text != NULL);

  if (len < 0)
    len = strlen (text);

  g_return_if_fail (g_utf8_validate (text, len, NULL));

  if (len > 0)
    {
      g_signal_emit (buffer, signals[INSERT_TEXT], 0,
                     iter, text, len);
    }
}

/**
 * sit_text_buffer_insert:
 * @buffer: a `SitTextBuffer`
 * @iter: a position in the buffer
 * @text: text in UTF-8 format
 * @len: length of text in bytes, or -1
 *
 * Inserts @len bytes of @text at position @iter.
 *
 * If @len is -1, @text must be nul-terminated and will be inserted in its
 * entirety. Emits the “insert-text” signal; insertion actually occurs
 * in the default handler for the signal. @iter is invalidated when
 * insertion occurs (because the buffer contents change), but the
 * default signal handler revalidates it to point to the end of the
 * inserted text.
 */
void
sit_text_buffer_insert (SitTextBuffer *buffer,
                        SitTextIter   *iter,
                        const char    *text,
                        int            len)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (text != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  sit_text_buffer_emit_insert (buffer, iter, text, len);
}

/**
 * sit_text_buffer_insert_at_cursor:
 * @buffer: a `SitTextBuffer`
 * @text: text in UTF-8 format
 * @len: length of text, in bytes
 *
 * Inserts @text in @buffer.
 *
 * Simply calls [method@Sit.TextBuffer.insert],
 * using the current cursor position as the insertion point.
 */
void
sit_text_buffer_insert_at_cursor (SitTextBuffer *buffer,
                                  const char    *text,
                                  int            len)
{
  SitTextIter iter;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (text != NULL);

  sit_text_buffer_get_iter_at_mark (buffer, &iter,
                                    sit_text_buffer_get_insert (buffer));

  sit_text_buffer_insert (buffer, &iter, text, len);
}

/**
 * sit_text_buffer_insert_interactive:
 * @buffer: a `SitTextBuffer`
 * @iter: a position in @buffer
 * @text: some UTF-8 text
 * @len: length of text in bytes, or -1
 * @default_editable: default editability of buffer
 *
 * Inserts @text in @buffer.
 *
 * Like [method@Sit.TextBuffer.insert], but the insertion will not occur
 * if @iter is at a non-editable location in the buffer. Usually you
 * want to prevent insertions at ineditable locations if the insertion
 * results from a user action (is interactive).
 *
 * @default_editable indicates the editability of text that doesn't
 * have a tag affecting editability applied to it. Typically the
 * result of [method@Sit.TextView.get_editable] is appropriate here.
 *
 * Returns: whether text was actually inserted
 */
gboolean
sit_text_buffer_insert_interactive (SitTextBuffer *buffer,
                                    SitTextIter   *iter,
                                    const char    *text,
                                    int            len,
                                    gboolean       default_editable)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (text != NULL, FALSE);
  g_return_val_if_fail (sit_text_iter_get_buffer (iter) == buffer, FALSE);

  if (sit_text_iter_can_insert (iter, default_editable))
    {
      sit_text_buffer_begin_user_action (buffer);
      sit_text_buffer_emit_insert (buffer, iter, text, len);
      sit_text_buffer_end_user_action (buffer);
      return TRUE;
    }
  else
    return FALSE;
}

/**
 * sit_text_buffer_insert_interactive_at_cursor:
 * @buffer: a `SitTextBuffer`
 * @text: text in UTF-8 format
 * @len: length of text in bytes, or -1
 * @default_editable: default editability of buffer
 *
 * Inserts @text in @buffer.
 *
 * Calls [method@Sit.TextBuffer.insert_interactive]
 * at the cursor position.
 *
 * @default_editable indicates the editability of text that doesn't
 * have a tag affecting editability applied to it. Typically the
 * result of [method@Sit.TextView.get_editable] is appropriate here.
 *
 * Returns: whether text was actually inserted
 */
gboolean
sit_text_buffer_insert_interactive_at_cursor (SitTextBuffer *buffer,
                                              const char    *text,
                                              int            len,
                                              gboolean       default_editable)
{
  SitTextIter iter;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (text != NULL, FALSE);

  sit_text_buffer_get_iter_at_mark (buffer, &iter,
                                    sit_text_buffer_get_insert (buffer));

  return sit_text_buffer_insert_interactive (buffer, &iter, text, len,
                                             default_editable);
}

static gboolean
possibly_not_text (gunichar ch,
                   gpointer user_data)
{
  return ch == SIT_TEXT_UNKNOWN_CHAR;
}

static void
insert_text_range (SitTextBuffer     *buffer,
                   SitTextIter       *iter,
                   const SitTextIter *orig_start,
                   const SitTextIter *orig_end,
                   gboolean           interactive)
{
  char *text;

  text = sit_text_iter_get_text (orig_start, orig_end);

  sit_text_buffer_emit_insert (buffer, iter, text, -1);

  g_free (text);
}

typedef struct _Range Range;
struct _Range
{
  SitTextBuffer *buffer;
  SitTextMark *start_mark;
  SitTextMark *end_mark;
  SitTextMark *whole_end_mark;
  SitTextIter *range_start;
  SitTextIter *range_end;
  SitTextIter *whole_end;
};

static Range*
save_range (SitTextIter *range_start,
            SitTextIter *range_end,
            SitTextIter *whole_end)
{
  Range *r;

  r = g_new (Range, 1);

  r->buffer = sit_text_iter_get_buffer (range_start);
  g_object_ref (r->buffer);

  r->start_mark =
    sit_text_buffer_create_mark (sit_text_iter_get_buffer (range_start),
                                 NULL,
                                 range_start,
                                 FALSE);
  r->end_mark =
    sit_text_buffer_create_mark (sit_text_iter_get_buffer (range_start),
                                 NULL,
                                 range_end,
                                 TRUE);

  r->whole_end_mark =
    sit_text_buffer_create_mark (sit_text_iter_get_buffer (range_start),
                                 NULL,
                                 whole_end,
                                 TRUE);

  r->range_start = range_start;
  r->range_end = range_end;
  r->whole_end = whole_end;

  return r;
}

static void
restore_range (Range *r)
{
  sit_text_buffer_get_iter_at_mark (r->buffer,
                                    r->range_start,
                                    r->start_mark);

  sit_text_buffer_get_iter_at_mark (r->buffer,
                                    r->range_end,
                                    r->end_mark);

  sit_text_buffer_get_iter_at_mark (r->buffer,
                                    r->whole_end,
                                    r->whole_end_mark);

  sit_text_buffer_delete_mark (r->buffer, r->start_mark);
  sit_text_buffer_delete_mark (r->buffer, r->end_mark);
  sit_text_buffer_delete_mark (r->buffer, r->whole_end_mark);

  /* Due to the gravities on the marks, the ordering could have
   * gotten mangled; we switch to an empty range in that
   * case
   */

  if (sit_text_iter_compare (r->range_start, r->range_end) > 0)
    *r->range_start = *r->range_end;

  if (sit_text_iter_compare (r->range_end, r->whole_end) > 0)
    *r->range_end = *r->whole_end;

  g_object_unref (r->buffer);
  g_free (r);
}

static void
insert_range_untagged (SitTextBuffer     *buffer,
                       SitTextIter       *iter,
                       const SitTextIter *orig_start,
                       const SitTextIter *orig_end,
                       gboolean           interactive)
{
  SitTextIter range_start;
  SitTextIter range_end;
  SitTextIter start, end;
  Range *r;

  if (sit_text_iter_equal (orig_start, orig_end))
    return;

  start = *orig_start;
  end = *orig_end;

  range_start = start;
  range_end = start;

  while (TRUE)
    {
      if (sit_text_iter_equal (&range_start, &range_end))
        {
          /* Figure out how to move forward */

          g_assert (sit_text_iter_compare (&range_end, &end) <= 0);

          if (sit_text_iter_equal (&range_end, &end))
            {
              /* nothing left to do */
              break;
            }
          else if (sit_text_iter_get_char (&range_end) == SIT_TEXT_UNKNOWN_CHAR)
            {
              GdkPaintable *paintable;
              SitTextChildAnchor *anchor;

              paintable = sit_text_iter_get_paintable (&range_end);
              anchor = sit_text_iter_get_child_anchor (&range_end);

              if (paintable)
                {
                  r = save_range (&range_start,
                                  &range_end,
                                  &end);

                  sit_text_buffer_insert_paintable (buffer, iter, paintable);

                  restore_range (r);
                  r = NULL;

                  sit_text_iter_forward_char (&range_end);

                  range_start = range_end;
                }
              else if (anchor)
                {
                  /* Just skip anchors */

                  sit_text_iter_forward_char (&range_end);
                  range_start = range_end;
                }
              else
                {
                  /* The SIT_TEXT_UNKNOWN_CHAR was in a text segment, so
                   * keep going.
                   */
                  sit_text_iter_forward_find_char (&range_end,
                                                   possibly_not_text, NULL,
                                                   &end);

                  g_assert (sit_text_iter_compare (&range_end, &end) <= 0);
                }
            }
          else
            {
              /* Text segment starts here, so forward search to
               * find its possible endpoint
               */
              sit_text_iter_forward_find_char (&range_end,
                                               possibly_not_text, NULL,
                                               &end);

              g_assert (sit_text_iter_compare (&range_end, &end) <= 0);
            }
        }
      else
        {
          r = save_range (&range_start,
                          &range_end,
                          &end);

          insert_text_range (buffer,
                             iter,
                             &range_start,
                             &range_end,
                             interactive);

          restore_range (r);
          r = NULL;

          range_start = range_end;
        }
    }
}

static void
insert_range_not_inside_self (SitTextBuffer     *buffer,
                              SitTextIter       *iter,
                              const SitTextIter *orig_start,
                              const SitTextIter *orig_end,
                              gboolean           interactive)
{
  /* Find each range of uniformly-tagged text, insert it,
   * then apply the tags.
   */
  SitTextIter start = *orig_start;
  SitTextIter end = *orig_end;
  SitTextIter range_start;
  SitTextIter range_end;
  gboolean insert_tags;

  if (sit_text_iter_equal (orig_start, orig_end))
    return;

  insert_tags = sit_text_buffer_get_tag_table (sit_text_iter_get_buffer (orig_start))
                == sit_text_buffer_get_tag_table (buffer);

  sit_text_iter_order (&start, &end);

  range_start = start;
  range_end = start;

  while (TRUE)
    {
      int start_offset;
      SitTextIter start_iter;
      GSList *tags;
      GSList *tmp_list;
      Range *r;

      if (sit_text_iter_equal (&range_start, &end))
        break; /* All done */

      g_assert (sit_text_iter_compare (&range_start, &end) < 0);

      sit_text_iter_forward_to_tag_toggle (&range_end, NULL);

      g_assert (!sit_text_iter_equal (&range_start, &range_end));

      /* Clamp to the end iterator */
      if (sit_text_iter_compare (&range_end, &end) > 0)
        range_end = end;

      /* We have a range with unique tags; insert it, and
       * apply all tags.
       */
      start_offset = sit_text_iter_get_offset (iter);

      r = save_range (&range_start, &range_end, &end);

      insert_range_untagged (buffer, iter, &range_start, &range_end, interactive);

      restore_range (r);
      r = NULL;

      if (insert_tags)
        {
          sit_text_buffer_get_iter_at_offset (buffer, &start_iter, start_offset);

          tags = sit_text_iter_get_tags (&range_start);
          tmp_list = tags;
          while (tmp_list != NULL)
            {
              sit_text_buffer_apply_tag (buffer, tmp_list->data, &start_iter, iter);
              tmp_list = tmp_list->next;
            }
          g_slist_free (tags);
        }

      range_start = range_end;
    }
}

static void
sit_text_buffer_real_insert_range (SitTextBuffer     *buffer,
                                   SitTextIter       *iter,
                                   const SitTextIter *orig_start,
                                   const SitTextIter *orig_end,
                                   gboolean           interactive)
{
  SitTextBuffer *src_buffer;

  /* Find each range of uniformly-tagged text, insert it,
   * then apply the tags.
   */
  if (sit_text_iter_equal (orig_start, orig_end))
    return;

  if (interactive)
    sit_text_buffer_begin_user_action (buffer);

  src_buffer = sit_text_iter_get_buffer (orig_start);

  if (sit_text_iter_get_buffer (iter) != src_buffer ||
      !sit_text_iter_in_range (iter, orig_start, orig_end))
    {
      insert_range_not_inside_self (buffer, iter, orig_start, orig_end, interactive);
    }
  else
    {
      /* If you insert a range into itself, it could loop infinitely
       * because the region being copied keeps growing as we insert. So
       * we have to separately copy the range before and after
       * the insertion point.
       */
      SitTextIter start = *orig_start;
      SitTextIter end = *orig_end;
      SitTextIter range_start;
      SitTextIter range_end;
      Range *first_half;
      Range *second_half;

      sit_text_iter_order (&start, &end);

      range_start = start;
      range_end = *iter;
      first_half = save_range (&range_start, &range_end, &end);

      range_start = *iter;
      range_end = end;
      second_half = save_range (&range_start, &range_end, &end);

      restore_range (first_half);
      insert_range_not_inside_self (buffer, iter, &range_start, &range_end, interactive);

      restore_range (second_half);
      insert_range_not_inside_self (buffer, iter, &range_start, &range_end, interactive);
    }

  if (interactive)
    sit_text_buffer_end_user_action (buffer);
}

/**
 * sit_text_buffer_insert_range:
 * @buffer: a `SitTextBuffer`
 * @iter: a position in @buffer
 * @start: a position in a `SitTextBuffer`
 * @end: another position in the same buffer as @start
 *
 * Copies text, tags, and paintables between @start and @end
 * and inserts the copy at @iter.
 *
 * The order of @start and @end doesn’t matter.
 *
 * Used instead of simply getting/inserting text because it preserves
 * images and tags. If @start and @end are in a different buffer from
 * @buffer, the two buffers must share the same tag table.
 *
 * Implemented via emissions of the ::insert-text and ::apply-tag signals,
 * so expect those.
 */
void
sit_text_buffer_insert_range (SitTextBuffer     *buffer,
                              SitTextIter       *iter,
                              const SitTextIter *start,
                              const SitTextIter *end)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) ==
                    sit_text_iter_get_buffer (end));
  g_return_if_fail (sit_text_iter_get_buffer (start)->priv->tag_table ==
                    buffer->priv->tag_table);
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  sit_text_buffer_real_insert_range (buffer, iter, start, end, FALSE);
}

/**
 * sit_text_buffer_insert_range_interactive:
 * @buffer: a `SitTextBuffer`
 * @iter: a position in @buffer
 * @start: a position in a `SitTextBuffer`
 * @end: another position in the same buffer as @start
 * @default_editable: default editability of the buffer
 *
 * Copies text, tags, and paintables between @start and @end
 * and inserts the copy at @iter.
 *
 * Same as [method@Sit.TextBuffer.insert_range], but does nothing
 * if the insertion point isn’t editable. The @default_editable
 * parameter indicates whether the text is editable at @iter if
 * no tags enclosing @iter affect editability. Typically the result
 * of [method@Sit.TextView.get_editable] is appropriate here.
 *
 * Returns: whether an insertion was possible at @iter
 */
gboolean
sit_text_buffer_insert_range_interactive (SitTextBuffer     *buffer,
                                          SitTextIter       *iter,
                                          const SitTextIter *start,
                                          const SitTextIter *end,
                                          gboolean           default_editable)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (start != NULL, FALSE);
  g_return_val_if_fail (end != NULL, FALSE);
  g_return_val_if_fail (sit_text_iter_get_buffer (start) ==
                        sit_text_iter_get_buffer (end), FALSE);
  g_return_val_if_fail (sit_text_iter_get_buffer (start)->priv->tag_table ==
                        buffer->priv->tag_table, FALSE);

  if (sit_text_iter_can_insert (iter, default_editable))
    {
      sit_text_buffer_real_insert_range (buffer, iter, start, end, TRUE);
      return TRUE;
    }
  else
    return FALSE;
}

/**
 * sit_text_buffer_insert_with_tags:
 * @buffer: a `SitTextBuffer`
 * @iter: an iterator in @buffer
 * @text: UTF-8 text
 * @len: length of @text, or -1
 * @first_tag: first tag to apply to @text
 * @...: %NULL-terminated list of tags to apply
 *
 * Inserts @text into @buffer at @iter, applying the list of tags to
 * the newly-inserted text.
 *
 * The last tag specified must be %NULL to terminate the list.
 * Equivalent to calling [method@Sit.TextBuffer.insert],
 * then [method@Sit.TextBuffer.apply_tag] on the inserted text;
 * this is just a convenience function.
 */
void
sit_text_buffer_insert_with_tags (SitTextBuffer *buffer,
                                  SitTextIter   *iter,
                                  const char    *text,
                                  int            len,
                                  SitTextTag    *first_tag,
                                  ...)
{
  int start_offset;
  SitTextIter start;
  va_list args;
  SitTextTag *tag;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (text != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  start_offset = sit_text_iter_get_offset (iter);

  sit_text_buffer_insert (buffer, iter, text, len);

  if (first_tag == NULL)
    return;

  sit_text_buffer_get_iter_at_offset (buffer, &start, start_offset);

  va_start (args, first_tag);
  tag = first_tag;
  while (tag)
    {
      sit_text_buffer_apply_tag (buffer, tag, &start, iter);

      tag = va_arg (args, SitTextTag*);
    }

  va_end (args);
}

/**
 * sit_text_buffer_insert_with_tags_by_name:
 * @buffer: a `SitTextBuffer`
 * @iter: position in @buffer
 * @text: UTF-8 text
 * @len: length of @text, or -1
 * @first_tag_name: name of a tag to apply to @text
 * @...: more tag names
 *
 * Inserts @text into @buffer at @iter, applying the list of tags to
 * the newly-inserted text.
 *
 * Same as [method@Sit.TextBuffer.insert_with_tags], but allows you
 * to pass in tag names instead of tag objects.
 */
void
sit_text_buffer_insert_with_tags_by_name  (SitTextBuffer *buffer,
                                           SitTextIter   *iter,
                                           const char    *text,
                                           int            len,
                                           const char    *first_tag_name,
                                           ...)
{
  int start_offset;
  SitTextIter start;
  va_list args;
  const char *tag_name;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (text != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  start_offset = sit_text_iter_get_offset (iter);

  sit_text_buffer_insert (buffer, iter, text, len);

  if (first_tag_name == NULL)
    return;

  sit_text_buffer_get_iter_at_offset (buffer, &start, start_offset);

  va_start (args, first_tag_name);
  tag_name = first_tag_name;
  while (tag_name)
    {
      SitTextTag *tag;

      tag = sit_text_tag_table_lookup (buffer->priv->tag_table,
                                       tag_name);

      if (tag == NULL)
        {
          g_warning ("%s: no tag with name '%s'!", G_STRLOC, tag_name);
          va_end (args);
          return;
        }

      sit_text_buffer_apply_tag (buffer, tag, &start, iter);

      tag_name = va_arg (args, const char *);
    }

  va_end (args);
}


/*
 * Deletion
 */

static void
sit_text_buffer_real_delete_range (SitTextBuffer *buffer,
                                   SitTextIter   *start,
                                   SitTextIter   *end)
{
  gboolean has_selection;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);

  if (sit_text_history_get_enabled (buffer->priv->history))
    {
      SitTextIter sel_begin, sel_end;
      char *text;

      if (sit_text_buffer_get_selection_bounds (buffer, &sel_begin, &sel_end))
        sit_text_history_selection_changed (buffer->priv->history,
                                            sit_text_iter_get_offset (&sel_begin),
                                            sit_text_iter_get_offset (&sel_end));
      else
        sit_text_history_selection_changed (buffer->priv->history,
                                            sit_text_iter_get_offset (&sel_begin),
                                            -1);

      text = sit_text_iter_get_slice (start, end);
      sit_text_history_text_deleted (buffer->priv->history,
                                     sit_text_iter_get_offset (start),
                                     sit_text_iter_get_offset (end),
                                     text, -1);
      g_free (text);
    }



  if (buffer->priv->commit_funcs == NULL)
    {
      _sit_text_btree_delete (start, end);
    }
  else
    {
      guint off1 = sit_text_iter_get_offset (start);
      guint off2 = sit_text_iter_get_offset (end);

      if (off2 < off1)
        {
          guint tmp = off1;
          off1 = off2;
          off2 = tmp;
        }

      buffer->priv->in_commit_notify = TRUE;

      sit_text_buffer_commit_notify (buffer,
                                     SIT_TEXT_BUFFER_NOTIFY_BEFORE_DELETE,
                                     off1, off2 - off1);
      _sit_text_btree_delete (start, end);
      sit_text_buffer_commit_notify (buffer,
                                     SIT_TEXT_BUFFER_NOTIFY_AFTER_DELETE,
                                     off1, 0);

      buffer->priv->in_commit_notify = FALSE;
    }

  /* may have deleted the selection... */
  update_selection_clipboards (buffer);

  has_selection = sit_text_buffer_get_selection_bounds (buffer, NULL, NULL);
  if (has_selection != buffer->priv->has_selection)
    {
      buffer->priv->has_selection = has_selection;
      g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_HAS_SELECTION]);
    }

  g_signal_emit (buffer, signals[CHANGED], 0);
  g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_CURSOR_POSITION]);
}

static void
sit_text_buffer_emit_delete (SitTextBuffer *buffer,
                             SitTextIter *start,
                             SitTextIter *end)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (buffer->priv->in_commit_notify == FALSE);

  if (sit_text_iter_equal (start, end))
    return;

  sit_text_iter_order (start, end);

  g_signal_emit (buffer,
                 signals[DELETE_RANGE],
                 0,
                 start, end);
}

/**
 * sit_text_buffer_delete:
 * @buffer: a `SitTextBuffer`
 * @start: a position in @buffer
 * @end: another position in @buffer
 *
 * Deletes text between @start and @end.
 *
 * The order of @start and @end is not actually relevant;
 * sit_text_buffer_delete() will reorder them.
 *
 * This function actually emits the “delete-range” signal, and
 * the default handler of that signal deletes the text. Because the
 * buffer is modified, all outstanding iterators become invalid after
 * calling this function; however, the @start and @end will be
 * re-initialized to point to the location where text was deleted.
 */
void
sit_text_buffer_delete (SitTextBuffer *buffer,
                        SitTextIter   *start,
                        SitTextIter   *end)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);

  sit_text_buffer_emit_delete (buffer, start, end);
}

/**
 * sit_text_buffer_delete_interactive:
 * @buffer: a `SitTextBuffer`
 * @start_iter: start of range to delete
 * @end_iter: end of range
 * @default_editable: whether the buffer is editable by default
 *
 * Deletes all editable text in the given range.
 *
 * Calls [method@Sit.TextBuffer.delete] for each editable
 * sub-range of [@start,@end). @start and @end are revalidated
 * to point to the location of the last deleted range, or left
 * untouched if no text was deleted.
 *
 * Returns: whether some text was actually deleted
 */
gboolean
sit_text_buffer_delete_interactive (SitTextBuffer *buffer,
                                    SitTextIter   *start_iter,
                                    SitTextIter   *end_iter,
                                    gboolean       default_editable)
{
  SitTextMark *end_mark;
  SitTextMark *start_mark;
  SitTextIter iter;
  gboolean current_state;
  gboolean deleted_stuff = FALSE;

  /* Delete all editable text in the range start_iter, end_iter */

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (start_iter != NULL, FALSE);
  g_return_val_if_fail (end_iter != NULL, FALSE);
  g_return_val_if_fail (sit_text_iter_get_buffer (start_iter) == buffer, FALSE);
  g_return_val_if_fail (sit_text_iter_get_buffer (end_iter) == buffer, FALSE);


  sit_text_buffer_begin_user_action (buffer);

  sit_text_iter_order (start_iter, end_iter);

  start_mark = sit_text_buffer_create_mark (buffer, NULL,
                                            start_iter, TRUE);
  end_mark = sit_text_buffer_create_mark (buffer, NULL,
                                          end_iter, FALSE);

  sit_text_buffer_get_iter_at_mark (buffer, &iter, start_mark);

  current_state = sit_text_iter_editable (&iter, default_editable);

  while (TRUE)
    {
      gboolean new_state;
      gboolean done = FALSE;
      SitTextIter end;

      sit_text_iter_forward_to_tag_toggle (&iter, NULL);

      sit_text_buffer_get_iter_at_mark (buffer, &end, end_mark);

      if (sit_text_iter_compare (&iter, &end) >= 0)
        {
          done = TRUE;
          iter = end; /* clamp to the last boundary */
        }

      new_state = sit_text_iter_editable (&iter, default_editable);

      if (current_state == new_state)
        {
          if (done)
            {
              if (current_state)
                {
                  /* We're ending an editable region. Delete said region. */
                  SitTextIter start;

                  sit_text_buffer_get_iter_at_mark (buffer, &start, start_mark);

                  sit_text_buffer_emit_delete (buffer, &start, &iter);

                  deleted_stuff = TRUE;

                  /* revalidate user's iterators. */
                  *start_iter = start;
                  *end_iter = iter;
                }

              break;
            }
          else
            continue;
        }

      if (current_state && !new_state)
        {
          /* End of an editable region. Delete it. */
          SitTextIter start;

          sit_text_buffer_get_iter_at_mark (buffer, &start, start_mark);

          sit_text_buffer_emit_delete (buffer, &start, &iter);

	  /* It's more robust to ask for the state again then to assume that
	   * we're on the next not-editable segment. We don't know what the
	   * ::delete-range handler did.... maybe it deleted the following
           * not-editable segment because it was associated with the editable
           * segment.
	   */
	  current_state = sit_text_iter_editable (&iter, default_editable);
          deleted_stuff = TRUE;

          /* revalidate user's iterators. */
          *start_iter = start;
          *end_iter = iter;
        }
      else
        {
          /* We are at the start of an editable region. We won't be deleting
           * the previous region. Move start mark to start of this region.
           */

          g_assert (!current_state && new_state);

          sit_text_buffer_move_mark (buffer, start_mark, &iter);

          current_state = TRUE;
        }

      if (done)
        break;
    }

  sit_text_buffer_delete_mark (buffer, start_mark);
  sit_text_buffer_delete_mark (buffer, end_mark);

  sit_text_buffer_end_user_action (buffer);

  return deleted_stuff;
}

/*
 * Extracting textual buffer contents
 */

/**
 * sit_text_buffer_get_text:
 * @buffer: a `SitTextBuffer`
 * @start: start of a range
 * @end: end of a range
 * @include_hidden_chars: whether to include invisible text
 *
 * Returns the text in the range [@start,@end).
 *
 * Excludes undisplayed text (text marked with tags that set the
 * invisibility attribute) if @include_hidden_chars is %FALSE.
 * Does not include characters representing embedded images, so
 * byte and character indexes into the returned string do not
 * correspond to byte and character indexes into the buffer.
 * Contrast with [method@Sit.TextBuffer.get_slice].
 *
 * Returns: (transfer full): an allocated UTF-8 string
 **/
char *
sit_text_buffer_get_text (SitTextBuffer     *buffer,
                          const SitTextIter *start,
                          const SitTextIter *end,
                          gboolean           include_hidden_chars)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);
  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (end != NULL, NULL);
  g_return_val_if_fail (sit_text_iter_get_buffer (start) == buffer, NULL);
  g_return_val_if_fail (sit_text_iter_get_buffer (end) == buffer, NULL);

  if (include_hidden_chars)
    return sit_text_iter_get_text (start, end);
  else
    return sit_text_iter_get_visible_text (start, end);
}

/**
 * sit_text_buffer_get_slice:
 * @buffer: a `SitTextBuffer`
 * @start: start of a range
 * @end: end of a range
 * @include_hidden_chars: whether to include invisible text
 *
 * Returns the text in the range [@start,@end).
 *
 * Excludes undisplayed text (text marked with tags that set the
 * invisibility attribute) if @include_hidden_chars is %FALSE.
 * The returned string includes a 0xFFFC character whenever the
 * buffer contains embedded images, so byte and character indexes
 * into the returned string do correspond to byte and character
 * indexes into the buffer. Contrast with [method@Sit.TextBuffer.get_text].
 * Note that 0xFFFC can occur in normal text as well, so it is not a
 * reliable indicator that a paintable or widget is in the buffer.
 *
 * Returns: (transfer full): an allocated UTF-8 string
 */
char *
sit_text_buffer_get_slice (SitTextBuffer     *buffer,
                           const SitTextIter *start,
                           const SitTextIter *end,
                           gboolean           include_hidden_chars)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);
  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (end != NULL, NULL);
  g_return_val_if_fail (sit_text_iter_get_buffer (start) == buffer, NULL);
  g_return_val_if_fail (sit_text_iter_get_buffer (end) == buffer, NULL);

  if (include_hidden_chars)
    return sit_text_iter_get_slice (start, end);
  else
    return sit_text_iter_get_visible_slice (start, end);
}

/*
 * Paintables
 */

static void
sit_text_buffer_real_insert_paintable (SitTextBuffer *buffer,
                                       SitTextIter   *iter,
                                       GdkPaintable  *paintable)
{
  _sit_text_btree_insert_paintable (iter, paintable);

  g_signal_emit (buffer, signals[CHANGED], 0);
}

/**
 * sit_text_buffer_insert_paintable:
 * @buffer: a `SitTextBuffer`
 * @iter: location to insert the paintable
 * @paintable: a `GdkPaintable`
 *
 * Inserts an image into the text buffer at @iter.
 *
 * The image will be counted as one character in character counts,
 * and when obtaining the buffer contents as a string, will be
 * represented by the Unicode “object replacement character” 0xFFFC.
 * Note that the “slice” variants for obtaining portions of the buffer
 * as a string include this character for paintable, but the “text”
 * variants do not. e.g. see [method@Sit.TextBuffer.get_slice] and
 * [method@Sit.TextBuffer.get_text].
 */
void
sit_text_buffer_insert_paintable (SitTextBuffer *buffer,
                                  SitTextIter   *iter,
                                  GdkPaintable  *paintable)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (GDK_IS_PAINTABLE (paintable));
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  g_signal_emit (buffer, signals[INSERT_PAINTABLE], 0, iter, paintable);
}

/*
 * Child anchor
 */


static void
sit_text_buffer_real_insert_anchor (SitTextBuffer      *buffer,
                                    SitTextIter        *iter,
                                    SitTextChildAnchor *anchor)
{
  _sit_text_btree_insert_child_anchor (iter, anchor);

  g_signal_emit (buffer, signals[CHANGED], 0);
}

/**
 * sit_text_buffer_insert_child_anchor:
 * @buffer: a `SitTextBuffer`
 * @iter: location to insert the anchor
 * @anchor: a `SitTextChildAnchor`
 *
 * Inserts a child widget anchor into the text buffer at @iter.
 *
 * The anchor will be counted as one character in character counts, and
 * when obtaining the buffer contents as a string, will be represented
 * by the Unicode “object replacement character” 0xFFFC. Note that the
 * “slice” variants for obtaining portions of the buffer as a string
 * include this character for child anchors, but the “text” variants do
 * not. E.g. see [method@Sit.TextBuffer.get_slice] and
 * [method@Sit.TextBuffer.get_text].
 *
 * Consider [method@Sit.TextBuffer.create_child_anchor] as a more
 * convenient alternative to this function. The buffer will add a
 * reference to the anchor, so you can unref it after insertion.
 **/
void
sit_text_buffer_insert_child_anchor (SitTextBuffer      *buffer,
                                     SitTextIter        *iter,
                                     SitTextChildAnchor *anchor)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (SIT_IS_TEXT_CHILD_ANCHOR (anchor));
  g_return_if_fail (sit_text_iter_get_buffer (iter) == buffer);

  g_signal_emit (buffer, signals[INSERT_CHILD_ANCHOR], 0,
                 iter, anchor);
}

/**
 * sit_text_buffer_create_child_anchor:
 * @buffer: a `SitTextBuffer`
 * @iter: location in the buffer
 *
 * Creates and inserts a child anchor.
 *
 * This is a convenience function which simply creates a child anchor
 * with [ctor@Sit.TextChildAnchor.new] and inserts it into the buffer
 * with [method@Sit.TextBuffer.insert_child_anchor].
 *
 * The new anchor is owned by the buffer; no reference count is
 * returned to the caller of this function.
 *
 * Returns: (transfer none): the created child anchor
 */
SitTextChildAnchor*
sit_text_buffer_create_child_anchor (SitTextBuffer *buffer,
                                     SitTextIter   *iter)
{
  SitTextChildAnchor *anchor;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);
  g_return_val_if_fail (iter != NULL, NULL);
  g_return_val_if_fail (sit_text_iter_get_buffer (iter) == buffer, NULL);

  anchor = sit_text_child_anchor_new ();

  sit_text_buffer_insert_child_anchor (buffer, iter, anchor);

  g_object_unref (anchor);

  return anchor;
}

/*
 * Mark manipulation
 */

static void
sit_text_buffer_mark_set (SitTextBuffer     *buffer,
                          const SitTextIter *location,
                          SitTextMark       *mark)
{
  /* IMO this should NOT work like insert_text and delete_range,
   * where the real action happens in the default handler.
   *
   * The reason is that the default handler would be _required_,
   * i.e. the whole widget would start breaking and segfaulting if the
   * default handler didn't get run. So you can't really override the
   * default handler or stop the emission; that is, this signal is
   * purely for notification, and not to allow users to modify the
   * default behavior.
   */

  g_object_ref (mark);

  g_signal_emit (buffer,
                 signals[MARK_SET],
                 0,
                 location,
                 mark);

  g_object_unref (mark);
}

/**
 * sit_text_buffer_set_mark:
 * @buffer: a `SitTextBuffer`
 * @mark_name: name of the mark
 * @iter: location for the mark
 * @left_gravity: if the mark is created by this function, gravity for
 *   the new mark
 * @should_exist: if %TRUE, warn if the mark does not exist, and return
 *   immediately
 *
 * Move the mark to the given position.
 *
 * If not @should_exist, create the mark.
 *
 * Returns: mark
 */
static SitTextMark*
sit_text_buffer_set_mark (SitTextBuffer     *buffer,
                          SitTextMark       *existing_mark,
                          const char        *mark_name,
                          const SitTextIter *iter,
                          gboolean           left_gravity,
                          gboolean           should_exist)
{
  SitTextIter location;
  SitTextMark *mark;

  g_return_val_if_fail (sit_text_iter_get_buffer (iter) == buffer, NULL);

  mark = _sit_text_btree_set_mark (get_btree (buffer),
                                   existing_mark,
                                   mark_name,
                                   left_gravity,
                                   iter,
                                   should_exist);

  _sit_text_btree_get_iter_at_mark (get_btree (buffer),
                                   &location,
                                   mark);

  sit_text_buffer_mark_set (buffer, &location, mark);

  return mark;
}

/**
 * sit_text_buffer_create_mark:
 * @buffer: a `SitTextBuffer`
 * @mark_name: (nullable): name for mark
 * @where: location to place mark
 * @left_gravity: whether the mark has left gravity
 *
 * Creates a mark at position @where.
 *
 * If @mark_name is %NULL, the mark is anonymous; otherwise, the mark
 * can be retrieved by name using [method@Sit.TextBuffer.get_mark].
 * If a mark has left gravity, and text is inserted at the mark’s
 * current location, the mark will be moved to the left of the
 * newly-inserted text. If the mark has right gravity
 * (@left_gravity = %FALSE), the mark will end up on the right of
 * newly-inserted text. The standard left-to-right cursor is a mark
 * with right gravity (when you type, the cursor stays on the right
 * side of the text you’re typing).
 *
 * The caller of this function does not own a
 * reference to the returned `SitTextMark`, so you can ignore the
 * return value if you like. Marks are owned by the buffer and go
 * away when the buffer does.
 *
 * Emits the [signal@Sit.TextBuffer::mark-set] signal as notification
 * of the mark's initial placement.
 *
 * Returns: (transfer none): the new `SitTextMark` object
 */
SitTextMark*
sit_text_buffer_create_mark (SitTextBuffer     *buffer,
                             const char        *mark_name,
                             const SitTextIter *where,
                             gboolean           left_gravity)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  return sit_text_buffer_set_mark (buffer, NULL, mark_name, where,
                                   left_gravity, FALSE);
}

/**
 * sit_text_buffer_add_mark:
 * @buffer: a `SitTextBuffer`
 * @mark: the mark to add
 * @where: location to place mark
 *
 * Adds the mark at position @where.
 *
 * The mark must not be added to another buffer, and if its name
 * is not %NULL then there must not be another mark in the buffer
 * with the same name.
 *
 * Emits the [signal@Sit.TextBuffer::mark-set] signal as notification
 * of the mark's initial placement.
 */
void
sit_text_buffer_add_mark (SitTextBuffer     *buffer,
                          SitTextMark       *mark,
                          const SitTextIter *where)
{
  const char *name;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (SIT_IS_TEXT_MARK (mark));
  g_return_if_fail (where != NULL);
  g_return_if_fail (sit_text_mark_get_buffer (mark) == NULL);

  name = sit_text_mark_get_name (mark);

  if (name != NULL && sit_text_buffer_get_mark (buffer, name) != NULL)
    {
      g_critical ("Mark %s already exists in the buffer", name);
      return;
    }

  sit_text_buffer_set_mark (buffer, mark, NULL, where, FALSE, FALSE);
}

/**
 * sit_text_buffer_move_mark:
 * @buffer: a `SitTextBuffer`
 * @mark: a `SitTextMark`
 * @where: new location for @mark in @buffer
 *
 * Moves @mark to the new location @where.
 *
 * Emits the [signal@Sit.TextBuffer::mark-set] signal
 * as notification of the move.
 */
void
sit_text_buffer_move_mark (SitTextBuffer     *buffer,
                           SitTextMark       *mark,
                           const SitTextIter *where)
{
  g_return_if_fail (SIT_IS_TEXT_MARK (mark));
  g_return_if_fail (!sit_text_mark_get_deleted (mark));
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  sit_text_buffer_set_mark (buffer, mark, NULL, where, FALSE, TRUE);
}

/**
 * sit_text_buffer_get_iter_at_mark:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 * @mark: a `SitTextMark` in @buffer
 *
 * Initializes @iter with the current position of @mark.
 */
void
sit_text_buffer_get_iter_at_mark (SitTextBuffer *buffer,
                                  SitTextIter   *iter,
                                  SitTextMark   *mark)
{
  g_return_if_fail (SIT_IS_TEXT_MARK (mark));
  g_return_if_fail (!sit_text_mark_get_deleted (mark));
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  _sit_text_btree_get_iter_at_mark (get_btree (buffer),
                                    iter,
                                    mark);
}

/**
 * sit_text_buffer_delete_mark:
 * @buffer: a `SitTextBuffer`
 * @mark: a `SitTextMark` in @buffer
 *
 * Deletes @mark, so that it’s no longer located anywhere in the
 * buffer.
 *
 * Removes the reference the buffer holds to the mark, so if
 * you haven’t called g_object_ref() on the mark, it will be freed.
 * Even if the mark isn’t freed, most operations on @mark become
 * invalid, until it gets added to a buffer again with
 * [method@Sit.TextBuffer.add_mark]. Use [method@Sit.TextMark.get_deleted]
 * to find out if a mark has been removed from its buffer.
 *
 * The [signal@Sit.TextBuffer::mark-deleted] signal will be emitted as
 * notification after the mark is deleted.
 */
void
sit_text_buffer_delete_mark (SitTextBuffer *buffer,
                             SitTextMark   *mark)
{
  g_return_if_fail (SIT_IS_TEXT_MARK (mark));
  g_return_if_fail (!sit_text_mark_get_deleted (mark));
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  g_object_ref (mark);

  _sit_text_btree_remove_mark (get_btree (buffer), mark);

  /* See rationale above for MARK_SET on why we emit this after
   * removing the mark, rather than removing the mark in a default
   * handler.
   */
  g_signal_emit (buffer, signals[MARK_DELETED],
                 0,
                 mark);

  g_object_unref (mark);
}

/**
 * sit_text_buffer_get_mark:
 * @buffer: a `SitTextBuffer`
 * @name: a mark name
 *
 * Returns the mark named @name in buffer @buffer, or %NULL if no such
 * mark exists in the buffer.
 *
 * Returns: (nullable) (transfer none): a `SitTextMark`
 **/
SitTextMark*
sit_text_buffer_get_mark (SitTextBuffer *buffer,
                          const char    *name)
{
  SitTextMark *mark;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);
  g_return_val_if_fail (name != NULL, NULL);

  mark = _sit_text_btree_get_mark_by_name (get_btree (buffer), name);

  return mark;
}

/**
 * sit_text_buffer_move_mark_by_name:
 * @buffer: a `SitTextBuffer`
 * @name: name of a mark
 * @where: new location for mark
 *
 * Moves the mark named @name (which must exist) to location @where.
 *
 * See [method@Sit.TextBuffer.move_mark] for details.
 */
void
sit_text_buffer_move_mark_by_name (SitTextBuffer     *buffer,
                                   const char        *name,
                                   const SitTextIter *where)
{
  SitTextMark *mark;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (name != NULL);

  mark = _sit_text_btree_get_mark_by_name (get_btree (buffer), name);

  if (mark == NULL)
    {
      g_warning ("%s: no mark named '%s'", G_STRLOC, name);
      return;
    }

  sit_text_buffer_move_mark (buffer, mark, where);
}

/**
 * sit_text_buffer_delete_mark_by_name:
 * @buffer: a `SitTextBuffer`
 * @name: name of a mark in @buffer
 *
 * Deletes the mark named @name; the mark must exist.
 *
 * See [method@Sit.TextBuffer.delete_mark] for details.
 **/
void
sit_text_buffer_delete_mark_by_name (SitTextBuffer *buffer,
                                     const char    *name)
{
  SitTextMark *mark;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (name != NULL);

  mark = _sit_text_btree_get_mark_by_name (get_btree (buffer), name);

  if (mark == NULL)
    {
      g_warning ("%s: no mark named '%s'", G_STRLOC, name);
      return;
    }

  sit_text_buffer_delete_mark (buffer, mark);
}

/**
 * sit_text_buffer_get_insert:
 * @buffer: a `SitTextBuffer`
 *
 * Returns the mark that represents the cursor (insertion point).
 *
 * Equivalent to calling [method@Sit.TextBuffer.get_mark]
 * to get the mark named “insert”, but very slightly more
 * efficient, and involves less typing.
 *
 * Returns: (transfer none): insertion point mark
 */
SitTextMark*
sit_text_buffer_get_insert (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  return _sit_text_btree_get_insert (get_btree (buffer));
}

/**
 * sit_text_buffer_get_selection_bound:
 * @buffer: a `SitTextBuffer`
 *
 * Returns the mark that represents the selection bound.
 *
 * Equivalent to calling [method@Sit.TextBuffer.get_mark]
 * to get the mark named “selection_bound”, but very slightly
 * more efficient, and involves less typing.
 *
 * The currently-selected text in @buffer is the region between the
 * “selection_bound” and “insert” marks. If “selection_bound” and
 * “insert” are in the same place, then there is no current selection.
 * [method@Sit.TextBuffer.get_selection_bounds] is another convenient
 * function for handling the selection, if you just want to know whether
 * there’s a selection and what its bounds are.
 *
 * Returns: (transfer none): selection bound mark
 */
SitTextMark*
sit_text_buffer_get_selection_bound (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  return _sit_text_btree_get_selection_bound (get_btree (buffer));
}

/**
 * sit_text_buffer_get_iter_at_child_anchor:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): an iterator to be initialized
 * @anchor: a child anchor that appears in @buffer
 *
 * Obtains the location of @anchor within @buffer.
 */
void
sit_text_buffer_get_iter_at_child_anchor (SitTextBuffer      *buffer,
                                          SitTextIter        *iter,
                                          SitTextChildAnchor *anchor)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (iter != NULL);
  g_return_if_fail (SIT_IS_TEXT_CHILD_ANCHOR (anchor));
  g_return_if_fail (!sit_text_child_anchor_get_deleted (anchor));

  _sit_text_btree_get_iter_at_child_anchor (get_btree (buffer),
                                           iter,
                                           anchor);
}

/**
 * sit_text_buffer_place_cursor:
 * @buffer: a `SitTextBuffer`
 * @where: where to put the cursor
 *
 * This function moves the “insert” and “selection_bound” marks
 * simultaneously.
 *
 * If you move them to the same place in two steps with
 * [method@Sit.TextBuffer.move_mark], you will temporarily select a
 * region in between their old and new locations, which can be pretty
 * inefficient since the temporarily-selected region will force stuff
 * to be recalculated. This function moves them as a unit, which can
 * be optimized.
 */
void
sit_text_buffer_place_cursor (SitTextBuffer     *buffer,
                              const SitTextIter *where)
{
  sit_text_buffer_select_range (buffer, where, where);
}

/**
 * sit_text_buffer_select_range:
 * @buffer: a `SitTextBuffer`
 * @ins: where to put the “insert” mark
 * @bound: where to put the “selection_bound” mark
 *
 * This function moves the “insert” and “selection_bound” marks
 * simultaneously.
 *
 * If you move them in two steps with
 * [method@Sit.TextBuffer.move_mark], you will temporarily select a
 * region in between their old and new locations, which can be pretty
 * inefficient since the temporarily-selected region will force stuff
 * to be recalculated. This function moves them as a unit, which can
 * be optimized.
 */
void
sit_text_buffer_select_range (SitTextBuffer     *buffer,
			      const SitTextIter *ins,
                              const SitTextIter *bound)
{
  SitTextIter real_ins;
  SitTextIter real_bound;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  real_ins = *ins;
  real_bound = *bound;

  _sit_text_btree_select_range (get_btree (buffer), &real_ins, &real_bound);
  sit_text_buffer_mark_set (buffer, &real_ins,
                            sit_text_buffer_get_insert (buffer));
  sit_text_buffer_mark_set (buffer, &real_bound,
                            sit_text_buffer_get_selection_bound (buffer));
}

/*
 * Tags
 */

/**
 * sit_text_buffer_create_tag:
 * @buffer: a `SitTextBuffer`
 * @tag_name: (nullable): name of the new tag
 * @first_property_name: (nullable): name of first property to set
 * @...: %NULL-terminated list of property names and values
 *
 * Creates a tag and adds it to the tag table for @buffer.
 *
 * Equivalent to calling [ctor@Sit.TextTag.new] and then adding the
 * tag to the buffer’s tag table. The returned tag is owned by
 * the buffer’s tag table, so the ref count will be equal to one.
 *
 * If @tag_name is %NULL, the tag is anonymous.
 *
 * If @tag_name is non-%NULL, a tag called @tag_name must not already
 * exist in the tag table for this buffer.
 *
 * The @first_property_name argument and subsequent arguments are a list
 * of properties to set on the tag, as with g_object_set().
 *
 * Returns: (transfer none): a new tag
 */
SitTextTag*
sit_text_buffer_create_tag (SitTextBuffer *buffer,
                            const char    *tag_name,
                            const char    *first_property_name,
                            ...)
{
  SitTextTag *tag;
  va_list list;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  tag = sit_text_tag_new (tag_name);

  if (!sit_text_tag_table_add (get_table (buffer), tag))
    {
      g_object_unref (tag);
      return NULL;
    }

  if (first_property_name)
    {
      va_start (list, first_property_name);
      g_object_set_valist (G_OBJECT (tag), first_property_name, list);
      va_end (list);
    }

  g_object_unref (tag);

  return tag;
}

static void
sit_text_buffer_real_apply_tag (SitTextBuffer     *buffer,
                                SitTextTag        *tag,
                                const SitTextIter *start,
                                const SitTextIter *end)
{
  if (tag->priv->table != buffer->priv->tag_table)
    {
      g_warning ("Can only apply tags that are in the tag table for the buffer");
      return;
    }

  _sit_text_btree_tag (start, end, tag, TRUE);
}

static void
sit_text_buffer_real_remove_tag (SitTextBuffer     *buffer,
                                 SitTextTag        *tag,
                                 const SitTextIter *start,
                                 const SitTextIter *end)
{
  if (tag->priv->table != buffer->priv->tag_table)
    {
      g_warning ("Can only remove tags that are in the tag table for the buffer");
      return;
    }

  _sit_text_btree_tag (start, end, tag, FALSE);
}

static void
sit_text_buffer_real_changed (SitTextBuffer *buffer)
{
  sit_text_buffer_set_modified (buffer, TRUE);

  g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_TEXT]);
}

static void
sit_text_buffer_real_mark_set (SitTextBuffer     *buffer,
                               const SitTextIter *iter,
                               SitTextMark       *mark)
{
  SitTextMark *insert;

  insert = sit_text_buffer_get_insert (buffer);

  if (mark == insert || mark == sit_text_buffer_get_selection_bound (buffer))
    {
      gboolean has_selection;

      update_selection_clipboards (buffer);

      has_selection = sit_text_buffer_get_selection_bounds (buffer,
                                                            NULL,
                                                            NULL);

      if (has_selection != buffer->priv->has_selection)
        {
          buffer->priv->has_selection = has_selection;
          g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_HAS_SELECTION]);
        }
    }

    if (mark == insert)
      g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_CURSOR_POSITION]);
}

static void
sit_text_buffer_emit_tag (SitTextBuffer     *buffer,
                          SitTextTag        *tag,
                          gboolean           apply,
                          const SitTextIter *start,
                          const SitTextIter *end)
{
  SitTextIter start_tmp = *start;
  SitTextIter end_tmp = *end;

  g_return_if_fail (tag != NULL);

  sit_text_iter_order (&start_tmp, &end_tmp);

  if (apply)
    g_signal_emit (buffer, signals[APPLY_TAG],
                   0,
                   tag, &start_tmp, &end_tmp);
  else
    g_signal_emit (buffer, signals[REMOVE_TAG],
                   0,
                   tag, &start_tmp, &end_tmp);
}

/**
 * sit_text_buffer_apply_tag:
 * @buffer: a `SitTextBuffer`
 * @tag: a `SitTextTag`
 * @start: one bound of range to be tagged
 * @end: other bound of range to be tagged
 *
 * Emits the “apply-tag” signal on @buffer.
 *
 * The default handler for the signal applies
 * @tag to the given range. @start and @end do
 * not have to be in order.
 */
void
sit_text_buffer_apply_tag (SitTextBuffer     *buffer,
                           SitTextTag        *tag,
                           const SitTextIter *start,
                           const SitTextIter *end)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (SIT_IS_TEXT_TAG (tag));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);
  g_return_if_fail (tag->priv->table == buffer->priv->tag_table);

  sit_text_buffer_emit_tag (buffer, tag, TRUE, start, end);
}

/**
 * sit_text_buffer_remove_tag:
 * @buffer: a `SitTextBuffer`
 * @tag: a `SitTextTag`
 * @start: one bound of range to be untagged
 * @end: other bound of range to be untagged
 *
 * Emits the “remove-tag” signal.
 *
 * The default handler for the signal removes all occurrences
 * of @tag from the given range. @start and @end don’t have
 * to be in order.
 */
void
sit_text_buffer_remove_tag (SitTextBuffer     *buffer,
                            SitTextTag        *tag,
                            const SitTextIter *start,
                            const SitTextIter *end)

{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (SIT_IS_TEXT_TAG (tag));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);
  g_return_if_fail (tag->priv->table == buffer->priv->tag_table);

  sit_text_buffer_emit_tag (buffer, tag, FALSE, start, end);
}

/**
 * sit_text_buffer_apply_tag_by_name:
 * @buffer: a `SitTextBuffer`
 * @name: name of a named `SitTextTag`
 * @start: one bound of range to be tagged
 * @end: other bound of range to be tagged
 *
 * Emits the “apply-tag” signal on @buffer.
 *
 * Calls [method@Sit.TextTagTable.lookup] on the buffer’s
 * tag table to get a `SitTextTag`, then calls
 * [method@Sit.TextBuffer.apply_tag].
 */
void
sit_text_buffer_apply_tag_by_name (SitTextBuffer     *buffer,
                                   const char        *name,
                                   const SitTextIter *start,
                                   const SitTextIter *end)
{
  SitTextTag *tag;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (name != NULL);
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);

  tag = sit_text_tag_table_lookup (get_table (buffer),
                                   name);

  if (tag == NULL)
    {
      g_warning ("Unknown tag '%s'", name);
      return;
    }

  sit_text_buffer_emit_tag (buffer, tag, TRUE, start, end);
}

/**
 * sit_text_buffer_remove_tag_by_name:
 * @buffer: a `SitTextBuffer`
 * @name: name of a `SitTextTag`
 * @start: one bound of range to be untagged
 * @end: other bound of range to be untagged
 *
 * Emits the “remove-tag” signal.
 *
 * Calls [method@Sit.TextTagTable.lookup] on the buffer’s
 * tag table to get a `SitTextTag`, then calls
 * [method@Sit.TextBuffer.remove_tag].
 **/
void
sit_text_buffer_remove_tag_by_name (SitTextBuffer     *buffer,
                                    const char        *name,
                                    const SitTextIter *start,
                                    const SitTextIter *end)
{
  SitTextTag *tag;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (name != NULL);
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);

  tag = sit_text_tag_table_lookup (get_table (buffer),
                                   name);

  if (tag == NULL)
    {
      g_warning ("Unknown tag '%s'", name);
      return;
    }

  sit_text_buffer_emit_tag (buffer, tag, FALSE, start, end);
}

static int
pointer_cmp (gconstpointer a,
             gconstpointer b)
{
  if (a < b)
    return -1;
  else if (a > b)
    return 1;
  else
    return 0;
}

/**
 * sit_text_buffer_remove_all_tags:
 * @buffer: a `SitTextBuffer`
 * @start: one bound of range to be untagged
 * @end: other bound of range to be untagged
 *
 * Removes all tags in the range between @start and @end.
 *
 * Be careful with this function; it could remove tags added in code
 * unrelated to the code you’re currently writing. That is, using this
 * function is probably a bad idea if you have two or more unrelated
 * code sections that add tags.
 */
void
sit_text_buffer_remove_all_tags (SitTextBuffer     *buffer,
                                 const SitTextIter *start,
                                 const SitTextIter *end)
{
  SitTextIter first, second, tmp;
  GSList *tags;
  GSList *tmp_list;
  GSList *prev, *next;
  SitTextTag *tag;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (sit_text_iter_get_buffer (start) == buffer);
  g_return_if_fail (sit_text_iter_get_buffer (end) == buffer);

  first = *start;
  second = *end;

  sit_text_iter_order (&first, &second);

  /* Get all tags turned on at the start */
  tags = sit_text_iter_get_tags (&first);

  /* Find any that are toggled on within the range */
  tmp = first;
  while (sit_text_iter_forward_to_tag_toggle (&tmp, NULL))
    {
      GSList *toggled;
      GSList *tmp_list2;

      if (sit_text_iter_compare (&tmp, &second) >= 0)
        break; /* past the end of the range */

      toggled = sit_text_iter_get_toggled_tags (&tmp, TRUE);

      /* We could end up with a really big-ass list here.
       * Fix it someday.
       */
      tmp_list2 = toggled;
      while (tmp_list2 != NULL)
        {
          tags = g_slist_prepend (tags, tmp_list2->data);

          tmp_list2 = tmp_list2->next;
        }

      g_slist_free (toggled);
    }

  /* Sort the list */
  tags = g_slist_sort (tags, pointer_cmp);

  /* Strip duplicates */
  tag = NULL;
  prev = NULL;
  tmp_list = tags;
  while (tmp_list != NULL)
    {
      if (tag == tmp_list->data)
        {
          /* duplicate */
          next = tmp_list->next;
          if (prev)
            prev->next = next;

          tmp_list->next = NULL;

          g_slist_free (tmp_list);

          tmp_list = next;
          /* prev is unchanged */
        }
      else
        {
          /* not a duplicate */
          tag = SIT_TEXT_TAG (tmp_list->data);
          prev = tmp_list;
          tmp_list = tmp_list->next;
        }
    }

  g_slist_foreach (tags, (GFunc) g_object_ref, NULL);

  tmp_list = tags;
  while (tmp_list != NULL)
    {
      tag = SIT_TEXT_TAG (tmp_list->data);

      sit_text_buffer_remove_tag (buffer, tag, &first, &second);

      tmp_list = tmp_list->next;
    }

  g_slist_free_full (tags, g_object_unref);
}


/*
 * Obtain various iterators
 */

/**
 * sit_text_buffer_get_iter_at_line_offset:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 * @line_number: line number counting from 0
 * @char_offset: char offset from start of line
 *
 * Obtains an iterator pointing to @char_offset within the given line.
 *
 * Note characters, not bytes; UTF-8 may encode one character as multiple
 * bytes.
 *
 * If @line_number is greater than or equal to the number of lines in the @buffer,
 * the end iterator is returned. And if @char_offset is off the
 * end of the line, the iterator at the end of the line is returned.
 *
 * Returns: whether the exact position has been found
 */
gboolean
sit_text_buffer_get_iter_at_line_offset (SitTextBuffer *buffer,
                                         SitTextIter   *iter,
                                         int            line_number,
                                         int            char_offset)
{
  SitTextIter end_line_iter;

  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  if (line_number >= sit_text_buffer_get_line_count (buffer))
    {
      sit_text_buffer_get_end_iter (buffer, iter);
      return FALSE;
    }

  _sit_text_btree_get_iter_at_line_char (get_btree (buffer), iter, line_number, 0);

  end_line_iter = *iter;
  if (!sit_text_iter_ends_line (&end_line_iter))
    sit_text_iter_forward_to_line_end (&end_line_iter);

  if (char_offset > sit_text_iter_get_line_offset (&end_line_iter))
    {
      *iter = end_line_iter;
      return FALSE;
    }

  sit_text_iter_set_line_offset (iter, char_offset);
  return TRUE;
}

/**
 * sit_text_buffer_get_iter_at_line_index:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 * @line_number: line number counting from 0
 * @byte_index: byte index from start of line
 *
 * Obtains an iterator pointing to @byte_index within the given line.
 *
 * @byte_index must be the start of a UTF-8 character. Note bytes, not
 * characters; UTF-8 may encode one character as multiple bytes.
 *
 * If @line_number is greater than or equal to the number of lines in the @buffer,
 * the end iterator is returned. And if @byte_index is off the
 * end of the line, the iterator at the end of the line is returned.
 *
 * Returns: whether the exact position has been found
 */
gboolean
sit_text_buffer_get_iter_at_line_index  (SitTextBuffer *buffer,
                                         SitTextIter   *iter,
                                         int            line_number,
                                         int            byte_index)
{
  SitTextIter end_line_iter;

  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  if (line_number >= sit_text_buffer_get_line_count (buffer))
    {
      sit_text_buffer_get_end_iter (buffer, iter);
      return FALSE;
    }

  sit_text_buffer_get_iter_at_line (buffer, iter, line_number);

  end_line_iter = *iter;
  if (!sit_text_iter_ends_line (&end_line_iter))
    sit_text_iter_forward_to_line_end (&end_line_iter);

  if (byte_index > sit_text_iter_get_line_index (&end_line_iter))
    {
      *iter = end_line_iter;
      return FALSE;
    }

  sit_text_iter_set_line_index (iter, byte_index);
  return TRUE;
}

/**
 * sit_text_buffer_get_iter_at_line:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 * @line_number: line number counting from 0
 *
 * Initializes @iter to the start of the given line.
 *
 * If @line_number is greater than or equal to the number of lines
 * in the @buffer, the end iterator is returned.
 *
 * Returns: whether the exact position has been found
 */
gboolean
sit_text_buffer_get_iter_at_line (SitTextBuffer *buffer,
                                  SitTextIter   *iter,
                                  int            line_number)
{
  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return sit_text_buffer_get_iter_at_line_offset (buffer, iter, line_number, 0);
}

/**
 * sit_text_buffer_get_iter_at_offset:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 * @char_offset: char offset from start of buffer, counting from 0, or -1
 *
 * Initializes @iter to a position @char_offset chars from the start
 * of the entire buffer.
 *
 * If @char_offset is -1 or greater than the number
 * of characters in the buffer, @iter is initialized to the end iterator,
 * the iterator one past the last valid character in the buffer.
 */
void
sit_text_buffer_get_iter_at_offset (SitTextBuffer *buffer,
                                    SitTextIter   *iter,
                                    int            char_offset)
{
  g_return_if_fail (iter != NULL);
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  _sit_text_btree_get_iter_at_char (get_btree (buffer), iter, char_offset);
}

/**
 * sit_text_buffer_get_start_iter:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 *
 * Initialized @iter with the first position in the text buffer.
 *
 * This is the same as using [method@Sit.TextBuffer.get_iter_at_offset]
 * to get the iter at character offset 0.
 */
void
sit_text_buffer_get_start_iter (SitTextBuffer *buffer,
                                SitTextIter   *iter)
{
  g_return_if_fail (iter != NULL);
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  _sit_text_btree_get_iter_at_char (get_btree (buffer), iter, 0);
}

/**
 * sit_text_buffer_get_end_iter:
 * @buffer: a `SitTextBuffer`
 * @iter: (out): iterator to initialize
 *
 * Initializes @iter with the “end iterator,” one past the last valid
 * character in the text buffer.
 *
 * If dereferenced with [method@Sit.TextIter.get_char], the end
 * iterator has a character value of 0.
 * The entire buffer lies in the range from the first position in
 * the buffer (call [method@Sit.TextBuffer.get_start_iter] to get
 * character position 0) to the end iterator.
 */
void
sit_text_buffer_get_end_iter (SitTextBuffer *buffer,
                              SitTextIter   *iter)
{
  g_return_if_fail (iter != NULL);
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  _sit_text_btree_get_end_iter (get_btree (buffer), iter);
}

/**
 * sit_text_buffer_get_bounds:
 * @buffer: a `SitTextBuffer`
 * @start: (out): iterator to initialize with first position in the buffer
 * @end: (out): iterator to initialize with the end iterator
 *
 * Retrieves the first and last iterators in the buffer, i.e. the
 * entire buffer lies within the range [@start,@end).
 */
void
sit_text_buffer_get_bounds (SitTextBuffer *buffer,
                            SitTextIter   *start,
                            SitTextIter   *end)
{
  g_return_if_fail (start != NULL);
  g_return_if_fail (end != NULL);
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  _sit_text_btree_get_iter_at_char (get_btree (buffer), start, 0);
  _sit_text_btree_get_end_iter (get_btree (buffer), end);
}

/*
 * Modified flag
 */

/**
 * sit_text_buffer_get_modified:
 * @buffer: a `SitTextBuffer`
 *
 * Indicates whether the buffer has been modified since the last call
 * to [method@Sit.TextBuffer.set_modified] set the modification flag to
 * %FALSE.
 *
 * Used for example to enable a “save” function in a text editor.
 *
 * Returns: %TRUE if the buffer has been modified
 */
gboolean
sit_text_buffer_get_modified (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return buffer->priv->modified;
}

/**
 * sit_text_buffer_set_modified:
 * @buffer: a `SitTextBuffer`
 * @setting: modification flag setting
 *
 * Used to keep track of whether the buffer has been
 * modified since the last time it was saved.
 *
 * Whenever the buffer is saved to disk, call
 * `sit_text_buffer_set_modified (@buffer, FALSE)`.
 * When the buffer is modified, it will automatically
 * toggle on the modified bit again. When the modified
 * bit flips, the buffer emits the
 * [signal@Sit.TextBuffer::modified-changed] signal.
 */
void
sit_text_buffer_set_modified (SitTextBuffer *buffer,
                              gboolean       setting)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  setting = !!setting;

  if (buffer->priv->modified != setting)
    {
      buffer->priv->modified = setting;
      sit_text_history_modified_changed (buffer->priv->history, setting);
      g_signal_emit (buffer, signals[MODIFIED_CHANGED], 0);
    }
}

/**
 * sit_text_buffer_get_has_selection:
 * @buffer: a `SitTextBuffer`
 *
 * Indicates whether the buffer has some text currently selected.
 *
 * Returns: %TRUE if the there is text selected
 */
gboolean
sit_text_buffer_get_has_selection (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return buffer->priv->has_selection;
}


/*
 * Assorted other stuff
 */

/**
 * sit_text_buffer_get_line_count:
 * @buffer: a `SitTextBuffer`
 *
 * Obtains the number of lines in the buffer.
 *
 * This value is cached, so the function is very fast.
 *
 * Returns: number of lines in the buffer
 */
int
sit_text_buffer_get_line_count (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), 0);

  return _sit_text_btree_line_count (get_btree (buffer));
}

/**
 * sit_text_buffer_get_char_count:
 * @buffer: a `SitTextBuffer`
 *
 * Gets the number of characters in the buffer.
 *
 * Note that characters and bytes are not the same, you can’t e.g.
 * expect the contents of the buffer in string form to be this
 * many bytes long.
 *
 * The character count is cached, so this function is very fast.
 *
 * Returns: number of characters in the buffer
 */
int
sit_text_buffer_get_char_count (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), 0);

  return _sit_text_btree_char_count (get_btree (buffer));
}

static SitTextBuffer *
create_clipboard_contents_buffer (SitTextBuffer *buffer,
                                  SitTextIter   *start_iter,
                                  SitTextIter   *end_iter)
{
  SitTextIter start, end;
  SitTextBuffer *contents;

  contents = sit_text_buffer_new (sit_text_buffer_get_tag_table (buffer));

  sit_text_buffer_get_iter_at_offset (contents, &start, 0);
  sit_text_buffer_insert_range (contents, &start, start_iter, end_iter);
  sit_text_buffer_get_bounds (contents, &start, &end);
  sit_text_buffer_select_range (contents, &start, &end);

  /*  Ref the source buffer as long as the clipboard contents buffer
   *  exists, because it's needed for serializing the contents buffer.
   *  See http://bugzilla.gnome.org/show_bug.cgi?id=339195
   */
  g_object_ref (buffer);
  g_object_weak_ref (G_OBJECT (contents), (GWeakNotify) g_object_unref, buffer);

  return contents;
}

static void
get_paste_point (SitTextBuffer *buffer,
                 SitTextIter   *iter,
                 gboolean       clear_afterward)
{
  SitTextIter insert_point;
  SitTextMark *paste_point_override;

  paste_point_override = sit_text_buffer_get_mark (buffer,
                                                   "sit_paste_point_override");

  if (paste_point_override != NULL)
    {
      sit_text_buffer_get_iter_at_mark (buffer, &insert_point,
                                        paste_point_override);
      if (clear_afterward)
        sit_text_buffer_delete_mark (buffer, paste_point_override);
    }
  else
    {
      sit_text_buffer_get_iter_at_mark (buffer, &insert_point,
                                        sit_text_buffer_get_insert (buffer));
    }

  *iter = insert_point;
}

static void
pre_paste_prep (ClipboardRequest *request_data,
                SitTextIter      *insert_point)
{
  SitTextBuffer *buffer = request_data->buffer;

  get_paste_point (buffer, insert_point, TRUE);

  if (request_data->replace_selection)
    {
      SitTextIter start, end;

      if (sit_text_buffer_get_selection_bounds (buffer, &start, &end))
        {
          if (request_data->interactive)
            sit_text_buffer_delete_interactive (request_data->buffer,
                                                &start,
                                                &end,
                                                request_data->default_editable);
          else
            sit_text_buffer_delete (request_data->buffer, &start, &end);

          *insert_point = start;
        }
    }
}

static void
emit_paste_done (SitTextBuffer *buffer,
                 GdkClipboard  *clipboard)
{
  g_signal_emit (buffer, signals[PASTE_DONE], 0, clipboard);
}

static void
free_clipboard_request (ClipboardRequest *request_data)
{
  g_object_unref (request_data->buffer);
  g_free (request_data);
}

#if 0
/* These are pretty handy functions; maybe something like them
 * should be in the public API. Also, there are other places in this
 * file where they could be used.
 */
static gpointer
save_iter (const SitTextIter *iter,
           gboolean           left_gravity)
{
  return sit_text_buffer_create_mark (sit_text_iter_get_buffer (iter),
                                      NULL,
                                      iter,
                                      TRUE);
}

static void
restore_iter (const SitTextIter *iter,
              gpointer           save_id)
{
  sit_text_buffer_get_iter_at_mark (sit_text_mark_get_buffer (save_id),
                                    (SitTextIter*) iter,
                                    save_id);
  sit_text_buffer_delete_mark (sit_text_mark_get_buffer (save_id),
                               save_id);
}
#endif

static void
paste_from_buffer (GdkClipboard      *clipboard,
                   ClipboardRequest  *request_data,
                   SitTextBuffer     *src_buffer,
                   const SitTextIter *start,
                   const SitTextIter *end)
{
  SitTextIter insert_point;
  SitTextBuffer *buffer = request_data->buffer;

  /* We're about to emit a bunch of signals, so be safe */
  g_object_ref (src_buffer);

  /* Replacing the selection with itself */
  if (request_data->replace_selection &&
      buffer == src_buffer)
    {
      /* Clear the paste point if needed */
      get_paste_point (buffer, &insert_point, TRUE);
      goto done;
    }

  if (request_data->interactive)
    sit_text_buffer_begin_user_action (buffer);

  pre_paste_prep (request_data, &insert_point);

  if (!sit_text_iter_equal (start, end))
    {
      if (!request_data->interactive ||
          (sit_text_iter_can_insert (&insert_point,
                                     request_data->default_editable)))
        sit_text_buffer_real_insert_range (buffer,
                                           &insert_point,
                                           start,
                                           end,
                                           request_data->interactive);
    }

  if (request_data->interactive)
    sit_text_buffer_end_user_action (buffer);

done:
  emit_paste_done (buffer, clipboard);

  g_object_unref (src_buffer);

  free_clipboard_request (request_data);
}

static void
sit_text_buffer_paste_clipboard_finish (GObject      *source,
                                        GAsyncResult *result,
                                        gpointer      data)
{
  GdkClipboard *clipboard = GDK_CLIPBOARD (source);
  ClipboardRequest *request_data = data;
  SitTextBuffer *src_buffer;
  SitTextIter start, end;
  SitTextMark *paste_point_override;
  const GValue *value;

  value = gdk_clipboard_read_value_finish (clipboard, result, NULL);
  if (value == NULL)
    {
      /* Clear paste point override from empty middle-click paste */
      paste_point_override = sit_text_buffer_get_mark (request_data->buffer,
                                                       "sit_paste_point_override");
      if (paste_point_override != NULL)
        sit_text_buffer_delete_mark (request_data->buffer, paste_point_override);

      return;
    }

  src_buffer = g_value_get_object (value);

  if (sit_text_buffer_get_selection_bounds (src_buffer, &start, &end))
    paste_from_buffer (clipboard, request_data, src_buffer,
                       &start, &end);
}

typedef struct
{
  GdkClipboard *clipboard;
  guint ref_count;
} SelectionClipboard;

static void
update_selection_clipboards (SitTextBuffer *buffer)
{
  SitTextBufferPrivate *priv;
  SitTextIter start;
  SitTextIter end;
  GSList *l;

  priv = buffer->priv;

  if (sit_text_buffer_get_selection_bounds (buffer, &start, &end))
    {
      if (priv->selection_content)
        gdk_content_provider_content_changed (priv->selection_content);
      else
        priv->selection_content = sit_text_buffer_content_new (buffer);

      for (l = priv->selection_clipboards; l; l = l->next)
        {
          SelectionClipboard *selection_clipboard = l->data;
          gdk_clipboard_set_content (selection_clipboard->clipboard, priv->selection_content);
        }
    }
  else
    {
      if (priv->selection_content)
        {
          SIT_TEXT_BUFFER_CONTENT (priv->selection_content)->text_buffer = NULL;
          for (l = priv->selection_clipboards; l; l = l->next)
            {
              SelectionClipboard *selection_clipboard = l->data;
              GdkClipboard *clipboard = selection_clipboard->clipboard;
              if (gdk_clipboard_get_content (clipboard) == priv->selection_content)
                gdk_clipboard_set_content (clipboard, NULL);
            }
          g_clear_object (&priv->selection_content);
        }
    }
}

static SelectionClipboard *
find_selection_clipboard (SitTextBuffer *buffer,
			  GdkClipboard  *clipboard)
{
  GSList *tmp_list = buffer->priv->selection_clipboards;
  while (tmp_list)
    {
      SelectionClipboard *selection_clipboard = tmp_list->data;
      if (selection_clipboard->clipboard == clipboard)
	return selection_clipboard;

      tmp_list = tmp_list->next;
    }

  return NULL;
}

/**
 * sit_text_buffer_add_selection_clipboard:
 * @buffer: a `SitTextBuffer`
 * @clipboard: a `GdkClipboard`
 *
 * Adds @clipboard to the list of clipboards in which the selection
 * contents of @buffer are available.
 *
 * In most cases, @clipboard will be the `GdkClipboard` returned by
 * [method@Sit.Widget.get_primary_clipboard] for a view of @buffer.
 */
void
sit_text_buffer_add_selection_clipboard (SitTextBuffer *buffer,
					 GdkClipboard  *clipboard)
{
  SelectionClipboard *selection_clipboard;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (clipboard != NULL);

  selection_clipboard = find_selection_clipboard (buffer, clipboard);
  if (selection_clipboard)
    {
      selection_clipboard->ref_count++;
    }
  else
    {
      selection_clipboard = g_new (SelectionClipboard, 1);

      selection_clipboard->clipboard = clipboard;
      selection_clipboard->ref_count = 1;

      buffer->priv->selection_clipboards = g_slist_prepend (buffer->priv->selection_clipboards,
                                                            selection_clipboard);
    }
}

/**
 * sit_text_buffer_remove_selection_clipboard:
 * @buffer: a `SitTextBuffer`
 * @clipboard: a `GdkClipboard` added to @buffer by
 *   [method@Sit.TextBuffer.add_selection_clipboard]
 *
 * Removes a `GdkClipboard` added with
 * [method@Sit.TextBuffer.add_selection_clipboard]
 */
void
sit_text_buffer_remove_selection_clipboard (SitTextBuffer *buffer,
					    GdkClipboard  *clipboard)
{
  SitTextBufferPrivate *priv;
  SelectionClipboard *selection_clipboard;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (clipboard != NULL);

  selection_clipboard = find_selection_clipboard (buffer, clipboard);
  g_return_if_fail (selection_clipboard != NULL);

  priv = buffer->priv;
  selection_clipboard->ref_count--;
  if (selection_clipboard->ref_count == 0)
    {
      if (priv->selection_content &&
          gdk_clipboard_get_content (clipboard) == priv->selection_content)
	gdk_clipboard_set_content (clipboard, NULL);

      buffer->priv->selection_clipboards = g_slist_remove (buffer->priv->selection_clipboards,
                                                           selection_clipboard);

      g_free (selection_clipboard);
    }
}

static void
remove_all_selection_clipboards (SitTextBuffer *buffer)
{
  SitTextBufferPrivate *priv = buffer->priv;
  GSList *l;

  for (l = priv->selection_clipboards; l != NULL; l = l->next)
    {
      SelectionClipboard *selection_clipboard = l->data;
      g_free (selection_clipboard);
    }

  g_slist_free (priv->selection_clipboards);
  priv->selection_clipboards = NULL;
}

/**
 * sit_text_buffer_paste_clipboard:
 * @buffer: a `SitTextBuffer`
 * @clipboard: the `GdkClipboard` to paste from
 * @override_location: (nullable): location to insert pasted text
 * @default_editable: whether the buffer is editable by default
 *
 * Pastes the contents of a clipboard.
 *
 * If @override_location is %NULL, the pasted text will be inserted
 * at the cursor position, or the buffer selection will be replaced
 * if the selection is non-empty.
 *
 * Note: pasting is asynchronous, that is, we’ll ask for the paste data
 * and return, and at some point later after the main loop runs, the paste
 * data will be inserted.
 */
void
sit_text_buffer_paste_clipboard (SitTextBuffer *buffer,
				 GdkClipboard  *clipboard,
				 SitTextIter   *override_location,
                                 gboolean       default_editable)
{
  ClipboardRequest *data = g_new (ClipboardRequest, 1);
  SitTextIter paste_point;
  SitTextIter start, end;

  if (override_location != NULL)
    sit_text_buffer_create_mark (buffer,
                                 "sit_paste_point_override",
                                 override_location, FALSE);

  data->buffer = g_object_ref (buffer);
  data->interactive = TRUE;
  data->default_editable = !!default_editable;

  /* When pasting with the cursor inside the selection area, you
   * replace the selection with the new text, otherwise, you
   * simply insert the new text at the point where the click
   * occurred, unselecting any selected text. The replace_selection
   * flag toggles this behavior.
   */
  data->replace_selection = FALSE;

  get_paste_point (buffer, &paste_point, FALSE);
  if (sit_text_buffer_get_selection_bounds (buffer, &start, &end) &&
      (sit_text_iter_in_range (&paste_point, &start, &end) ||
       sit_text_iter_equal (&paste_point, &end)))
    data->replace_selection = TRUE;

  gdk_clipboard_read_value_async (clipboard,
                                  SIT_TYPE_TEXT_BUFFER,
                                  G_PRIORITY_DEFAULT,
                                  NULL,
                                  sit_text_buffer_paste_clipboard_finish,
                                  data);
}

/**
 * sit_text_buffer_delete_selection:
 * @buffer: a `SitTextBuffer`
 * @interactive: whether the deletion is caused by user interaction
 * @default_editable: whether the buffer is editable by default
 *
 * Deletes the range between the “insert” and “selection_bound” marks,
 * that is, the currently-selected text.
 *
 * If @interactive is %TRUE, the editability of the selection will be
 * considered (users can’t delete uneditable text).
 *
 * Returns: whether there was a non-empty selection to delete
 */
gboolean
sit_text_buffer_delete_selection (SitTextBuffer *buffer,
                                  gboolean interactive,
                                  gboolean default_editable)
{
  SitTextIter start;
  SitTextIter end;

  if (!sit_text_buffer_get_selection_bounds (buffer, &start, &end))
    {
      return FALSE; /* No selection */
    }
  else
    {
      if (interactive)
        sit_text_buffer_delete_interactive (buffer, &start, &end, default_editable);
      else
        sit_text_buffer_delete (buffer, &start, &end);

      return TRUE; /* We deleted stuff */
    }
}

/**
 * sit_text_buffer_backspace:
 * @buffer: a `SitTextBuffer`
 * @iter: a position in @buffer
 * @interactive: whether the deletion is caused by user interaction
 * @default_editable: whether the buffer is editable by default
 *
 * Performs the appropriate action as if the user hit the delete
 * key with the cursor at the position specified by @iter.
 *
 * In the normal case a single character will be deleted, but when
 * combining accents are involved, more than one character can
 * be deleted, and when precomposed character and accent combinations
 * are involved, less than one character will be deleted.
 *
 * Because the buffer is modified, all outstanding iterators become
 * invalid after calling this function; however, the @iter will be
 * re-initialized to point to the location where text was deleted.
 *
 * Returns: %TRUE if the buffer was modified
 */
gboolean
sit_text_buffer_backspace (SitTextBuffer *buffer,
			   SitTextIter   *iter,
			   gboolean       interactive,
			   gboolean       default_editable)
{
  char *cluster_text;
  SitTextIter start;
  SitTextIter end;
  gboolean retval = FALSE;
  const PangoLogAttr *attrs;
  int offset;
  gboolean backspace_deletes_character;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (iter != NULL, FALSE);

  start = *iter;
  end = *iter;

  attrs = _sit_text_buffer_get_line_log_attrs (buffer, &start, NULL);
  offset = sit_text_iter_get_line_offset (&start);
  backspace_deletes_character = attrs[offset].backspace_deletes_character;

  sit_text_iter_backward_cursor_position (&start);

  if (sit_text_iter_equal (&start, &end))
    return FALSE;

  cluster_text = sit_text_iter_get_text (&start, &end);

  if (interactive)
    sit_text_buffer_begin_user_action (buffer);

  if (sit_text_buffer_delete_interactive (buffer, &start, &end,
					  default_editable))
    {
      /* special case \r\n, since we never want to reinsert \r */
      if (backspace_deletes_character && strcmp ("\r\n", cluster_text))
	{
	  char *normalized_text = g_utf8_normalize (cluster_text,
						     strlen (cluster_text),
						     G_NORMALIZE_NFD);
	  glong len = g_utf8_strlen (normalized_text, -1);

	  if (len > 1)
	    sit_text_buffer_insert_interactive (buffer,
						&start,
						normalized_text,
						g_utf8_offset_to_pointer (normalized_text, len - 1) - normalized_text,
						default_editable);

	  g_free (normalized_text);
	}

      retval = TRUE;
    }

  if (interactive)
    sit_text_buffer_end_user_action (buffer);

  g_free (cluster_text);

  /* Revalidate the users iter */
  *iter = start;

  return retval;
}

static void
cut_or_copy (SitTextBuffer *buffer,
	     GdkClipboard  *clipboard,
             gboolean       delete_region_after,
             gboolean       interactive,
             gboolean       default_editable)
{
  /* We prefer to cut the selected region between selection_bound and
   * insertion point. If that region is empty, then we cut the region
   * between the "anchor" and the insertion point (this is for
   * C-space and M-w and other Emacs-style copy/yank keys). Note that
   * insert and selection_bound are guaranteed to exist, but the
   * anchor only exists sometimes.
   */
  SitTextIter start;
  SitTextIter end;

  if (!sit_text_buffer_get_selection_bounds (buffer, &start, &end))
    {
      /* Let's try the anchor thing */
      SitTextMark * anchor = sit_text_buffer_get_mark (buffer, "anchor");

      if (anchor == NULL)
        return;
      else
        {
          sit_text_buffer_get_iter_at_mark (buffer, &end, anchor);
          sit_text_iter_order (&start, &end);
        }
    }

  if (!sit_text_iter_equal (&start, &end))
    {
      SitTextBuffer *contents;

      contents = create_clipboard_contents_buffer (buffer, &start, &end);
      gdk_clipboard_set (clipboard, SIT_TYPE_TEXT_BUFFER, contents);
      g_object_unref (contents);

      if (delete_region_after)
        {
          if (interactive)
            sit_text_buffer_delete_interactive (buffer, &start, &end,
                                                default_editable);
          else
            sit_text_buffer_delete (buffer, &start, &end);
        }
    }
}

/**
 * sit_text_buffer_get_selection_content:
 * @buffer: a `SitTextBuffer`
 *
 * Get a content provider for this buffer.
 *
 * It can be used to make the content of @buffer available
 * in a `GdkClipboard`, see [method@Gdk.Clipboard.set_content].
 *
 * Returns: (transfer full): a new `GdkContentProvider`.
 */
GdkContentProvider *
sit_text_buffer_get_selection_content (SitTextBuffer *buffer)
{
  return sit_text_buffer_content_new (buffer);
}


/**
 * sit_text_buffer_cut_clipboard:
 * @buffer: a `SitTextBuffer`
 * @clipboard: the `GdkClipboard` object to cut to
 * @default_editable: default editability of the buffer
 *
 * Copies the currently-selected text to a clipboard,
 * then deletes said text if it’s editable.
 */
void
sit_text_buffer_cut_clipboard (SitTextBuffer *buffer,
			       GdkClipboard  *clipboard,
                               gboolean       default_editable)
{
  sit_text_buffer_begin_user_action (buffer);
  cut_or_copy (buffer, clipboard, TRUE, TRUE, default_editable);
  sit_text_buffer_end_user_action (buffer);
}

/**
 * sit_text_buffer_copy_clipboard:
 * @buffer: a `SitTextBuffer`
 * @clipboard: the `GdkClipboard` object to copy to
 *
 * Copies the currently-selected text to a clipboard.
 */
void
sit_text_buffer_copy_clipboard (SitTextBuffer *buffer,
				GdkClipboard  *clipboard)
{
  cut_or_copy (buffer, clipboard, FALSE, TRUE, TRUE);
}

/**
 * sit_text_buffer_get_selection_bounds:
 * @buffer: a `SitTextBuffer` a `SitTextBuffer`
 * @start: (out): iterator to initialize with selection start
 * @end: (out): iterator to initialize with selection end
 *
 * Returns %TRUE if some text is selected; places the bounds
 * of the selection in @start and @end.
 *
 * If the selection has length 0, then @start and @end are filled
 * in with the same value. @start and @end will be in ascending order.
 * If @start and @end are %NULL, then they are not filled in, but the
 * return value still indicates whether text is selected.
 *
 * Returns: whether the selection has nonzero length
 */
gboolean
sit_text_buffer_get_selection_bounds (SitTextBuffer *buffer,
                                      SitTextIter   *start,
                                      SitTextIter   *end)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return _sit_text_btree_get_selection_bounds (get_btree (buffer), start, end);
}

/**
 * sit_text_buffer_begin_user_action:
 * @buffer: a `SitTextBuffer`
 *
 * Called to indicate that the buffer operations between here and a
 * call to sit_text_buffer_end_user_action() are part of a single
 * user-visible operation.
 *
 * The operations between sit_text_buffer_begin_user_action() and
 * sit_text_buffer_end_user_action() can then be grouped when creating
 * an undo stack. `SitTextBuffer` maintains a count of calls to
 * sit_text_buffer_begin_user_action() that have not been closed with
 * a call to sit_text_buffer_end_user_action(), and emits the
 * “begin-user-action” and “end-user-action” signals only for the
 * outermost pair of calls. This allows you to build user actions
 * from other user actions.
 *
 * The “interactive” buffer mutation functions, such as
 * [method@Sit.TextBuffer.insert_interactive], automatically call
 * begin/end user action around the buffer operations they perform,
 * so there's no need to add extra calls if you user action consists
 * solely of a single call to one of those functions.
 */
void
sit_text_buffer_begin_user_action (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  buffer->priv->user_action_count += 1;

  if (buffer->priv->user_action_count == 1)
    {
      /* Outermost nested user action begin emits the signal */
      sit_text_history_begin_user_action (buffer->priv->history);
      g_signal_emit (buffer, signals[BEGIN_USER_ACTION], 0);
    }
}

/**
 * sit_text_buffer_end_user_action:
 * @buffer: a `SitTextBuffer`
 *
 * Ends a user-visible operation.
 *
 * Should be paired with a call to
 * [method@Sit.TextBuffer.begin_user_action].
 * See that function for a full explanation.
 */
void
sit_text_buffer_end_user_action (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (buffer->priv->user_action_count > 0);

  buffer->priv->user_action_count -= 1;

  if (buffer->priv->user_action_count == 0)
    {
      /* Ended the outermost-nested user action end, so emit the signal */
      g_signal_emit (buffer, signals[END_USER_ACTION], 0);
      sit_text_history_end_user_action (buffer->priv->history);
    }
}

/*
 * Logical attribute cache
 */

#define ATTR_CACHE_SIZE 2

typedef struct _CacheEntry CacheEntry;
struct _CacheEntry
{
  int line;
  int char_len;
  PangoLogAttr *attrs;
};

struct _SitTextLogAttrCache
{
  int chars_changed_stamp;
  CacheEntry entries[ATTR_CACHE_SIZE];
};

static void
free_log_attr_cache (SitTextLogAttrCache *cache)
{
  int i;

  for (i = 0; i < ATTR_CACHE_SIZE; i++)
    g_free (cache->entries[i].attrs);

  g_free (cache);
}

static void
clear_log_attr_cache (SitTextLogAttrCache *cache)
{
  int i;

  for (i = 0; i < ATTR_CACHE_SIZE; i++)
    {
      g_free (cache->entries[i].attrs);
      cache->entries[i].attrs = NULL;
    }
}

static PangoLogAttr*
compute_log_attrs (const SitTextIter *iter,
                   int               *char_lenp)
{
  SitTextIter start;
  SitTextIter end;
  char *paragraph;
  int char_len, byte_len;
  PangoLogAttr *attrs = NULL;

  start = *iter;
  end = *iter;

  sit_text_iter_set_line_offset (&start, 0);
  sit_text_iter_forward_line (&end);

  paragraph = sit_text_iter_get_slice (&start, &end);
  char_len = g_utf8_strlen (paragraph, -1);
  byte_len = strlen (paragraph);

  if (char_lenp != NULL)
    *char_lenp = char_len;

  attrs = g_new (PangoLogAttr, char_len + 1);

  /* FIXME we need to follow PangoLayout and allow different language
   * tags within the paragraph
   */
  pango_get_log_attrs (paragraph, byte_len, -1,
		       sit_text_iter_get_language (&start),
                       attrs,
                       char_len + 1);

  g_free (paragraph);

  return attrs;
}

/* The return value from this is valid until you call this a second time.
 * Returns (char_len + 1) PangoLogAttr's, one for each text position.
 */
const PangoLogAttr *
_sit_text_buffer_get_line_log_attrs (SitTextBuffer     *buffer,
                                     const SitTextIter *anywhere_in_line,
                                     int               *char_len)
{
  SitTextBufferPrivate *priv;
  int line;
  SitTextLogAttrCache *cache;
  int i;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);
  g_return_val_if_fail (anywhere_in_line != NULL, NULL);

  priv = buffer->priv;

  /* FIXME we also need to recompute log attrs if the language tag at
   * the start of a paragraph changes
   */

  if (priv->log_attr_cache == NULL)
    {
      priv->log_attr_cache = g_new0 (SitTextLogAttrCache, 1);
      priv->log_attr_cache->chars_changed_stamp =
        _sit_text_btree_get_chars_changed_stamp (get_btree (buffer));
    }
  else if (priv->log_attr_cache->chars_changed_stamp !=
           _sit_text_btree_get_chars_changed_stamp (get_btree (buffer)))
    {
      clear_log_attr_cache (priv->log_attr_cache);
    }

  cache = priv->log_attr_cache;
  line = sit_text_iter_get_line (anywhere_in_line);

  for (i = 0; i < ATTR_CACHE_SIZE; i++)
    {
      if (cache->entries[i].attrs != NULL &&
          cache->entries[i].line == line)
        {
          if (char_len != NULL)
            *char_len = cache->entries[i].char_len;
          return cache->entries[i].attrs;
        }
    }

  /* Not in cache; open up the first cache entry */
  g_free (cache->entries[ATTR_CACHE_SIZE-1].attrs);

  memmove (cache->entries + 1, cache->entries,
           sizeof (CacheEntry) * (ATTR_CACHE_SIZE - 1));

  cache->entries[0].line = line;
  cache->entries[0].attrs = compute_log_attrs (anywhere_in_line,
                                               &cache->entries[0].char_len);

  if (char_len != NULL)
    *char_len = cache->entries[0].char_len;

  return cache->entries[0].attrs;
}

void
_sit_text_buffer_notify_will_remove_tag (SitTextBuffer *buffer,
                                         SitTextTag    *tag)
{
  /* This removes tag from the buffer, but DOESN'T emit the
   * remove-tag signal, because we can't afford to have user
   * code messing things up at this point; the tag MUST be removed
   * entirely.
   */
  if (buffer->priv->btree)
    _sit_text_btree_notify_will_remove_tag (buffer->priv->btree, tag);
}

/*
 * Debug spew
 */

void
_sit_text_buffer_spew (SitTextBuffer *buffer)
{
  _sit_text_btree_spew (get_btree (buffer));
}

static void
insert_tags_for_attributes (SitTextBuffer     *buffer,
                            PangoAttrIterator *iter,
                            SitTextIter       *start,
                            SitTextIter       *end)
{
  SitTextTagTable *table;
  GSList *attrs, *l;
  SitTextTag *tag;
  char name[256];
  float fg_alpha, bg_alpha;

  table = sit_text_buffer_get_tag_table (buffer);

#define LANGUAGE_ATTR(attr_name) \
    { \
      const char *language = pango_language_to_string (((PangoAttrLanguage*)attr)->value); \
      g_snprintf (name, 256, "language=%s", language); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, language, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define STRING_ATTR(attr_name) \
    { \
      const char *string = ((PangoAttrString*)attr)->value; \
      g_snprintf (name, 256, #attr_name "=%s", string); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, string, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define INT_ATTR(attr_name) \
    { \
      int value = ((PangoAttrInt*)attr)->value; \
      g_snprintf (name, 256, #attr_name "=%d", value); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, value, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define FONT_ATTR(attr_name) \
    { \
      PangoFontDescription *desc = ((PangoAttrFontDesc*)attr)->desc; \
      char *str = pango_font_description_to_string (desc); \
      g_snprintf (name, 256, "font-desc=%s", str); \
      g_free (str); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, desc, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define FLOAT_ATTR(attr_name) \
    { \
      float value = ((PangoAttrFloat*)attr)->value; \
      g_snprintf (name, 256, #attr_name "=%g", value); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, value, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define RGBA_ATTR(attr_name, alpha_value) \
    { \
      PangoColor *color; \
      GdkRGBA rgba; \
      color = &((PangoAttrColor*)attr)->color; \
      rgba.red = color->red / 65535.; \
      rgba.green = color->green / 65535.; \
      rgba.blue = color->blue / 65535.; \
      rgba.alpha = alpha_value; \
      char *str = gdk_rgba_to_string (&rgba); \
      g_snprintf (name, 256, #attr_name "=%s", str); \
      g_free (str); \
      tag = sit_text_tag_table_lookup (table, name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (name); \
          g_object_set (tag, #attr_name, &rgba, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

#define VOID_ATTR(attr_name) \
    { \
      tag = sit_text_tag_table_lookup (table, #attr_name); \
      if (!tag) \
        { \
          tag = sit_text_tag_new (#attr_name); \
          g_object_set (tag, #attr_name, TRUE, NULL); \
          sit_text_tag_table_add (table, tag); \
          g_object_unref (tag); \
        } \
      sit_text_buffer_apply_tag (buffer, tag, start, end); \
    }

  fg_alpha = bg_alpha = 1.;
  attrs = pango_attr_iterator_get_attrs (iter);
  for (l = attrs; l; l = l->next)
    {
      PangoAttribute *attr = l->data;

      switch ((int)attr->klass->type)
        {
        case PANGO_ATTR_FOREGROUND_ALPHA:
          fg_alpha = ((PangoAttrInt*)attr)->value / 65535.;
          break;

        case PANGO_ATTR_BACKGROUND_ALPHA:
          bg_alpha = ((PangoAttrInt*)attr)->value / 65535.;
          break;

        default:
          break;
        }
    }

  for (l = attrs; l; l = l->next)
    {
      PangoAttribute *attr = l->data;

      switch (attr->klass->type)
        {
        case PANGO_ATTR_LANGUAGE:
          LANGUAGE_ATTR (language);
          break;

        case PANGO_ATTR_FAMILY:
          STRING_ATTR (family);
          break;

        case PANGO_ATTR_STYLE:
          INT_ATTR (style);
          break;

        case PANGO_ATTR_WEIGHT:
          INT_ATTR (weight);
          break;

        case PANGO_ATTR_VARIANT:
          INT_ATTR (variant);
          break;

        case PANGO_ATTR_STRETCH:
          INT_ATTR (stretch);
          break;

        case PANGO_ATTR_SIZE:
          INT_ATTR (size);
          break;

        case PANGO_ATTR_FONT_DESC:
          FONT_ATTR (font-desc);
          break;

        case PANGO_ATTR_FOREGROUND:
          RGBA_ATTR (foreground_rgba, fg_alpha);
          break;

        case PANGO_ATTR_BACKGROUND:
          RGBA_ATTR (background_rgba, bg_alpha);
          break;

        case PANGO_ATTR_UNDERLINE:
          INT_ATTR (underline);
          break;

        case PANGO_ATTR_UNDERLINE_COLOR:
          RGBA_ATTR (underline_rgba, fg_alpha);
          break;

        case PANGO_ATTR_OVERLINE:
          INT_ATTR (overline);
          break;

        case PANGO_ATTR_OVERLINE_COLOR:
          RGBA_ATTR (overline_rgba, fg_alpha);
          break;

        case PANGO_ATTR_STRIKETHROUGH:
          INT_ATTR (strikethrough);
          break;

        case PANGO_ATTR_STRIKETHROUGH_COLOR:
          RGBA_ATTR (strikethrough_rgba, fg_alpha);
          break;

        case PANGO_ATTR_RISE:
          INT_ATTR (rise);
          break;

        case PANGO_ATTR_SCALE:
          FLOAT_ATTR (scale);
          break;

        case PANGO_ATTR_FALLBACK:
          INT_ATTR (fallback);
          break;

        case PANGO_ATTR_LETTER_SPACING:
          INT_ATTR (letter_spacing);
          break;

        case PANGO_ATTR_LINE_HEIGHT:
          FLOAT_ATTR (line_height);
          break;

        case PANGO_ATTR_ABSOLUTE_LINE_HEIGHT:
          break;

        case PANGO_ATTR_FONT_FEATURES:
          STRING_ATTR (font_features);
          break;

        case PANGO_ATTR_ALLOW_BREAKS:
          INT_ATTR (allow_breaks);
          break;

        case PANGO_ATTR_SHOW:
          INT_ATTR (show_spaces);
          break;

        case PANGO_ATTR_INSERT_HYPHENS:
          INT_ATTR (insert_hyphens);
          break;

        case PANGO_ATTR_TEXT_TRANSFORM:
          INT_ATTR (text_transform);
          break;

        case PANGO_ATTR_WORD:
          VOID_ATTR (word);
          break;

        case PANGO_ATTR_SENTENCE:
          VOID_ATTR (sentence);
          break;

        case PANGO_ATTR_BASELINE_SHIFT:
          INT_ATTR (baseline_shift);
          break;

        case PANGO_ATTR_FONT_SCALE:
          INT_ATTR (font_scale);
          break;

        case PANGO_ATTR_SHAPE:
        case PANGO_ATTR_ABSOLUTE_SIZE:
        case PANGO_ATTR_GRAVITY:
        case PANGO_ATTR_GRAVITY_HINT:
        case PANGO_ATTR_FOREGROUND_ALPHA:
        case PANGO_ATTR_BACKGROUND_ALPHA:
          break;

        case PANGO_ATTR_INVALID:
        default:
          g_assert_not_reached ();
          break;
        }
    }

  g_slist_free_full (attrs, (GDestroyNotify)pango_attribute_destroy);

#undef LANGUAGE_ATTR
#undef STRING_ATTR
#undef INT_ATTR
#undef FONT_ATTR
#undef FLOAT_ATTR
#undef RGBA_ATTR
}

static void
sit_text_buffer_insert_with_attributes (SitTextBuffer *buffer,
                                        SitTextIter   *iter,
                                        const char    *text,
                                        PangoAttrList *attributes)
{
  SitTextMark *mark;
  PangoAttrIterator *attr;

  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  if (!attributes)
    {
      sit_text_buffer_insert (buffer, iter, text, -1);
      return;
    }

  /* create mark with right gravity */
  mark = sit_text_buffer_create_mark (buffer, NULL, iter, FALSE);
  attr = pango_attr_list_get_iterator (attributes);

  do
    {
      int start, end;
      int start_offset;
      SitTextIter start_iter;

      pango_attr_iterator_range (attr, &start, &end);

      if (end == G_MAXINT) /* last chunk */
        end = start - 1; /* resulting in -1 to be passed to _insert */

      start_offset = sit_text_iter_get_offset (iter);
      sit_text_buffer_insert (buffer, iter, text + start, end - start);
      sit_text_buffer_get_iter_at_offset (buffer, &start_iter, start_offset);

      insert_tags_for_attributes (buffer, attr, &start_iter, iter);

      sit_text_buffer_get_iter_at_mark (buffer, iter, mark);
    }
  while (pango_attr_iterator_next (attr));

  sit_text_buffer_delete_mark (buffer, mark);
  pango_attr_iterator_destroy (attr);
}

/**
 * sit_text_buffer_insert_markup:
 * @buffer: a `SitTextBuffer`
 * @iter: location to insert the markup
 * @markup: a nul-terminated UTF-8 string containing Pango markup
 * @len: length of @markup in bytes, or -1
 *
 * Inserts the text in @markup at position @iter.
 *
 * @markup will be inserted in its entirety and must be nul-terminated
 * and valid UTF-8. Emits the [signal@Sit.TextBuffer::insert-text] signal,
 * possibly multiple times; insertion actually occurs in the default handler
 * for the signal. @iter will point to the end of the inserted text on return.
 */
void
sit_text_buffer_insert_markup (SitTextBuffer *buffer,
                               SitTextIter   *iter,
                               const char    *markup,
                               int            len)
{
  PangoAttrList *attributes;
  char *text;
  GError *error = NULL;

  if (!pango_parse_markup (markup, len, 0, &attributes, &text, NULL, &error))
    {
      g_warning ("Invalid markup string: %s", error->message);
      g_error_free (error);
      return;
    }

  sit_text_buffer_insert_with_attributes (buffer, iter, text, attributes);

  pango_attr_list_unref (attributes);
  g_free (text);
}

static void
sit_text_buffer_real_undo (SitTextBuffer *buffer)
{
  if (sit_text_history_get_can_undo (buffer->priv->history))
    sit_text_history_undo (buffer->priv->history);
}

static void
sit_text_buffer_real_redo (SitTextBuffer *buffer)
{
  if (sit_text_history_get_can_redo (buffer->priv->history))
    sit_text_history_redo (buffer->priv->history);
}

/**
 * sit_text_buffer_get_can_undo:
 * @buffer: a `SitTextBuffer`
 *
 * Gets whether there is an undoable action in the history.
 *
 * Returns: %TRUE if there is an undoable action
 */
gboolean
sit_text_buffer_get_can_undo (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return sit_text_history_get_can_undo (buffer->priv->history);
}

/**
 * sit_text_buffer_get_can_redo:
 * @buffer: a `SitTextBuffer`
 *
 * Gets whether there is a redoable action in the history.
 *
 * Returns: %TRUE if there is a redoable action
 */
gboolean
sit_text_buffer_get_can_redo (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return sit_text_history_get_can_redo (buffer->priv->history);
}

static void
sit_text_buffer_history_change_state (gpointer funcs_data,
                                      gboolean is_modified,
                                      gboolean can_undo,
                                      gboolean can_redo)
{
  SitTextBuffer *buffer = funcs_data;

  if (buffer->priv->can_undo != can_undo)
    {
      buffer->priv->can_undo = can_undo;
      g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_CAN_UNDO]);
    }

  if (buffer->priv->can_redo != can_redo)
    {
      buffer->priv->can_redo = can_redo;
      g_object_notify_by_pspec (G_OBJECT (buffer), text_buffer_props[PROP_CAN_REDO]);
    }

  if (buffer->priv->modified != is_modified)
    sit_text_buffer_set_modified (buffer, is_modified);
}

static void
sit_text_buffer_history_insert (gpointer    funcs_data,
                                guint       begin,
                                guint       end,
                                const char *text,
                                guint       len)
{
  SitTextBuffer *buffer = funcs_data;
  SitTextIter iter;

  sit_text_buffer_get_iter_at_offset (buffer, &iter, begin);
  sit_text_buffer_insert (buffer, &iter, text, len);
}

static void
sit_text_buffer_history_delete (gpointer    funcs_data,
                                guint       begin,
                                guint       end,
                                const char *expected_text,
                                guint       len)
{
  SitTextBuffer *buffer = funcs_data;
  SitTextIter iter;
  SitTextIter end_iter;

  sit_text_buffer_get_iter_at_offset (buffer, &iter, begin);
  sit_text_buffer_get_iter_at_offset (buffer, &end_iter, end);
  sit_text_buffer_delete (buffer, &iter, &end_iter);
}

static void
sit_text_buffer_history_select (gpointer funcs_data,
                                int      selection_insert,
                                int      selection_bound)
{
  SitTextBuffer *buffer = funcs_data;
  SitTextIter insert;
  SitTextIter bound;

  if (selection_insert == -1 || selection_bound == -1)
    return;

  sit_text_buffer_get_iter_at_offset (buffer, &insert, selection_insert);
  sit_text_buffer_get_iter_at_offset (buffer, &bound, selection_bound);
  sit_text_buffer_select_range (buffer, &insert, &bound);
}

/**
 * sit_text_buffer_undo:
 * @buffer: a `SitTextBuffer`
 *
 * Undoes the last undoable action on the buffer, if there is one.
 */
void
sit_text_buffer_undo (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  if (sit_text_buffer_get_can_undo (buffer))
    g_signal_emit (buffer, signals[UNDO], 0);
}

/**
 * sit_text_buffer_redo:
 * @buffer: a `SitTextBuffer`
 *
 * Redoes the next redoable action on the buffer, if there is one.
 */
void
sit_text_buffer_redo (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  if (sit_text_buffer_get_can_redo (buffer))
    g_signal_emit (buffer, signals[REDO], 0);
}

/**
 * sit_text_buffer_get_enable_undo:
 * @buffer: a `SitTextBuffer`
 *
 * Gets whether the buffer is saving modifications to the buffer
 * to allow for undo and redo actions.
 *
 * See [method@Sit.TextBuffer.begin_irreversible_action] and
 * [method@Sit.TextBuffer.end_irreversible_action] to create
 * changes to the buffer that cannot be undone.
 *
 * Returns: %TRUE if undoing and redoing changes to the buffer is allowed.
 */
gboolean
sit_text_buffer_get_enable_undo (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);

  return sit_text_history_get_enabled (buffer->priv->history);
}

/**
 * sit_text_buffer_set_enable_undo:
 * @buffer: a `SitTextBuffer`
 * @enable_undo: %TRUE to enable undo
 *
 * Sets whether or not to enable undoable actions in the text buffer.
 *
 * Undoable actions in this context are changes to the text content of
 * the buffer. Changes to tags and marks are not tracked.
 *
 * If enabled, the user will be able to undo the last number of actions
 * up to [method@Sit.TextBuffer.get_max_undo_levels].
 *
 * See [method@Sit.TextBuffer.begin_irreversible_action] and
 * [method@Sit.TextBuffer.end_irreversible_action] to create
 * changes to the buffer that cannot be undone.
 */
void
sit_text_buffer_set_enable_undo (SitTextBuffer *buffer,
                                 gboolean       enable_undo)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  if (enable_undo != sit_text_history_get_enabled (buffer->priv->history))
    {
      sit_text_history_set_enabled (buffer->priv->history, enable_undo);
      g_object_notify_by_pspec (G_OBJECT (buffer),
                                text_buffer_props[PROP_ENABLE_UNDO]);
    }
}

/**
 * sit_text_buffer_begin_irreversible_action:
 * @buffer: a `SitTextBuffer`
 *
 * Denotes the beginning of an action that may not be undone.
 *
 * This will cause any previous operations in the undo/redo queue
 * to be cleared.
 *
 * This should be paired with a call to
 * [method@Sit.TextBuffer.end_irreversible_action] after the irreversible
 * action has completed.
 *
 * You may nest calls to sit_text_buffer_begin_irreversible_action()
 * and sit_text_buffer_end_irreversible_action() pairs.
 */
void
sit_text_buffer_begin_irreversible_action (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  sit_text_history_begin_irreversible_action (buffer->priv->history);
}

/**
 * sit_text_buffer_end_irreversible_action:
 * @buffer: a `SitTextBuffer`
 *
 * Denotes the end of an action that may not be undone.
 *
 * This will cause any previous operations in the undo/redo
 * queue to be cleared.
 *
 * This should be called after completing modifications to the
 * text buffer after [method@Sit.TextBuffer.begin_irreversible_action]
 * was called.
 *
 * You may nest calls to sit_text_buffer_begin_irreversible_action()
 * and sit_text_buffer_end_irreversible_action() pairs.
 */
void
sit_text_buffer_end_irreversible_action (SitTextBuffer *buffer)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  sit_text_history_end_irreversible_action (buffer->priv->history);
}

/**
 * sit_text_buffer_get_max_undo_levels:
 * @buffer: a `SitTextBuffer`
 *
 * Gets the maximum number of undo levels to perform.
 *
 * If 0, unlimited undo actions may be performed. Note that this may
 * have a memory usage impact as it requires storing an additional
 * copy of the inserted or removed text within the text buffer.
 *
 * Returns: The max number of undo levels allowed (0 indicates unlimited).
 */
guint
sit_text_buffer_get_max_undo_levels (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), 0);

  return sit_text_history_get_max_undo_levels (buffer->priv->history);
}

/**
 * sit_text_buffer_set_max_undo_levels:
 * @buffer: a `SitTextBuffer`
 * @max_undo_levels: the maximum number of undo actions to perform
 *
 * Sets the maximum number of undo levels to perform.
 *
 * If 0, unlimited undo actions may be performed. Note that this may
 * have a memory usage impact as it requires storing an additional
 * copy of the inserted or removed text within the text buffer.
 */
void
sit_text_buffer_set_max_undo_levels (SitTextBuffer *buffer,
                                     guint          max_undo_levels)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));

  sit_text_history_set_max_undo_levels (buffer->priv->history, max_undo_levels);
}

const char *
sit_justification_to_string (SitJustification just)
{
  switch (just)
    {
    case SIT_JUSTIFY_LEFT:
      return "left";
    case SIT_JUSTIFY_RIGHT:
      return "right";
    case SIT_JUSTIFY_CENTER:
      return "center";
    case SIT_JUSTIFY_FILL:
      return "fill";
    default:
      g_assert_not_reached ();
    }
}

const char *
sit_text_direction_to_string (SitTextDirection direction)
{
  switch (direction)
    {
    case SIT_TEXT_DIR_NONE:
      return "none";
    case SIT_TEXT_DIR_LTR:
      return "ltr";
    case SIT_TEXT_DIR_RTL:
      return "rtl";
    default:
      g_assert_not_reached ();
    }
}

const char *
sit_wrap_mode_to_string (SitWrapMode wrap_mode)
{
  /* Keep these in sync with pango_wrap_mode_to_string() */
  switch (wrap_mode)
    {
    case SIT_WRAP_NONE:
      return "none";
    case SIT_WRAP_CHAR:
      return "char";
    case SIT_WRAP_WORD:
      return "word";
    case SIT_WRAP_WORD_CHAR:
      return "word-char";
    default:
      g_assert_not_reached ();
    }
}

/*< private >
 * sit_text_buffer_add_run_attributes:
 * @buffer: the buffer to serialize
 * @offset: the offset into the text buffer
 * @attributes: a hash table of serialized text attributes
 * @start_offset: (out): the start offset for the attributes run
 * @end_offset: (out): the end offset for the attributes run
 *
 * Serializes the attributes inside a text buffer at the given offset.
 *
 * All attributes are serialized as key/value string pairs inside the
 * provided @attributes dictionary.
 *
 * The serialization format is private to GTK and should not be
 * considered stable.
 */
void
sit_text_buffer_add_run_attributes (SitTextBuffer *buffer,
                                    int            offset,
                                    GHashTable    *attributes,
                                    int           *start_offset,
                                    int           *end_offset)
{
  SitTextIter iter;
  GSList *tags, *temp_tags;
  double scale = 1;
  gboolean val_set = FALSE;

  sit_text_buffer_get_iter_at_offset (buffer, &iter, offset);

  sit_text_iter_forward_to_tag_toggle (&iter, NULL);
  *end_offset = sit_text_iter_get_offset (&iter);

  sit_text_iter_backward_to_tag_toggle (&iter, NULL);
  *start_offset = sit_text_iter_get_offset (&iter);

  sit_text_buffer_get_iter_at_offset (buffer, &iter, offset);

  tags = sit_text_iter_get_tags (&iter);
  tags = g_slist_reverse (tags);

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      PangoStyle style;

      g_object_get (tag,
                    "style-set", &val_set,
                    "style", &style,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("style"),
                             g_strdup (pango_style_to_string (style)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      PangoVariant variant;

      g_object_get (tag,
                    "variant-set", &val_set,
                    "variant", &variant,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("variant"),
                             g_strdup (pango_variant_to_string (variant)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      PangoStretch stretch;

      g_object_get (tag,
                    "stretch-set", &val_set,
                    "stretch", &stretch,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("stretch"),
                             g_strdup (pango_stretch_to_string (stretch)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      SitJustification justification;

      g_object_get (tag,
                    "justification-set", &val_set,
                    "justification", &justification,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("justification"),
                             g_strdup (sit_justification_to_string (justification)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      SitTextDirection direction;

      g_object_get (tag, "direction", &direction, NULL);
      if (direction != SIT_TEXT_DIR_NONE)
        {
          val_set = TRUE;
          g_hash_table_insert (attributes,
                               g_strdup ("direction"),
                               g_strdup (sit_text_direction_to_string (direction)));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      SitWrapMode wrap_mode;

      g_object_get (tag,
                    "wrap-mode-set", &val_set,
                    "wrap-mode", &wrap_mode,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("wrap-mode"),
                             g_strdup (sit_wrap_mode_to_string (wrap_mode)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);

      g_object_get (tag, "foreground-set", &val_set, NULL);
      if (val_set)
        {
          GdkRGBA *rgba;
          char *value;

          g_object_get (tag, "foreground-rgba", &rgba, NULL);
          value = g_strdup_printf ("%u,%u,%u",
                                   (guint) rgba->red * 65535,
                                   (guint) rgba->green * 65535,
                                   (guint) rgba->blue * 65535);
          gdk_rgba_free (rgba);

          g_hash_table_insert (attributes, g_strdup ("fg-color"), value);
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);

      g_object_get (tag, "background-set", &val_set, NULL);
      if (val_set)
        {
          GdkRGBA *rgba;
          char *value;

          g_object_get (tag, "background-rgba", &rgba, NULL);
          value = g_strdup_printf ("%u,%u,%u",
                                   (guint) rgba->red * 65535,
                                   (guint) rgba->green * 65535,
                                   (guint) rgba->blue * 65535);
          gdk_rgba_free (rgba);

          g_hash_table_insert (attributes, g_strdup ("bg-color"), value);
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);

      g_object_get (tag, "family-set", &val_set, NULL);

      if (val_set)
        {
          char *value;
          g_object_get (tag, "family", &value, NULL);

          g_hash_table_insert (attributes, g_strdup ("family-name"), value);
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);

      g_object_get (tag, "language-set", &val_set, NULL);

      if (val_set)
        {
          char *value;
          g_object_get (tag, "language", &value, NULL);
          g_hash_table_insert (attributes, g_strdup ("language"), value);
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int weight;

      g_object_get (tag,
                    "weight-set", &val_set,
                    "weight", &weight,
                    NULL);

      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("weight"),
                               g_strdup_printf ("%d", weight));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  /* scale is special as the effective value is the product
   * of all specified values
   */
  temp_tags = tags;
  while (temp_tags)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      gboolean scale_set;

      g_object_get (tag, "scale-set", &scale_set, NULL);
      if (scale_set)
        {
          double font_scale;
          g_object_get (tag, "scale", &font_scale, NULL);
          val_set = TRUE;
          scale *= font_scale;
        }
      temp_tags = temp_tags->next;
    }
  if (val_set)
    {
      g_hash_table_insert (attributes,
                           g_strdup ("scale"),
                           g_strdup_printf ("%g", scale));
    }
  val_set = FALSE;

 temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int size;

      g_object_get (tag,
                    "size-set", &val_set,
                    "size", &size,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("size"),
                               g_strdup_printf ("%i", size));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      gboolean strikethrough;

      g_object_get (tag,
                    "strikethrough-set", &val_set,
                    "strikethrough", &strikethrough,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("strikethrough"),
                             strikethrough ? g_strdup ("true") : g_strdup ("false"));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      PangoUnderline underline;

      g_object_get (tag,
                    "underline-set", &val_set,
                    "underline", &underline,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("underline"),
                             g_strdup (pango_underline_to_string (underline)));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int rise;

      g_object_get (tag,
                    "rise-set", &val_set,
                    "rise", &rise,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("rise"),
                               g_strdup_printf ("%i", rise));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      gboolean bg_full_height;

      g_object_get (tag,
                    "background-full-height-set", &val_set,
                    "background-full-height", &bg_full_height,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("bg-full-height"),
                             bg_full_height ? g_strdup ("true") : g_strdup ("false"));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int pixels;

      g_object_get (tag,
                    "pixels-inside-wrap-set", &val_set,
                    "pixels-inside-wrap", &pixels,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("pixels-inside-wrap"),
                               g_strdup_printf ("%i", pixels));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int pixels;

      g_object_get (tag,
                    "pixels-below-lines-set", &val_set,
                    "pixels-below-lines", &pixels,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("pixels-below-lines"),
                               g_strdup_printf ("%i", pixels));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int pixels;

      g_object_get (tag,
                    "pixels-above-lines-set", &val_set,
                    "pixels-above-lines", &pixels,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("pixels-above-lines"),
                               g_strdup_printf ("%i", pixels));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      gboolean editable;

      g_object_get (tag,
                    "editable-set", &val_set,
                    "editable", &editable,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("editable"),
                             editable ? g_strdup ("true") : g_strdup ("false"));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      gboolean invisible;

      g_object_get (tag,
                    "invisible-set", &val_set,
                    "invisible", &invisible,
                    NULL);
      if (val_set)
        g_hash_table_insert (attributes,
                             g_strdup ("invisible"),
                             invisible ? g_strdup ("true") : g_strdup ("false"));
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int indent;

      g_object_get (tag,
                    "indent-set", &val_set,
                    "indent", &indent,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("indent"),
                               g_strdup_printf ("%i", indent));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int margin;

      g_object_get (tag,
                    "right-margin-set", &val_set,
                    "right-margin", &margin,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("right-margin"),
                               g_strdup_printf ("%i", margin));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  temp_tags = tags;
  while (temp_tags && !val_set)
    {
      SitTextTag *tag = SIT_TEXT_TAG (temp_tags->data);
      int margin;

      g_object_get (tag,
                    "left-margin-set", &val_set,
                    "left-margin", &margin,
                    NULL);
      if (val_set)
        {
          g_hash_table_insert (attributes,
                               g_strdup ("left-margin"),
                               g_strdup_printf ("%i", margin));
        }
      temp_tags = temp_tags->next;
    }
  val_set = FALSE;

  g_slist_free (tags);
}

static void
clear_commit_func (gpointer data)
{
  CommitFunc *func = data;

  if (func->user_data_destroy)
    func->user_data_destroy (func->user_data);
}

/**
 * sit_text_buffer_add_commit_notify:
 * @buffer: a [type@Sit.TextBuffer]
 * @flags: which notifications should be dispatched to @callback
 * @commit_notify: (scope async) (closure user_data) (destroy destroy): a
 *   [callback@Sit.TextBufferCommitNotify] to call for commit notifications
 * @user_data: closure data for @commit_notify
 * @destroy: a callback to free @user_data when @commit_notify is removed
 *
 * Adds a [callback@Sit.TextBufferCommitNotify] to be called when a change
 * is to be made to the [type@Sit.TextBuffer].
 *
 * Functions are explicitly forbidden from making changes to the
 * [type@Sit.TextBuffer] from this callback. It is intended for tracking
 * changes to the buffer only.
 *
 * It may be advantageous to use [callback@Sit.TextBufferCommitNotify] over
 * connecting to the [signal@Sit.TextBuffer::insert-text] or
 * [signal@Sit.TextBuffer::delete-range] signals to avoid ordering issues with
 * other signal handlers which may further modify the [type@Sit.TextBuffer].
 *
 * Returns: a handler id which may be used to remove the commit notify
 *   callback using [method@Sit.TextBuffer.remove_commit_notify].
 *
 * Since: 4.16
 */
guint
sit_text_buffer_add_commit_notify (SitTextBuffer             *buffer,
                                   SitTextBufferNotifyFlags   flags,
                                   SitTextBufferCommitNotify  commit_notify,
                                   gpointer                   user_data,
                                   GDestroyNotify             destroy)
{
  CommitFunc func;

  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), 0);
  g_return_val_if_fail (buffer->priv->in_commit_notify == FALSE, 0);

  func.callback = commit_notify;
  func.user_data = user_data;
  func.user_data_destroy = destroy;
  func.handler_id = ++buffer->priv->last_commit_handler;
  func.flags = flags;

  if (buffer->priv->commit_funcs == NULL)
    {
      buffer->priv->commit_funcs = g_array_new (FALSE, FALSE, sizeof (CommitFunc));
      g_array_set_clear_func (buffer->priv->commit_funcs, clear_commit_func);
    }

  g_array_append_val (buffer->priv->commit_funcs, func);

  return func.handler_id;
}

/**
 * sit_text_buffer_remove_commit_notify:
 * @buffer: a `SitTextBuffer`
 * @commit_notify_handler: the notify handler identifier returned from
 *   [method@Sit.TextBuffer.add_commit_notify].
 *
 * Removes the `SitTextBufferCommitNotify` handler previously registered
 * with [method@Sit.TextBuffer.add_commit_notify].
 *
 * This may result in the `user_data_destroy` being called that was passed when registering
 * the commit notify functions.
 *
 * Since: 4.16
 */
void
sit_text_buffer_remove_commit_notify (SitTextBuffer *buffer,
                                      guint          commit_notify_handler)
{
  g_return_if_fail (SIT_IS_TEXT_BUFFER (buffer));
  g_return_if_fail (commit_notify_handler > 0);
  g_return_if_fail (buffer->priv->in_commit_notify == FALSE);

  if (buffer->priv->commit_funcs != NULL)
    {
      for (guint i = 0; i < buffer->priv->commit_funcs->len; i++)
        {
          const CommitFunc *func = &g_array_index (buffer->priv->commit_funcs, CommitFunc, i);

          if (func->handler_id == commit_notify_handler)
            {
              g_array_remove_index (buffer->priv->commit_funcs, i);

              if (buffer->priv->commit_funcs->len == 0)
                g_clear_pointer (&buffer->priv->commit_funcs, g_array_unref);

              return;
            }
        }
    }

  g_warning ("No such SitTextBufferCommitNotify matching %u",
             commit_notify_handler);
}

static void
sit_text_buffer_commit_notify (SitTextBuffer            *buffer,
                               SitTextBufferNotifyFlags  flags,
                               guint                     position,
                               guint                     length)
{
  buffer->priv->in_commit_notify = TRUE;

  for (guint i = 0; i < buffer->priv->commit_funcs->len; i++)
    {
      const CommitFunc *func = &g_array_index (buffer->priv->commit_funcs, CommitFunc, i);

      if (func->flags & flags)
        func->callback (buffer, flags, position, length, func->user_data);
    }

  buffer->priv->in_commit_notify = FALSE;
}

GVariant *
sit_text_buffer_save_history (SitTextBuffer *buffer)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), NULL);

  return sit_text_history_save (buffer->priv->history);
}

gboolean
sit_text_buffer_restore_history (SitTextBuffer *buffer,
                                 GVariant      *history)
{
  g_return_val_if_fail (SIT_IS_TEXT_BUFFER (buffer), FALSE);
  g_return_val_if_fail (history != NULL, FALSE);

  return sit_text_history_restore (buffer->priv->history, history);
}
