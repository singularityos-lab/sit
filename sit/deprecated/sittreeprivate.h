/* sittreeprivate.h
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once


#include <sit/deprecated/sittreeview.h>
#include <sit/deprecated/sittreeselection.h>
#include <sit/deprecated/sittreerbtreeprivate.h>

G_BEGIN_DECLS

#define TREE_VIEW_DRAG_WIDTH 6

typedef enum
{
  SIT_TREE_SELECT_MODE_TOGGLE = 1 << 0,
  SIT_TREE_SELECT_MODE_EXTEND = 1 << 1
}
SitTreeSelectMode;

/* functions that shouldn't be exported */
void         _sit_tree_selection_internal_select_node (SitTreeSelection  *selection,
						       SitTreeRBNode     *node,
						       SitTreeRBTree     *tree,
						       SitTreePath       *path,
                                                       SitTreeSelectMode  mode,
						       gboolean           override_browse_mode);
void         _sit_tree_selection_emit_changed         (SitTreeSelection  *selection);
gboolean     _sit_tree_view_find_node                 (SitTreeView       *tree_view,
						       SitTreePath       *path,
						       SitTreeRBTree    **tree,
						       SitTreeRBNode    **node);
gboolean     _sit_tree_view_get_cursor_node           (SitTreeView       *tree_view,
						       SitTreeRBTree    **tree,
						       SitTreeRBNode    **node);
SitTreePath *_sit_tree_path_new_from_rbtree           (SitTreeRBTree     *tree,
						       SitTreeRBNode     *node);

void         _sit_tree_view_add_editable              (SitTreeView       *tree_view,
                                                       SitTreeViewColumn *column,
                                                       SitTreePath       *path,
                                                       SitCellEditable   *cell_editable,
                                                       SitRectangle      *cell_area);
void         _sit_tree_view_remove_editable           (SitTreeView       *tree_view,
                                                       SitTreeViewColumn *column,
                                                       SitCellEditable   *cell_editable);

void       _sit_tree_view_install_mark_rows_col_dirty (SitTreeView *tree_view,
						       gboolean     install_handler);
void         _sit_tree_view_column_autosize           (SitTreeView       *tree_view,
						       SitTreeViewColumn *column);

void         _sit_tree_view_get_row_separator_func    (SitTreeView                 *tree_view,
						       SitTreeViewRowSeparatorFunc *func,
						       gpointer                    *data);
SitTreePath *_sit_tree_view_get_anchor_path           (SitTreeView                 *tree_view);
void         _sit_tree_view_set_anchor_path           (SitTreeView                 *tree_view,
						       SitTreePath                 *anchor_path);
SitTreeRBTree *    _sit_tree_view_get_rbtree          (SitTreeView                 *tree_view);

SitTreeViewColumn *_sit_tree_view_get_focus_column    (SitTreeView                 *tree_view);
void               _sit_tree_view_set_focus_column    (SitTreeView                 *tree_view,
						       SitTreeViewColumn           *column);

SitTreeSelection* _sit_tree_selection_new                (void);
SitTreeSelection* _sit_tree_selection_new_with_tree_view (SitTreeView      *tree_view);
void              _sit_tree_selection_set_tree_view      (SitTreeSelection *selection,
                                                          SitTreeView      *tree_view);
gboolean          _sit_tree_selection_row_is_selectable  (SitTreeSelection *selection,
							  SitTreeRBNode    *node,
							  SitTreePath      *path);


void _sit_tree_view_column_realize_button   (SitTreeViewColumn *column);

void _sit_tree_view_column_set_tree_view    (SitTreeViewColumn *column,
					     SitTreeView       *tree_view);
int _sit_tree_view_column_request_width     (SitTreeViewColumn *tree_column);
void _sit_tree_view_column_allocate         (SitTreeViewColumn *tree_column,
					     int                x_offset,
					     int                width,
					     int                height);
void _sit_tree_view_column_unset_model      (SitTreeViewColumn *column,
					     SitTreeModel      *old_model);
void _sit_tree_view_column_unset_tree_view  (SitTreeViewColumn *column);
void _sit_tree_view_column_start_drag       (SitTreeView       *tree_view,
					     SitTreeViewColumn *column,
                                             SitDevice         *device);
gboolean _sit_tree_view_column_cell_event   (SitTreeViewColumn  *tree_column,
					     SitEvent           *event,
					     const SitRectangle *cell_area,
					     guint               flags);
gboolean          _sit_tree_view_column_has_editable_cell(SitTreeViewColumn  *column);
SitCellRenderer  *_sit_tree_view_column_get_edited_cell  (SitTreeViewColumn  *column);
SitCellRenderer  *_sit_tree_view_column_get_cell_at_pos  (SitTreeViewColumn  *column,
                                                          SitRectangle       *cell_area,
                                                          SitRectangle       *background_area,
                                                          int                 x,
                                                          int                 y);
gboolean          _sit_tree_view_column_is_blank_at_pos  (SitTreeViewColumn  *column,
                                                          SitRectangle       *cell_area,
                                                          SitRectangle       *background_area,
                                                          int                 x,
                                                          int                 y);

void		  sit_tree_view_column_cell_snapshot     (SitTreeViewColumn  *tree_column,
							  SitSnapshot        *snapshot,
							  const SitRectangle *background_area,
							  const SitRectangle *cell_area,
							  guint               flags,
                                                          gboolean            draw_focus);
void		  _sit_tree_view_column_cell_set_dirty	 (SitTreeViewColumn  *tree_column,
							  gboolean            install_handler);
gboolean          _sit_tree_view_column_cell_get_dirty   (SitTreeViewColumn  *tree_column);

void              _sit_tree_view_column_push_padding          (SitTreeViewColumn  *column,
							       int                 padding);
int               _sit_tree_view_column_get_requested_width   (SitTreeViewColumn  *column);
int               _sit_tree_view_column_get_drag_x            (SitTreeViewColumn  *column);
SitCellAreaContext *_sit_tree_view_column_get_context         (SitTreeViewColumn  *column);
gboolean         _sit_tree_view_column_coords_in_resize_rect  (SitTreeViewColumn *column,
                                                               double             x,
                                                               double             y);


G_END_DECLS



