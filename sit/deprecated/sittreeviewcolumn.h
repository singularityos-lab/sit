/* sittreeviewcolumn.h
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitcellrenderer.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sittreesortable.h>
#include <sit/deprecated/sitcellarea.h>


G_BEGIN_DECLS


#define SIT_TYPE_TREE_VIEW_COLUMN	     (sit_tree_view_column_get_type ())
#define SIT_TREE_VIEW_COLUMN(obj)	     (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_VIEW_COLUMN, SitTreeViewColumn))
#define SIT_IS_TREE_VIEW_COLUMN(obj)	     (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_VIEW_COLUMN))

typedef struct _SitTreeViewColumn        SitTreeViewColumn;

/**
 * SitTreeViewColumnSizing:
 * @SIT_TREE_VIEW_COLUMN_GROW_ONLY: Columns only get bigger in reaction to changes in the model
 * @SIT_TREE_VIEW_COLUMN_AUTOSIZE: Columns resize to be the optimal size every time the model changes.
 * @SIT_TREE_VIEW_COLUMN_FIXED: Columns are a fixed numbers of pixels wide.
 *
 * The sizing method the column uses to determine its width.  Please note
 * that %SIT_TREE_VIEW_COLUMN_AUTOSIZE are inefficient for large views, and
 * can make columns appear choppy.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_TREE_VIEW_COLUMN_GROW_ONLY,
  SIT_TREE_VIEW_COLUMN_AUTOSIZE,
  SIT_TREE_VIEW_COLUMN_FIXED
} SitTreeViewColumnSizing;

/**
 * SitTreeCellDataFunc:
 * @tree_column: A `SitTreeViewColumn`
 * @cell: The `SitCellRenderer` that is being rendered by @tree_column
 * @tree_model: The `SitTreeModel` being rendered
 * @iter: A `SitTreeIter` of the current row rendered
 * @data: (closure): user data
 *
 * A function to set the properties of a cell instead of just using the
 * straight mapping between the cell and the model.
 *
 * This function is useful for customizing the cell renderer. For example,
 * a function might get an* integer from the @tree_model, and render it to
 * the “text” attribute of “cell” by converting it to its written equivalent.
 *
 * See also: sit_tree_view_column_set_cell_data_func()
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef void (* SitTreeCellDataFunc) (SitTreeViewColumn *tree_column,
				      SitCellRenderer   *cell,
				      SitTreeModel      *tree_model,
				      SitTreeIter       *iter,
				      gpointer           data);


GDK_AVAILABLE_IN_ALL
GType                   sit_tree_view_column_get_type            (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitTreeViewColumn      *sit_tree_view_column_new                 (void);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitTreeViewColumn      *sit_tree_view_column_new_with_area       (SitCellArea             *area);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitTreeViewColumn      *sit_tree_view_column_new_with_attributes (const char              *title,
								  SitCellRenderer         *cell,
								  ...) G_GNUC_NULL_TERMINATED;
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_pack_start          (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell,
								  gboolean                 expand);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_pack_end            (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell,
								  gboolean                 expand);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_clear               (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_add_attribute       (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell_renderer,
								  const char              *attribute,
								  int                      column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_attributes      (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell_renderer,
								  ...) G_GNUC_NULL_TERMINATED;
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_cell_data_func  (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell_renderer,
								  SitTreeCellDataFunc      func,
								  gpointer                 func_data,
								  GDestroyNotify           destroy);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_clear_attributes    (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell_renderer);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_spacing         (SitTreeViewColumn       *tree_column,
								  int                      spacing);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_spacing         (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_visible         (SitTreeViewColumn       *tree_column,
								  gboolean                 visible);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_visible         (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_resizable       (SitTreeViewColumn       *tree_column,
								  gboolean                 resizable);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_resizable       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_sizing          (SitTreeViewColumn       *tree_column,
								  SitTreeViewColumnSizing  type);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitTreeViewColumnSizing sit_tree_view_column_get_sizing          (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_x_offset        (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_width           (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_fixed_width     (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_fixed_width     (SitTreeViewColumn       *tree_column,
								  int                      fixed_width);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_min_width       (SitTreeViewColumn       *tree_column,
								  int                      min_width);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_min_width       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_max_width       (SitTreeViewColumn       *tree_column,
								  int                      max_width);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_max_width       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_clicked             (SitTreeViewColumn       *tree_column);



/* Options for manipulating the column headers
 */
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_title           (SitTreeViewColumn       *tree_column,
								  const char              *title);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
const char *           sit_tree_view_column_get_title           (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_expand          (SitTreeViewColumn       *tree_column,
								  gboolean                 expand);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_expand          (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_clickable       (SitTreeViewColumn       *tree_column,
								  gboolean                 clickable);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_clickable       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_widget          (SitTreeViewColumn       *tree_column,
								  SitWidget               *widget);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitWidget              *sit_tree_view_column_get_widget          (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_alignment       (SitTreeViewColumn       *tree_column,
								  float                    xalign);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
float                   sit_tree_view_column_get_alignment       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_reorderable     (SitTreeViewColumn       *tree_column,
								  gboolean                 reorderable);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_reorderable     (SitTreeViewColumn       *tree_column);



/* You probably only want to use sit_tree_view_column_set_sort_column_id.  The
 * other sorting functions exist primarily to let others do their own custom sorting.
 */
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_sort_column_id  (SitTreeViewColumn       *tree_column,
								  int                      sort_column_id);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
int                     sit_tree_view_column_get_sort_column_id  (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_sort_indicator  (SitTreeViewColumn       *tree_column,
								  gboolean                 setting);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_get_sort_indicator  (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_set_sort_order      (SitTreeViewColumn       *tree_column,
								  SitSortType              order);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitSortType             sit_tree_view_column_get_sort_order      (SitTreeViewColumn       *tree_column);


/* These functions are meant primarily for interaction between the SitTreeView and the column.
 */
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_cell_set_cell_data  (SitTreeViewColumn       *tree_column,
								  SitTreeModel            *tree_model,
								  SitTreeIter             *iter,
								  gboolean                 is_expander,
								  gboolean                 is_expanded);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_cell_get_size       (SitTreeViewColumn       *tree_column,
                                                                  int                     *x_offset,
                                                                  int                     *y_offset,
                                                                  int                     *width,
                                                                  int                     *height);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_cell_is_visible     (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_focus_cell          (SitTreeViewColumn       *tree_column,
								  SitCellRenderer         *cell);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
gboolean                sit_tree_view_column_cell_get_position   (SitTreeViewColumn       *tree_column,
					                          SitCellRenderer         *cell_renderer,
					                          int                     *x_offset,
					                          int                     *width);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
void                    sit_tree_view_column_queue_resize        (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitWidget              *sit_tree_view_column_get_tree_view       (SitTreeViewColumn       *tree_column);
GDK_DEPRECATED_IN_4_10_FOR(SitColumnView and SitColumnViewColumn)
SitWidget              *sit_tree_view_column_get_button          (SitTreeViewColumn       *tree_column);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeViewColumn, g_object_unref)

G_END_DECLS
