/* GTK - The GIMP Toolkit
 * gtktextbtree.h Copyright (C) 2000 Red Hat, Inc.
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

#if 0
#define DEBUG_VALIDATION_AND_SCROLLING
#endif

#ifdef DEBUG_VALIDATION_AND_SCROLLING
#define DV(x) (x)
#else
#define DV(x)
#endif

#include <sit/sittextbuffer.h>
#include <sit/sittexttag.h>
#include <sit/sittextmark.h>
#include <sit/sittextchild.h>
#include <sit/sittextsegmentprivate.h>
#include <sit/sittextiter.h>

G_BEGIN_DECLS

SitTextBTree  *_sit_text_btree_new        (SitTextTagTable *table,
                                           SitTextBuffer   *buffer);
void           _sit_text_btree_ref        (SitTextBTree    *tree);
void           _sit_text_btree_unref      (SitTextBTree    *tree);
SitTextBuffer *_sit_text_btree_get_buffer (SitTextBTree    *tree);


guint _sit_text_btree_get_chars_changed_stamp    (SitTextBTree *tree);
guint _sit_text_btree_get_segments_changed_stamp (SitTextBTree *tree);
void  _sit_text_btree_segments_changed           (SitTextBTree *tree);

gboolean _sit_text_btree_is_end (SitTextBTree       *tree,
                                 SitTextLine        *line,
                                 SitTextLineSegment *seg,
                                 int                 byte_index,
                                 int                 char_offset);

/* Indexable segment mutation */

void _sit_text_btree_delete           (SitTextIter  *start,
                                       SitTextIter  *end);
void _sit_text_btree_insert           (SitTextIter  *iter,
                                       const char   *text,
                                       int           len);
void _sit_text_btree_insert_paintable (SitTextIter  *iter,
                                       GdkPaintable *texture);

void _sit_text_btree_insert_child_anchor (SitTextIter        *iter,
                                          SitTextChildAnchor *anchor);

void _sit_text_btree_unregister_child_anchor (SitTextChildAnchor *anchor);

/* View stuff */
SitTextLine *_sit_text_btree_find_line_by_y    (SitTextBTree      *tree,
                                                gpointer           view_id,
                                                int                ypixel,
                                                int               *line_top_y);
int          _sit_text_btree_find_line_top     (SitTextBTree      *tree,
                                                SitTextLine       *line,
                                                gpointer           view_id);
void         _sit_text_btree_add_view          (SitTextBTree      *tree,
                                                SitTextLayout     *layout);
void         _sit_text_btree_remove_view       (SitTextBTree      *tree,
                                                gpointer           view_id);
void         _sit_text_btree_invalidate_region (SitTextBTree      *tree,
                                                const SitTextIter *start,
                                                const SitTextIter *end,
                                                gboolean           cursors_only);
void         _sit_text_btree_get_view_size     (SitTextBTree      *tree,
                                                gpointer           view_id,
                                                int               *width,
                                                int               *height);
gboolean     _sit_text_btree_is_valid          (SitTextBTree      *tree,
                                                gpointer           view_id);
gboolean     _sit_text_btree_validate          (SitTextBTree      *tree,
                                                gpointer           view_id,
                                                int                max_pixels,
                                                int               *y,
                                                int               *old_height,
                                                int               *new_height);
void         _sit_text_btree_validate_line     (SitTextBTree      *tree,
                                                SitTextLine       *line,
                                                gpointer           view_id);

/* Tag */

void _sit_text_btree_tag (const SitTextIter *start,
                          const SitTextIter *end,
                          SitTextTag        *tag,
                          gboolean           apply);

/* "Getters" */

SitTextLine * _sit_text_btree_get_line          (SitTextBTree      *tree,
                                                 int                line_number,
                                                 int               *real_line_number);
SitTextLine * _sit_text_btree_get_line_no_last  (SitTextBTree      *tree,
                                                 int                line_number,
                                                 int               *real_line_number);
SitTextLine * _sit_text_btree_get_end_iter_line (SitTextBTree      *tree);
SitTextLine * _sit_text_btree_get_line_at_char  (SitTextBTree      *tree,
                                                 int                char_index,
                                                 int               *line_start_index,
                                                 int               *real_char_index);
GPtrArray    * _sit_text_btree_get_tags          (const SitTextIter *iter);
char         *_sit_text_btree_get_text          (const SitTextIter *start,
                                                 const SitTextIter *end,
                                                 gboolean           include_hidden,
                                                 gboolean           include_nonchars);
int           _sit_text_btree_line_count        (SitTextBTree      *tree);
int           _sit_text_btree_char_count        (SitTextBTree      *tree);
gboolean      _sit_text_btree_char_is_invisible (const SitTextIter *iter);



/* Get iterators (these are implemented in sittextiter.c) */
void     _sit_text_btree_get_iter_at_char         (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   int                 char_index);
void     _sit_text_btree_get_iter_at_line_char    (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   int                 line_number,
                                                   int                 char_index);
void     _sit_text_btree_get_iter_at_line_byte    (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   int                 line_number,
                                                   int                 byte_index);
gboolean _sit_text_btree_get_iter_from_string     (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   const char         *string);
gboolean _sit_text_btree_get_iter_at_mark_name    (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   const char         *mark_name);
void     _sit_text_btree_get_iter_at_mark         (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   SitTextMark        *mark);
void     _sit_text_btree_get_iter_at_paintable    (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   SitTextLineSegment *seg);
void     _sit_text_btree_get_end_iter             (SitTextBTree       *tree,
                                                   SitTextIter        *iter);
void     _sit_text_btree_get_iter_at_line         (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   SitTextLine        *line,
                                                   int                 byte_offset);
void     _sit_text_btree_get_iter_at_line_ptr_char (SitTextBTree       *tree,
                                                    SitTextIter        *iter,
                                                    SitTextLine        *line,
                                                    int                 char_offset);
gboolean _sit_text_btree_get_iter_at_first_toggle (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   SitTextTag         *tag);
gboolean _sit_text_btree_get_iter_at_last_toggle  (SitTextBTree       *tree,
                                                   SitTextIter        *iter,
                                                   SitTextTag         *tag);

void     _sit_text_btree_get_iter_at_child_anchor  (SitTextBTree       *tree,
                                                    SitTextIter        *iter,
                                                    SitTextChildAnchor *anchor);



/* Manipulate marks */
SitTextMark        *_sit_text_btree_set_mark                (SitTextBTree       *tree,
                                                             SitTextMark         *existing_mark,
                                                             const char         *name,
                                                             gboolean            left_gravity,
                                                             const SitTextIter  *index,
                                                             gboolean           should_exist);
void                _sit_text_btree_remove_mark_by_name     (SitTextBTree       *tree,
                                                             const char         *name);
void                _sit_text_btree_remove_mark             (SitTextBTree       *tree,
                                                             SitTextMark        *segment);
gboolean            _sit_text_btree_get_selection_bounds    (SitTextBTree       *tree,
                                                             SitTextIter        *start,
                                                             SitTextIter        *end);
void                _sit_text_btree_place_cursor            (SitTextBTree       *tree,
                                                             const SitTextIter  *where);
void                _sit_text_btree_select_range            (SitTextBTree       *tree,
                                                             const SitTextIter  *ins,
							     const SitTextIter  *bound);
gboolean            _sit_text_btree_mark_is_insert          (SitTextBTree       *tree,
                                                             SitTextMark        *segment);
gboolean            _sit_text_btree_mark_is_selection_bound (SitTextBTree       *tree,
                                                             SitTextMark        *segment);
SitTextMark        *_sit_text_btree_get_insert		    (SitTextBTree       *tree);
SitTextMark        *_sit_text_btree_get_selection_bound	    (SitTextBTree       *tree);
SitTextMark        *_sit_text_btree_get_mark_by_name        (SitTextBTree       *tree,
                                                             const char         *name);
SitTextLine *       _sit_text_btree_first_could_contain_tag (SitTextBTree       *tree,
                                                             SitTextTag         *tag);
SitTextLine *       _sit_text_btree_last_could_contain_tag  (SitTextBTree       *tree,
                                                             SitTextTag         *tag);

/* Lines */

/* Chunk of data associated with a line; views can use this to store
   info at the line. They should "subclass" the header struct here. */
struct _SitTextLineData {
  gpointer view_id;
  SitTextLineData *next;
  int height;
  int top_ink : 16;
  int bottom_ink : 16;
  signed int width : 24;
  guint valid : 8;		/* Actually a boolean */
};

/*
 * The data structure below defines a single line of text (from newline
 * to newline, not necessarily what appears on one line of the screen).
 *
 * You can consider this line a "paragraph" also
 */

struct _SitTextLine {
  SitTextBTreeNode *parent;             /* Pointer to parent node containing
                                         * line. */
  SitTextLine *next;            /* Next in linked list of lines with
                                 * same parent node in B-tree.  NULL
                                 * means end of list. */
  SitTextLineSegment *segments; /* First in ordered list of segments
                                 * that make up the line. */
  SitTextLineData *views;      /* data stored here by views */
  guchar dir_strong;                /* BiDi algo dir of line */
  guchar dir_propagated_back;       /* BiDi algo dir of next line */
  guchar dir_propagated_forward;    /* BiDi algo dir of prev line */
};


int                 _sit_text_line_get_number                 (SitTextLine         *line);
gboolean            _sit_text_line_char_has_tag               (SitTextLine         *line,
                                                               SitTextBTree        *tree,
                                                               int                  char_in_line,
                                                               SitTextTag          *tag);
gboolean            _sit_text_line_byte_has_tag               (SitTextLine         *line,
                                                               SitTextBTree        *tree,
                                                               int                  byte_in_line,
                                                               SitTextTag          *tag);
gboolean            _sit_text_line_is_last                    (SitTextLine         *line,
                                                               SitTextBTree        *tree);
gboolean            _sit_text_line_contains_end_iter          (SitTextLine         *line,
                                                               SitTextBTree        *tree);
SitTextLine *       _sit_text_line_next                       (SitTextLine         *line);
SitTextLine *       _sit_text_line_next_excluding_last        (SitTextLine         *line);
SitTextLine *       _sit_text_line_previous                   (SitTextLine         *line);
void                _sit_text_line_add_data                   (SitTextLine         *line,
                                                               SitTextLineData     *data);
gpointer            _sit_text_line_remove_data                (SitTextLine         *line,
                                                               gpointer             view_id);
gpointer            _sit_text_line_get_data                   (SitTextLine         *line,
                                                               gpointer             view_id);
void                _sit_text_line_invalidate_wrap            (SitTextLine         *line,
                                                               SitTextLineData     *ld);
int                 _sit_text_line_char_count                 (SitTextLine         *line);
int                 _sit_text_line_byte_count                 (SitTextLine         *line);
int                 _sit_text_line_char_index                 (SitTextLine         *line);
SitTextLineSegment *_sit_text_line_byte_to_segment            (SitTextLine         *line,
                                                               int                  byte_offset,
                                                               int                 *seg_offset);
SitTextLineSegment *_sit_text_line_char_to_segment            (SitTextLine         *line,
                                                               int                  char_offset,
                                                               int                 *seg_offset);
gboolean            _sit_text_line_byte_locate                (SitTextLine         *line,
                                                               int                  byte_offset,
                                                               SitTextLineSegment **segment,
                                                               SitTextLineSegment **any_segment,
                                                               int                 *seg_byte_offset,
                                                               int                 *line_byte_offset);
gboolean            _sit_text_line_char_locate                (SitTextLine         *line,
                                                               int                  char_offset,
                                                               SitTextLineSegment **segment,
                                                               SitTextLineSegment **any_segment,
                                                               int                 *seg_char_offset,
                                                               int                 *line_char_offset);
void                _sit_text_line_byte_to_char_offsets       (SitTextLine         *line,
                                                               int                  byte_offset,
                                                               int                 *line_char_offset,
                                                               int                 *seg_char_offset);
void                _sit_text_line_char_to_byte_offsets       (SitTextLine         *line,
                                                               int                  char_offset,
                                                               int                 *line_byte_offset,
                                                               int                 *seg_byte_offset);
SitTextLineSegment *_sit_text_line_byte_to_any_segment        (SitTextLine         *line,
                                                               int                  byte_offset,
                                                               int                 *seg_offset);
SitTextLineSegment *_sit_text_line_char_to_any_segment        (SitTextLine         *line,
                                                               int                  char_offset,
                                                               int                 *seg_offset);
int                 _sit_text_line_byte_to_char               (SitTextLine         *line,
                                                               int                  byte_offset);
int                 _sit_text_line_char_to_byte               (SitTextLine         *line,
                                                               int                  char_offset);
SitTextLine    *    _sit_text_line_next_could_contain_tag     (SitTextLine         *line,
                                                               SitTextBTree        *tree,
                                                               SitTextTag          *tag);
SitTextLine    *    _sit_text_line_previous_could_contain_tag (SitTextLine         *line,
                                                               SitTextBTree        *tree,
                                                               SitTextTag          *tag);

SitTextLineData    *_sit_text_line_data_new                   (SitTextLayout     *layout,
                                                               SitTextLine       *line);

/* Debug */
void _sit_text_btree_check (SitTextBTree *tree);
void _sit_text_btree_spew (SitTextBTree *tree);
extern gboolean _sit_text_view_debug_btree;

/* ignore, exported only for sittextsegment.c */
void _sit_toggle_segment_check_func (SitTextLineSegment *segPtr,
                                     SitTextLine        *line);
void _sit_change_node_toggle_count  (SitTextBTreeNode   *node,
                                     SitTextTagInfo     *info,
                                     int                 delta);

/* for sittextmark.c */
void _sit_text_btree_release_mark_segment (SitTextBTree       *tree,
                                           SitTextLineSegment *segment);

/* for coordination with the tag table */
void _sit_text_btree_notify_will_remove_tag (SitTextBTree *tree,
                                             SitTextTag   *tag);

G_END_DECLS



