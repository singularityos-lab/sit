/* GTK - The GIMP Toolkit
 * sittextbuffer.h Copyright (C) 2000 Red Hat, Inc.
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/sittexttagtable.h>
#include <sit/sittextiter.h>
#include <sit/sittextmark.h>
#include <sit/sittextchild.h>

G_BEGIN_DECLS

#define SIT_TYPE_TEXT_BUFFER            (sit_text_buffer_get_type ())
#define SIT_TEXT_BUFFER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_BUFFER, SitTextBuffer))
#define SIT_TEXT_BUFFER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_BUFFER, SitTextBufferClass))
#define SIT_IS_TEXT_BUFFER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_BUFFER))
#define SIT_IS_TEXT_BUFFER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_BUFFER))
#define SIT_TEXT_BUFFER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_BUFFER, SitTextBufferClass))

typedef struct _SitTextBufferPrivate SitTextBufferPrivate;
typedef struct _SitTextBufferClass SitTextBufferClass;

struct _SitTextBuffer
{
  GObject parent_instance;

  SitTextBufferPrivate *priv;
};

/**
 * SitTextBufferCommitNotify:
 * @buffer: the text buffer being notified
 * @flags: the type of commit notification
 * @position: the position of the text operation
 * @length: the length of the text operation in characters
 * @user_data: (closure): user data passed to the callback
 *
 * A notification callback used by [method@Sit.TextBuffer.add_commit_notify].
 *
 * You may not modify the [class@Sit.TextBuffer] from a
 * [callback@Sit.TextBufferCommitNotify] callback and that is enforced
 * by the [class@Sit.TextBuffer] API.
 *
 * [callback@Sit.TextBufferCommitNotify] may be used to be notified about
 * changes to the underlying buffer right before-or-after the changes are
 * committed to the underlying B-Tree. This is useful if you want to observe
 * changes to the buffer without other signal handlers potentially modifying
 * state on the way to the default signal handler.
 *
 * When @flags is `SIT_TEXT_BUFFER_NOTIFY_BEFORE_INSERT`, `position` is set to
 * the offset in characters from the start of the buffer where the insertion
 * will occur. `length` is set to the number of characters to be inserted.  You
 * may not yet retrieve the text until it has been inserted. You may access the
 * text from `SIT_TEXT_BUFFER_NOTIFY_AFTER_INSERT` using
 * [method@Sit.TextBuffer.get_slice].
 *
 * When @flags is `SIT_TEXT_BUFFER_NOTIFY_AFTER_INSERT`, `position` is set to
 * offset in characters where the insertion occurred and `length` is set
 * to the number of characters inserted.
 *
 * When @flags is `SIT_TEXT_BUFFER_NOTIFY_BEFORE_DELETE`, `position` is set to
 * offset in characters where the deletion will occur and `length` is set
 * to the number of characters that will be removed. You may still retrieve
 * the text from this handler using `position` and `length`.
 *
 * When @flags is `SIT_TEXT_BUFFER_NOTIFY_AFTER_DELETE`, `length` is set to
 * zero to denote that the delete-range has already been committed to the
 * underlying B-Tree. You may no longer retrieve the text that has been
 * deleted from the [class@Sit.TextBuffer].
 *
 * Since: 4.16
 */
typedef void (*SitTextBufferCommitNotify) (SitTextBuffer            *buffer,
                                           SitTextBufferNotifyFlags  flags,
                                           guint                     position,
                                           guint                     length,
                                           gpointer                  user_data);

/**
 * SitTextBufferClass:
 * @parent_class: The object class structure needs to be the first.
 * @insert_text: The class handler for the `SitTextBuffer::insert-text` signal.
 * @insert_paintable: The class handler for the `SitTextBuffer::insert-paintable` signal.
 * @insert_child_anchor: The class handler for the `SitTextBuffer::insert-child-anchor` signal.
 * @delete_range: The class handler for the `SitTextBuffer::delete-range` signal.
 * @changed: The class handler for the `SitTextBuffer::changed` signal.
 * @modified_changed: The class handler for the `SitTextBuffer::modified-changed` signal.
 * @mark_set: The class handler for the `SitTextBuffer::mark-set` signal.
 * @mark_deleted: The class handler for the `SitTextBuffer::mark-deleted` signal.
 * @apply_tag: The class handler for the `SitTextBuffer::apply-tag` signal.
 * @remove_tag: The class handler for the `SitTextBuffer::remove-tag` signal.
 * @begin_user_action: The class handler for the `SitTextBuffer::begin-user-action` signal.
 * @end_user_action: The class handler for the `SitTextBuffer::end-user-action` signal.
 * @paste_done: The class handler for the `SitTextBuffer::paste-done` signal.
 * @undo: The class handler for the `SitTextBuffer::undo` signal
 * @redo: The class handler for the `SitTextBuffer::redo` signal
 *
 * The class structure for `SitTextBuffer`.
 */
struct _SitTextBufferClass
{
  GObjectClass parent_class;

  void (* insert_text)            (SitTextBuffer      *buffer,
                                   SitTextIter        *pos,
                                   const char         *new_text,
                                   int                 new_text_length);

  void (* insert_paintable)       (SitTextBuffer      *buffer,
                                   SitTextIter        *iter,
                                   GdkPaintable       *paintable);

  void (* insert_child_anchor)    (SitTextBuffer      *buffer,
                                   SitTextIter        *iter,
                                   SitTextChildAnchor *anchor);

  void (* delete_range)           (SitTextBuffer      *buffer,
                                   SitTextIter        *start,
                                   SitTextIter        *end);

  void (* changed)                (SitTextBuffer      *buffer);

  void (* modified_changed)       (SitTextBuffer      *buffer);

  void (* mark_set)               (SitTextBuffer      *buffer,
                                   const SitTextIter  *location,
                                   SitTextMark        *mark);

  void (* mark_deleted)           (SitTextBuffer      *buffer,
                                   SitTextMark        *mark);

  void (* apply_tag)              (SitTextBuffer      *buffer,
                                   SitTextTag         *tag,
                                   const SitTextIter  *start,
                                   const SitTextIter  *end);

  void (* remove_tag)             (SitTextBuffer      *buffer,
                                   SitTextTag         *tag,
                                   const SitTextIter  *start,
                                   const SitTextIter  *end);

  void (* begin_user_action)      (SitTextBuffer      *buffer);

  void (* end_user_action)        (SitTextBuffer      *buffer);

  void (* paste_done)             (SitTextBuffer      *buffer,
                                   GdkClipboard       *clipboard);
  void (* undo)                   (SitTextBuffer      *buffer);
  void (* redo)                   (SitTextBuffer      *buffer);

  /*< private >*/

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

GDK_AVAILABLE_IN_ALL
GType        sit_text_buffer_get_type       (void) G_GNUC_CONST;



/* table is NULL to create a new one */
GDK_AVAILABLE_IN_ALL
SitTextBuffer *sit_text_buffer_new            (SitTextTagTable *table);
GDK_AVAILABLE_IN_ALL
int            sit_text_buffer_get_line_count (SitTextBuffer   *buffer);
GDK_AVAILABLE_IN_ALL
int            sit_text_buffer_get_char_count (SitTextBuffer   *buffer);


GDK_AVAILABLE_IN_ALL
SitTextTagTable* sit_text_buffer_get_tag_table (SitTextBuffer  *buffer);

/* Delete whole buffer, then insert */
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_set_text          (SitTextBuffer *buffer,
                                        const char    *text,
                                        int            len);

/* Insert into the buffer */
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_insert            (SitTextBuffer *buffer,
                                        SitTextIter   *iter,
                                        const char    *text,
                                        int            len);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_insert_at_cursor  (SitTextBuffer *buffer,
                                        const char    *text,
                                        int            len);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_insert_interactive           (SitTextBuffer *buffer,
                                                       SitTextIter   *iter,
                                                       const char    *text,
                                                       int            len,
                                                       gboolean       default_editable);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_insert_interactive_at_cursor (SitTextBuffer *buffer,
                                                       const char    *text,
                                                       int            len,
                                                       gboolean       default_editable);

GDK_AVAILABLE_IN_ALL
void     sit_text_buffer_insert_range             (SitTextBuffer     *buffer,
                                                   SitTextIter       *iter,
                                                   const SitTextIter *start,
                                                   const SitTextIter *end);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_insert_range_interactive (SitTextBuffer     *buffer,
                                                   SitTextIter       *iter,
                                                   const SitTextIter *start,
                                                   const SitTextIter *end,
                                                   gboolean           default_editable);

GDK_AVAILABLE_IN_ALL
void    sit_text_buffer_insert_with_tags          (SitTextBuffer     *buffer,
                                                   SitTextIter       *iter,
                                                   const char        *text,
                                                   int                len,
                                                   SitTextTag        *first_tag,
                                                   ...) G_GNUC_NULL_TERMINATED;

GDK_AVAILABLE_IN_ALL
void    sit_text_buffer_insert_with_tags_by_name  (SitTextBuffer     *buffer,
                                                   SitTextIter       *iter,
                                                   const char        *text,
                                                   int                len,
                                                   const char        *first_tag_name,
                                                   ...) G_GNUC_NULL_TERMINATED;

GDK_AVAILABLE_IN_ALL
void     sit_text_buffer_insert_markup            (SitTextBuffer     *buffer,
                                                   SitTextIter       *iter,
                                                   const char        *markup,
                                                   int                len);

/* Delete from the buffer */
GDK_AVAILABLE_IN_ALL
void     sit_text_buffer_delete             (SitTextBuffer *buffer,
					     SitTextIter   *start,
					     SitTextIter   *end);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_delete_interactive (SitTextBuffer *buffer,
					     SitTextIter   *start_iter,
					     SitTextIter   *end_iter,
					     gboolean       default_editable);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_backspace          (SitTextBuffer *buffer,
					     SitTextIter   *iter,
					     gboolean       interactive,
					     gboolean       default_editable);

/* Obtain strings from the buffer */
GDK_AVAILABLE_IN_ALL
char           *sit_text_buffer_get_text            (SitTextBuffer     *buffer,
                                                     const SitTextIter *start,
                                                     const SitTextIter *end,
                                                     gboolean           include_hidden_chars);

GDK_AVAILABLE_IN_ALL
char           *sit_text_buffer_get_slice           (SitTextBuffer     *buffer,
                                                     const SitTextIter *start,
                                                     const SitTextIter *end,
                                                     gboolean           include_hidden_chars);

/* Insert a paintable */
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_insert_paintable      (SitTextBuffer *buffer,
                                            SitTextIter   *iter,
                                            GdkPaintable  *paintable);

/* Insert a child anchor */
GDK_AVAILABLE_IN_ALL
void               sit_text_buffer_insert_child_anchor (SitTextBuffer      *buffer,
                                                        SitTextIter        *iter,
                                                        SitTextChildAnchor *anchor);

/* Convenience, create and insert a child anchor */
GDK_AVAILABLE_IN_ALL
SitTextChildAnchor *sit_text_buffer_create_child_anchor (SitTextBuffer *buffer,
                                                         SitTextIter   *iter);

/* Mark manipulation */
GDK_AVAILABLE_IN_ALL
void           sit_text_buffer_add_mark    (SitTextBuffer     *buffer,
                                            SitTextMark       *mark,
                                            const SitTextIter *where);
GDK_AVAILABLE_IN_ALL
SitTextMark   *sit_text_buffer_create_mark (SitTextBuffer     *buffer,
                                            const char        *mark_name,
                                            const SitTextIter *where,
                                            gboolean           left_gravity);
GDK_AVAILABLE_IN_ALL
void           sit_text_buffer_move_mark   (SitTextBuffer     *buffer,
                                            SitTextMark       *mark,
                                            const SitTextIter *where);
GDK_AVAILABLE_IN_ALL
void           sit_text_buffer_delete_mark (SitTextBuffer     *buffer,
                                            SitTextMark       *mark);
GDK_AVAILABLE_IN_ALL
SitTextMark*   sit_text_buffer_get_mark    (SitTextBuffer     *buffer,
                                            const char        *name);

GDK_AVAILABLE_IN_ALL
void sit_text_buffer_move_mark_by_name   (SitTextBuffer     *buffer,
                                          const char        *name,
                                          const SitTextIter *where);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_delete_mark_by_name (SitTextBuffer     *buffer,
                                          const char        *name);

GDK_AVAILABLE_IN_ALL
SitTextMark* sit_text_buffer_get_insert          (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
SitTextMark* sit_text_buffer_get_selection_bound (SitTextBuffer *buffer);

/* efficiently move insert and selection_bound at the same time */
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_place_cursor (SitTextBuffer     *buffer,
                                   const SitTextIter *where);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_select_range (SitTextBuffer     *buffer,
                                   const SitTextIter *ins,
				   const SitTextIter *bound);



/* Tag manipulation */
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_apply_tag             (SitTextBuffer     *buffer,
                                            SitTextTag        *tag,
                                            const SitTextIter *start,
                                            const SitTextIter *end);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_remove_tag            (SitTextBuffer     *buffer,
                                            SitTextTag        *tag,
                                            const SitTextIter *start,
                                            const SitTextIter *end);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_apply_tag_by_name     (SitTextBuffer     *buffer,
                                            const char        *name,
                                            const SitTextIter *start,
                                            const SitTextIter *end);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_remove_tag_by_name    (SitTextBuffer     *buffer,
                                            const char        *name,
                                            const SitTextIter *start,
                                            const SitTextIter *end);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_remove_all_tags       (SitTextBuffer     *buffer,
                                            const SitTextIter *start,
                                            const SitTextIter *end);


/* You can either ignore the return value, or use it to
 * set the attributes of the tag. tag_name can be NULL
 */
GDK_AVAILABLE_IN_ALL
SitTextTag    *sit_text_buffer_create_tag (SitTextBuffer *buffer,
                                           const char    *tag_name,
                                           const char    *first_property_name,
                                           ...);

/* Obtain iterators pointed at various places, then you can move the
 * iterator around using the SitTextIter operators
 */
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_get_iter_at_line_offset (SitTextBuffer *buffer,
                                                  SitTextIter   *iter,
                                                  int            line_number,
                                                  int            char_offset);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_get_iter_at_line_index  (SitTextBuffer *buffer,
                                                  SitTextIter   *iter,
                                                  int            line_number,
                                                  int            byte_index);
GDK_AVAILABLE_IN_ALL
void     sit_text_buffer_get_iter_at_offset      (SitTextBuffer *buffer,
                                                  SitTextIter   *iter,
                                                  int            char_offset);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_buffer_get_iter_at_line        (SitTextBuffer *buffer,
                                                  SitTextIter   *iter,
                                                  int            line_number);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_get_start_iter          (SitTextBuffer *buffer,
                                              SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_get_end_iter            (SitTextBuffer *buffer,
                                              SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_get_bounds              (SitTextBuffer *buffer,
                                              SitTextIter   *start,
                                              SitTextIter   *end);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_get_iter_at_mark        (SitTextBuffer *buffer,
                                              SitTextIter   *iter,
                                              SitTextMark   *mark);

GDK_AVAILABLE_IN_ALL
void sit_text_buffer_get_iter_at_child_anchor (SitTextBuffer      *buffer,
                                               SitTextIter        *iter,
                                               SitTextChildAnchor *anchor);

/* There's no get_first_iter because you just get the iter for
   line or char 0 */

/* Used to keep track of whether the buffer needs saving; anytime the
   buffer contents change, the modified flag is turned on. Whenever
   you save, turn it off. Tags and marks do not affect the modified
   flag, but if you would like them to you can connect a handler to
   the tag/mark signals and call set_modified in your handler */

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_modified            (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_set_modified            (SitTextBuffer *buffer,
                                                         gboolean       setting);

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_has_selection       (SitTextBuffer *buffer);

GDK_AVAILABLE_IN_ALL
void sit_text_buffer_add_selection_clipboard    (SitTextBuffer     *buffer,
						 GdkClipboard      *clipboard);
GDK_AVAILABLE_IN_ALL
void sit_text_buffer_remove_selection_clipboard (SitTextBuffer     *buffer,
						 GdkClipboard      *clipboard);

GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_cut_clipboard           (SitTextBuffer *buffer,
							 GdkClipboard  *clipboard,
                                                         gboolean       default_editable);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_copy_clipboard          (SitTextBuffer *buffer,
							 GdkClipboard  *clipboard);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_paste_clipboard         (SitTextBuffer *buffer,
							 GdkClipboard  *clipboard,
							 SitTextIter   *override_location,
                                                         gboolean       default_editable);

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_selection_bounds    (SitTextBuffer *buffer,
                                                         SitTextIter   *start,
                                                         SitTextIter   *end);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_delete_selection        (SitTextBuffer *buffer,
                                                         gboolean       interactive,
                                                         gboolean       default_editable);

GDK_AVAILABLE_IN_ALL
GdkContentProvider *
                sit_text_buffer_get_selection_content    (SitTextBuffer *buffer);

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_can_undo              (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_can_redo              (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_buffer_get_enable_undo           (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_set_enable_undo           (SitTextBuffer *buffer,
                                                           gboolean       enable_undo);
GDK_AVAILABLE_IN_ALL
guint           sit_text_buffer_get_max_undo_levels       (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_set_max_undo_levels       (SitTextBuffer *buffer,
                                                           guint          max_undo_levels);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_undo                      (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_redo                      (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_begin_irreversible_action (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_end_irreversible_action   (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_begin_user_action         (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_ALL
void            sit_text_buffer_end_user_action           (SitTextBuffer *buffer);
GDK_AVAILABLE_IN_4_16
guint           sit_text_buffer_add_commit_notify         (SitTextBuffer             *buffer,
                                                           SitTextBufferNotifyFlags   flags,
                                                           SitTextBufferCommitNotify  commit_notify,
                                                           gpointer                   user_data,
                                                           GDestroyNotify             destroy);
GDK_AVAILABLE_IN_4_16
void            sit_text_buffer_remove_commit_notify      (SitTextBuffer             *buffer,
                                                           guint                      commit_notify_handler);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextBuffer, g_object_unref)

G_END_DECLS

