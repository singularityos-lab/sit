/* GTK - The GIMP Toolkit
 * sittextiter.h Copyright (C) 2000 Red Hat, Inc.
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

#include <sit/sittextchild.h>
#include <sit/sittexttag.h>

G_BEGIN_DECLS

/**
 * SitTextSearchFlags:
 * @SIT_TEXT_SEARCH_VISIBLE_ONLY: Search only visible data. A search match may
 * have invisible text interspersed.
 * @SIT_TEXT_SEARCH_TEXT_ONLY: Search only text. A match may have paintables or
 * child widgets mixed inside the matched range.
 * @SIT_TEXT_SEARCH_CASE_INSENSITIVE: The text will be matched regardless of
 * what case it is in.
 *
 * Flags affecting how a search is done.
 *
 * If neither `SIT_TEXT_SEARCH_VISIBLE_ONLY` nor `SIT_TEXT_SEARCH_TEXT_ONLY`
 * are enabled, the match must be exact; the special 0xFFFC character will
 * match embedded paintables or child widgets.
 */
typedef enum {
  SIT_TEXT_SEARCH_VISIBLE_ONLY     = 1 << 0,
  SIT_TEXT_SEARCH_TEXT_ONLY        = 1 << 1,
  SIT_TEXT_SEARCH_CASE_INSENSITIVE = 1 << 2
  /* Possible future plans: SEARCH_REGEXP */
} SitTextSearchFlags;

/*
 * Iter: represents a location in the text. Becomes invalid if the
 * characters/pixmaps/widgets (indexable objects) in the text buffer
 * are changed.
 */

typedef struct _SitTextBuffer SitTextBuffer;

#define SIT_TYPE_TEXT_ITER     (sit_text_iter_get_type ())

struct _SitTextIter {
  /* SitTextIter is an opaque datatype; ignore all these fields.
   * Initialize the iter with sit_text_buffer_get_iter_*
   * functions
   */
  /*< private >*/
  gpointer dummy1;
  gpointer dummy2;
  int dummy3;
  int dummy4;
  int dummy5;
  int dummy6;
  int dummy7;
  int dummy8;
  gpointer dummy9;
  gpointer dummy10;
  int dummy11;
  int dummy12;
  /* padding */
  int dummy13;
  gpointer dummy14;
};


/* This is primarily intended for language bindings that want to avoid
   a "buffer" argument to text insertions, deletions, etc. */
GDK_AVAILABLE_IN_ALL
SitTextBuffer *sit_text_iter_get_buffer (const SitTextIter *iter);

/*
 * Life cycle
 */

GDK_AVAILABLE_IN_ALL
SitTextIter *sit_text_iter_copy     (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
void         sit_text_iter_free     (SitTextIter       *iter);
GDK_AVAILABLE_IN_ALL
void         sit_text_iter_assign   (SitTextIter       *iter,
                                     const SitTextIter *other);

GDK_AVAILABLE_IN_ALL
GType        sit_text_iter_get_type (void) G_GNUC_CONST;

/*
 * Convert to different kinds of index
 */

GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_offset      (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_line        (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_line_offset (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_line_index  (const SitTextIter *iter);

GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_visible_line_offset (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
int sit_text_iter_get_visible_line_index (const SitTextIter *iter);


/*
 * “Dereference” operators
 */
GDK_AVAILABLE_IN_ALL
gunichar sit_text_iter_get_char          (const SitTextIter  *iter);

/* includes the 0xFFFC char for pixmaps/widgets, so char offsets
 * into the returned string map properly into buffer char offsets
 */
GDK_AVAILABLE_IN_ALL
char    *sit_text_iter_get_slice         (const SitTextIter  *start,
                                          const SitTextIter  *end);

/* includes only text, no 0xFFFC */
GDK_AVAILABLE_IN_ALL
char    *sit_text_iter_get_text          (const SitTextIter  *start,
                                          const SitTextIter  *end);
/* exclude invisible chars */
GDK_AVAILABLE_IN_ALL
char    *sit_text_iter_get_visible_slice (const SitTextIter  *start,
                                          const SitTextIter  *end);
GDK_AVAILABLE_IN_ALL
char    *sit_text_iter_get_visible_text  (const SitTextIter  *start,
                                          const SitTextIter  *end);

GDK_AVAILABLE_IN_ALL
GdkPaintable *sit_text_iter_get_paintable (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
GSList      *sit_text_iter_get_marks      (const SitTextIter *iter);

GDK_AVAILABLE_IN_ALL
SitTextChildAnchor* sit_text_iter_get_child_anchor (const SitTextIter *iter);

/* Return list of tags toggled at this point (toggled_on determines
 * whether the list is of on-toggles or off-toggles)
 */
GDK_AVAILABLE_IN_ALL
GSList  *sit_text_iter_get_toggled_tags  (const SitTextIter  *iter,
                                          gboolean            toggled_on);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_starts_tag        (const SitTextIter  *iter,
                                          SitTextTag         *tag);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_ends_tag          (const SitTextIter  *iter,
                                          SitTextTag         *tag);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_toggles_tag       (const SitTextIter  *iter,
                                          SitTextTag         *tag);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_has_tag           (const SitTextIter   *iter,
                                          SitTextTag          *tag);
GDK_AVAILABLE_IN_ALL
GSList  *sit_text_iter_get_tags          (const SitTextIter   *iter);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_editable          (const SitTextIter   *iter,
                                          gboolean             default_setting);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_can_insert        (const SitTextIter   *iter,
                                          gboolean             default_editability);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_starts_word        (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_ends_word          (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_inside_word        (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_starts_sentence    (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_ends_sentence      (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_inside_sentence    (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_starts_line        (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_ends_line          (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_is_cursor_position (const SitTextIter   *iter);

GDK_AVAILABLE_IN_ALL
int      sit_text_iter_get_chars_in_line (const SitTextIter   *iter);
GDK_AVAILABLE_IN_ALL
int      sit_text_iter_get_bytes_in_line (const SitTextIter   *iter);

GDK_AVAILABLE_IN_ALL
PangoLanguage* sit_text_iter_get_language   (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_iter_is_end         (const SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean       sit_text_iter_is_start       (const SitTextIter *iter);

/*
 * Moving around the buffer
 */

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_char         (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_char        (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_chars        (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_chars       (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_line         (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_line        (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_lines        (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_lines       (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_word_end     (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_word_start  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_word_ends    (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_word_starts (SitTextIter *iter,
                                             int          count);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_line   (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_line  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_lines  (SitTextIter *iter,
                                               int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_lines (SitTextIter *iter,
                                               int          count);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_word_end     (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_word_start  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_word_ends    (SitTextIter *iter,
                                             int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_word_starts (SitTextIter *iter,
                                             int          count);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_sentence_end     (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_sentence_start  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_sentence_ends    (SitTextIter *iter,
                                                 int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_sentence_starts (SitTextIter *iter,
                                                 int          count);
/* cursor positions are almost equivalent to chars, but not quite;
 * in some languages, you can’t put the cursor between certain
 * chars. Also, you can’t put the cursor between \r\n at the end
 * of a line.
 */
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_cursor_position   (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_cursor_position  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_cursor_positions  (SitTextIter *iter,
                                                  int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_cursor_positions (SitTextIter *iter,
                                                  int          count);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_cursor_position   (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_cursor_position  (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_visible_cursor_positions  (SitTextIter *iter,
                                                          int          count);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_visible_cursor_positions (SitTextIter *iter,
                                                          int          count);

GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_offset         (SitTextIter *iter,
                                           int          char_offset);
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_line           (SitTextIter *iter,
                                           int          line_number);
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_line_offset    (SitTextIter *iter,
                                           int          char_on_line);
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_line_index     (SitTextIter *iter,
                                           int          byte_on_line);
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_forward_to_end     (SitTextIter *iter);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_to_line_end (SitTextIter *iter);

GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_visible_line_offset (SitTextIter *iter,
                                                int          char_on_line);
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_set_visible_line_index  (SitTextIter *iter,
                                                int          byte_on_line);

/* returns TRUE if a toggle was found; NULL for the tag pointer
 * means “any tag toggle”, otherwise the next toggle of the
 * specified tag is located.
 */
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_to_tag_toggle (SitTextIter *iter,
                                              SitTextTag  *tag);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_to_tag_toggle (SitTextIter *iter,
                                               SitTextTag  *tag);

/**
 * SitTextCharPredicate:
 * @ch: a Unicode code point
 * @user_data: data passed to the callback
 *
 * The predicate function used by sit_text_iter_forward_find_char() and
 * sit_text_iter_backward_find_char().
 *
 * Returns: %TRUE if the predicate is satisfied, and the iteration should
 *   stop, and %FALSE otherwise
 */
typedef gboolean (* SitTextCharPredicate) (gunichar ch, gpointer user_data);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_find_char  (SitTextIter          *iter,
                                           SitTextCharPredicate  pred,
                                           gpointer              user_data,
                                           const SitTextIter    *limit);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_find_char (SitTextIter          *iter,
                                           SitTextCharPredicate  pred,
                                           gpointer              user_data,
                                           const SitTextIter    *limit);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_forward_search  (const SitTextIter *iter,
                                        const char        *str,
                                        SitTextSearchFlags flags,
                                        SitTextIter       *match_start,
                                        SitTextIter       *match_end,
                                        const SitTextIter *limit);

GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_backward_search (const SitTextIter *iter,
                                        const char        *str,
                                        SitTextSearchFlags flags,
                                        SitTextIter       *match_start,
                                        SitTextIter       *match_end,
                                        const SitTextIter *limit);

/*
 * Comparisons
 */
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_equal           (const SitTextIter *lhs,
                                        const SitTextIter *rhs);
GDK_AVAILABLE_IN_ALL
int      sit_text_iter_compare         (const SitTextIter *lhs,
                                        const SitTextIter *rhs);
GDK_AVAILABLE_IN_ALL
gboolean sit_text_iter_in_range        (const SitTextIter *iter,
                                        const SitTextIter *start,
                                        const SitTextIter *end);

/* Put these two in ascending order */
GDK_AVAILABLE_IN_ALL
void     sit_text_iter_order           (SitTextIter *first,
                                        SitTextIter *second);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextIter, sit_text_iter_free)

G_END_DECLS

