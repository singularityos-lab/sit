/* GTK - The GIMP Toolkit
 * gtktextlayout.h
 *
 * Copyright (c) 1992-1994 The Regents of the University of California.
 * Copyright (c) 1994-1997 Sun Microsystems, Inc.
 * Copyright (c) 2000 Red Hat, Inc.
 * Tk->Sit port by Havoc Pennington
 * Pango support by Owen Taylor
 *
 * This file can be used under your choice of two licenses, the LGPL
 * and the original Tk license.
 *
 * LGPL:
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
 *
 * Original Tk license:
 *
 * This software is copyrighted by the Regents of the University of
 * California, Sun Microsystems, Inc., and other parties.  The
 * following terms apply to all files associated with the software
 * unless explicitly disclaimed in individual files.
 *
 * The authors hereby grant permission to use, copy, modify,
 * distribute, and license this software and its documentation for any
 * purpose, provided that existing copyright notices are retained in
 * all copies and that this notice is included verbatim in any
 * distributions. No written agreement, license, or royalty fee is
 * required for any of the authorized uses.  Modifications to this
 * software may be copyrighted by their authors and need not follow
 * the licensing terms described here, provided that the new terms are
 * clearly indicated on the first page of each file where they apply.
 *
 * IN NO EVENT SHALL THE AUTHORS OR DISTRIBUTORS BE LIABLE TO ANY
 * PARTY FOR DIRECT, INDIRECT, SPECIAL, INCIDENTAL, OR CONSEQUENTIAL
 * DAMAGES ARISING OUT OF THE USE OF THIS SOFTWARE, ITS DOCUMENTATION,
 * OR ANY DERIVATIVES THEREOF, EVEN IF THE AUTHORS HAVE BEEN ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * THE AUTHORS AND DISTRIBUTORS SPECIFICALLY DISCLAIM ANY WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, AND
 * NON-INFRINGEMENT.  THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS,
 * AND THE AUTHORS AND DISTRIBUTORS HAVE NO OBLIGATION TO PROVIDE
 * MAINTENANCE, SUPPORT, UPDATES, ENHANCEMENTS, OR MODIFICATIONS.
 *
 * GOVERNMENT USE: If you are acquiring this software on behalf of the
 * U.S. government, the Government shall have only "Restricted Rights"
 * in the software and related documentation as defined in the Federal
 * Acquisition Regulations (FARs) in Clause 52.227.19 (c) (2).  If you
 * are acquiring the software on behalf of the Department of Defense,
 * the software shall be classified as "Commercial Computer Software"
 * and the Government shall have only "Restricted Rights" as defined
 * in Clause 252.227-7013 (c) (1) of DFARs.  Notwithstanding the
 * foregoing, the authors grant the U.S. Government and others acting
 * in its behalf permission to use and distribute the software in
 * accordance with the terms specified in this license.
 *
 */
/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#include <sit/sit.h>
#include <sit/sittextattributesprivate.h>

G_BEGIN_DECLS

/* forward declarations that have to be here to avoid including
 * gtktextbtree.h
 */
typedef struct _SitTextLine     SitTextLine;
typedef struct _SitTextLineData SitTextLineData;

#define SIT_TYPE_TEXT_LAYOUT             (sit_text_layout_get_type ())
#define SIT_TEXT_LAYOUT(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_LAYOUT, SitTextLayout))
#define SIT_TEXT_LAYOUT_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TEXT_LAYOUT, SitTextLayoutClass))
#define SIT_IS_TEXT_LAYOUT(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_LAYOUT))
#define SIT_IS_TEXT_LAYOUT_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TEXT_LAYOUT))
#define SIT_TEXT_LAYOUT_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TEXT_LAYOUT, SitTextLayoutClass))

typedef struct _SitTextLayout         SitTextLayout;
typedef struct _SitTextLayoutClass    SitTextLayoutClass;
typedef struct _SitTextLineDisplay    SitTextLineDisplay;
typedef struct _SitTextAttrAppearance SitTextAttrAppearance;

struct _SitTextLayout
{
  GObject parent_instance;

  /* width of the display area on-screen,
   * i.e. pixels we should wrap to fit inside. */
  int screen_width;

  /* width/height of the total logical area being laid out */
  int width;
  int height;

  int left_padding;
  int right_padding;

  SitTextBuffer *buffer;

  /* Default style used if no tags override it */
  SitTextAttributes *default_style;

  /* Pango contexts used for creating layouts */
  PangoContext *ltr_context;
  PangoContext *rtl_context;

  /* Whether to show the insertion cursor */
  guint cursor_visible : 1;

  /* For what SitTextDirection to draw cursor SIT_TEXT_DIR_NONE -
   * means draw both cursors.
   */
  guint cursor_direction : 2;

  /* The default direction is used for alignment when
     there are no strong characters.
  */
  guint default_direction : 2;

  guint overwrite_mode : 1;

  /* The preedit string and attributes, if any */

  char *preedit_string;
  PangoAttrList *preedit_attrs;
  int preedit_len;
  int preedit_cursor;
};

struct _SitTextLayoutClass
{
  GObjectClass parent_class;
};

struct _SitTextAttrAppearance
{
  PangoAttribute attr;
  SitTextAppearance appearance;
};

typedef struct _CursorPosition CursorPosition;
struct _CursorPosition {
  int pos;
  guint is_insert          : 1;
  guint is_selection_bound : 1;
};

struct _SitTextLineDisplay
{
  PangoLayout *layout;

  GskRenderNode *node;

  GArray *cursors;      /* indexes of cursors in the PangoLayout, and mark names */

  /* GSequenceIter backpointer for use within cache */
  GSequenceIter *cache_iter;

  /* GQueue link for use in MRU to help cull cache */
  GList          mru_link;

  SitTextDirection direction;

  int width;                   /* Width of layout */
  int total_width;             /* width - margins, if no width set on layout, if width set on layout, -1 */
  int height;
  /* Amount layout is shifted from left edge - this is the left margin
   * plus any other factors, such as alignment or indentation.
   */
  int x_offset;
  int left_margin;
  int right_margin;
  int top_margin;
  int bottom_margin;
  int insert_index;		/* Byte index of insert cursor within para or -1 */

  SitTextLine *line;

  GdkRectangle block_cursor;

  guint cursors_invalid : 1;
  guint has_block_cursor : 1;
  guint cursor_at_line_end : 1;
  guint size_only : 1;
  guint pg_bg_rgba_set : 1;
  guint has_children : 1;

  GdkRGBA pg_bg_rgba;
};

#ifdef SIT_COMPILATION
extern G_GNUC_INTERNAL PangoAttrType sit_text_attr_appearance_type;
#endif

GType         sit_text_layout_get_type    (void) G_GNUC_CONST;

SitTextLayout*     sit_text_layout_new                   (void);
void               sit_text_layout_set_buffer            (SitTextLayout     *layout,
							  SitTextBuffer     *buffer);
SitTextBuffer     *sit_text_layout_get_buffer            (SitTextLayout     *layout);
void               sit_text_layout_set_default_style     (SitTextLayout     *layout,
							  SitTextAttributes *values);
void               sit_text_layout_set_contexts          (SitTextLayout     *layout,
							  PangoContext      *ltr_context,
							  PangoContext      *rtl_context);
void               sit_text_layout_set_cursor_direction  (SitTextLayout     *layout,
                                                          SitTextDirection   direction);
void		   sit_text_layout_set_overwrite_mode	 (SitTextLayout     *layout,
							  gboolean           overwrite);
void               sit_text_layout_set_default_direction (SitTextLayout     *layout,
							   SitTextDirection default_dir);
void               sit_text_layout_default_style_changed (SitTextLayout     *layout);

void sit_text_layout_set_screen_width       (SitTextLayout     *layout,
                                             int                width);
void sit_text_layout_set_preedit_string     (SitTextLayout     *layout,
 					     const char        *preedit_string,
 					     PangoAttrList     *preedit_attrs,
 					     int                cursor_pos);

void     sit_text_layout_set_cursor_visible (SitTextLayout     *layout,
                                             gboolean           cursor_visible);
gboolean sit_text_layout_get_cursor_visible (SitTextLayout     *layout);

void    sit_text_layout_get_size  (SitTextLayout  *layout,
                                   int            *width,
                                   int            *height);

void sit_text_layout_wrap_loop_start (SitTextLayout *layout);
void sit_text_layout_wrap_loop_end   (SitTextLayout *layout);

SitTextLineDisplay* sit_text_layout_get_line_display  (SitTextLayout      *layout,
                                                       SitTextLine        *line,
                                                       gboolean            size_only);

SitTextLineDisplay *sit_text_line_display_ref         (SitTextLineDisplay       *display);
void                sit_text_line_display_unref       (SitTextLineDisplay       *display);
int                 sit_text_line_display_compare     (const SitTextLineDisplay *display1,
                                                       const SitTextLineDisplay *display2,
                                                       SitTextLayout            *layout);

void sit_text_layout_get_line_at_y     (SitTextLayout     *layout,
                                        SitTextIter       *target_iter,
                                        int                y,
                                        int               *line_top);
gboolean sit_text_layout_get_iter_at_pixel (SitTextLayout     *layout,
                                            SitTextIter       *iter,
                                            int                x,
                                            int                y);
gboolean sit_text_layout_get_iter_at_position (SitTextLayout     *layout,
                                               SitTextIter       *iter,
                                               int               *trailing,
                                               int                x,
                                               int                y);
void sit_text_layout_invalidate        (SitTextLayout     *layout,
                                        const SitTextIter *start,
                                        const SitTextIter *end);
void sit_text_layout_invalidate_cursors(SitTextLayout     *layout,
                                        const SitTextIter *start,
                                        const SitTextIter *end);
void sit_text_layout_invalidate_selection (SitTextLayout  *layout);
void sit_text_layout_free_line_data    (SitTextLayout     *layout,
                                        SitTextLine       *line,
                                        SitTextLineData   *line_data);

gboolean sit_text_layout_is_valid        (SitTextLayout *layout);
void     sit_text_layout_validate_yrange (SitTextLayout *layout,
                                          SitTextIter   *anchor_line,
                                          int            y0_,
                                          int            y1_);
void     sit_text_layout_validate        (SitTextLayout *layout,
                                          int            max_pixels);

SitTextLineData* sit_text_layout_wrap  (SitTextLayout   *layout,
                                        SitTextLine     *line,
                                        SitTextLineData *line_data);
void     sit_text_layout_changed              (SitTextLayout     *layout,
                                               int                y,
                                               int                old_height,
                                               int                new_height);
void     sit_text_layout_cursors_changed      (SitTextLayout     *layout,
                                               int                y,
                                               int                old_height,
                                               int                new_height);
void     sit_text_layout_get_iter_location    (SitTextLayout     *layout,
                                               const SitTextIter *iter,
                                               GdkRectangle      *rect);
void     sit_text_layout_get_line_yrange      (SitTextLayout     *layout,
                                               const SitTextIter *iter,
                                               int               *y,
                                               int               *height);
void     sit_text_layout_get_cursor_locations (SitTextLayout     *layout,
                                               SitTextIter       *iter,
                                               GdkRectangle      *strong_pos,
                                               GdkRectangle      *weak_pos);
SitTextLineDisplay *sit_text_layout_create_display (SitTextLayout *layout,
                                                    SitTextLine   *line,
                                                    gboolean       size_only);
void     sit_text_layout_update_display_cursors (SitTextLayout      *layout,
                                                 SitTextLine        *line,
                                                 SitTextLineDisplay *display);
void     sit_text_layout_update_children        (SitTextLayout      *layout,
                                                 SitTextLineDisplay *display);
gboolean _sit_text_layout_get_block_cursor    (SitTextLayout     *layout,
					       GdkRectangle      *pos);
gboolean sit_text_layout_clamp_iter_to_vrange (SitTextLayout     *layout,
                                               SitTextIter       *iter,
                                               int                top,
                                               int                bottom);

gboolean sit_text_layout_move_iter_to_line_end      (SitTextLayout *layout,
                                                     SitTextIter   *iter,
                                                     int            direction);
gboolean sit_text_layout_move_iter_to_previous_line (SitTextLayout *layout,
                                                     SitTextIter   *iter);
gboolean sit_text_layout_move_iter_to_next_line     (SitTextLayout *layout,
                                                     SitTextIter   *iter);
void     sit_text_layout_move_iter_to_x             (SitTextLayout *layout,
                                                     SitTextIter   *iter,
                                                     int            x);
gboolean sit_text_layout_move_iter_visually         (SitTextLayout *layout,
                                                     SitTextIter   *iter,
                                                     int            count);

gboolean sit_text_layout_iter_starts_line           (SitTextLayout       *layout,
                                                     const SitTextIter   *iter);

void     sit_text_layout_get_iter_at_line           (SitTextLayout *layout,
                                                     SitTextIter    *iter,
                                                     SitTextLine    *line,
                                                     int             byte_offset);

void sit_text_child_anchor_register_child   (SitTextChildAnchor *anchor,
                                             SitWidget          *child,
                                             SitTextLayout      *layout);
void sit_text_child_anchor_unregister_child (SitTextChildAnchor *anchor,
                                             SitWidget          *child);

void sit_text_child_anchor_queue_resize     (SitTextChildAnchor *anchor,
                                             SitTextLayout      *layout);

void sit_text_anchored_child_set_layout     (SitWidget          *child,
                                             SitTextLayout      *layout);

void sit_text_layout_spew (SitTextLayout *layout);

void sit_text_layout_snapshot (SitTextLayout         *layout,
                               SitWidget             *widget,
                               SitSnapshot           *snapshot,
                               const graphene_rect_t *clip,
                               gboolean               selection_style_changed,
                               float                  cursor_alpha);

void sit_text_layout_set_mru_size (SitTextLayout *layout,
                                   guint          mru_size);

G_END_DECLS

