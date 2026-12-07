/* sittreeview.h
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

#include <sit/sitwidget.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sittreeviewcolumn.h>
#include <sit/sitentry.h>

G_BEGIN_DECLS

/**
 * SitTreeViewDropPosition:
 * @SIT_TREE_VIEW_DROP_BEFORE: dropped row is inserted before
 * @SIT_TREE_VIEW_DROP_AFTER: dropped row is inserted after
 * @SIT_TREE_VIEW_DROP_INTO_OR_BEFORE: dropped row becomes a child or is inserted before
 * @SIT_TREE_VIEW_DROP_INTO_OR_AFTER: dropped row becomes a child or is inserted after
 *
 * An enum for determining where a dropped row goes.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  /* drop before/after this row */
  SIT_TREE_VIEW_DROP_BEFORE,
  SIT_TREE_VIEW_DROP_AFTER,
  /* drop as a child of this row (with fallback to before or after
   * if into is not possible)
   */
  SIT_TREE_VIEW_DROP_INTO_OR_BEFORE,
  SIT_TREE_VIEW_DROP_INTO_OR_AFTER
} SitTreeViewDropPosition;

#define SIT_TYPE_TREE_VIEW            (sit_tree_view_get_type ())
#define SIT_TREE_VIEW(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_VIEW, SitTreeView))
#define SIT_IS_TREE_VIEW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_VIEW))
#define SIT_TREE_VIEW_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TREE_VIEW, SitTreeViewClass))
#define SIT_IS_TREE_VIEW_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TREE_VIEW))
#define SIT_TREE_VIEW_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TREE_VIEW, SitTreeViewClass))

typedef struct _SitTreeView           SitTreeView;
typedef struct _SitTreeViewClass      SitTreeViewClass;
typedef struct _SitTreeSelection      SitTreeSelection;

/**
 * SitTreeViewColumnDropFunc:
 * @tree_view: A `SitTreeView`
 * @column: The `SitTreeViewColumn` being dragged
 * @prev_column: A `SitTreeViewColumn` on one side of @column
 * @next_column: A `SitTreeViewColumn` on the other side of @column
 * @data: (closure): user data
 *
 * Function type for determining whether @column can be dropped in a
 * particular spot (as determined by @prev_column and @next_column).  In
 * left to right locales, @prev_column is on the left of the potential drop
 * spot, and @next_column is on the right.  In right to left mode, this is
 * reversed.  This function should return %TRUE if the spot is a valid drop
 * spot.  Please note that returning %TRUE does not actually indicate that
 * the column drop was made, but is meant only to indicate a possible drop
 * spot to the user.
 *
 * Returns: %TRUE, if @column can be dropped in this spot
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef gboolean (* SitTreeViewColumnDropFunc) (SitTreeView             *tree_view,
						SitTreeViewColumn       *column,
						SitTreeViewColumn       *prev_column,
						SitTreeViewColumn       *next_column,
						gpointer                 data);

/**
 * SitTreeViewMappingFunc:
 * @tree_view: A `SitTreeView`
 * @path: The path that’s expanded
 * @user_data: user data
 *
 * Function used for sit_tree_view_map_expanded_rows().
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef void     (* SitTreeViewMappingFunc)    (SitTreeView             *tree_view,
						SitTreePath             *path,
						gpointer                 user_data);

/**
 * SitTreeViewSearchEqualFunc:
 * @model: the `SitTreeModel` being searched
 * @column: the search column set by sit_tree_view_set_search_column()
 * @key: the key string to compare with
 * @iter: a `SitTreeIter` pointing the row of @model that should be compared
 *  with @key.
 * @search_data: (closure): user data from sit_tree_view_set_search_equal_func()
 *
 * A function used for checking whether a row in @model matches
 * a search key string entered by the user. Note the return value
 * is reversed from what you would normally expect, though it
 * has some similarity to strcmp() returning 0 for equal strings.
 *
 * Returns: %FALSE if the row matches, %TRUE otherwise.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef gboolean (*SitTreeViewSearchEqualFunc) (SitTreeModel            *model,
						int                      column,
						const char              *key,
						SitTreeIter             *iter,
						gpointer                 search_data);

/**
 * SitTreeViewRowSeparatorFunc:
 * @model: the `SitTreeModel`
 * @iter: a `SitTreeIter` pointing at a row in @model
 * @data: (closure): user data
 *
 * Function type for determining whether the row pointed to by @iter should
 * be rendered as a separator. A common way to implement this is to have a
 * boolean column in the model, whose values the `SitTreeViewRowSeparatorFunc`
 * returns.
 *
 * Returns: %TRUE if the row is a separator
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef gboolean (*SitTreeViewRowSeparatorFunc) (SitTreeModel      *model,
						 SitTreeIter       *iter,
						 gpointer           data);

struct _SitTreeView
{
  SitWidget parent_instance;
};

struct _SitTreeViewClass
{
  SitWidgetClass parent_class;

  void     (* row_activated)              (SitTreeView       *tree_view,
                                           SitTreePath       *path,
                                           SitTreeViewColumn *column);
  gboolean (* test_expand_row)            (SitTreeView       *tree_view,
                                           SitTreeIter       *iter,
                                           SitTreePath       *path);
  gboolean (* test_collapse_row)          (SitTreeView       *tree_view,
                                           SitTreeIter       *iter,
                                           SitTreePath       *path);
  void     (* row_expanded)               (SitTreeView       *tree_view,
                                           SitTreeIter       *iter,
                                           SitTreePath       *path);
  void     (* row_collapsed)              (SitTreeView       *tree_view,
                                           SitTreeIter       *iter,
                                           SitTreePath       *path);
  void     (* columns_changed)            (SitTreeView       *tree_view);
  void     (* cursor_changed)             (SitTreeView       *tree_view);

  /* Key Binding signals */
  gboolean (* move_cursor)                (SitTreeView       *tree_view,
                                           SitMovementStep    step,
                                           int                count,
                                           gboolean           extend,
                                           gboolean           modify);
  gboolean (* select_all)                 (SitTreeView       *tree_view);
  gboolean (* unselect_all)               (SitTreeView       *tree_view);
  gboolean (* select_cursor_row)          (SitTreeView       *tree_view,
                                           gboolean           start_editing);
  gboolean (* toggle_cursor_row)          (SitTreeView       *tree_view);
  gboolean (* expand_collapse_cursor_row) (SitTreeView       *tree_view,
                                           gboolean           logical,
                                           gboolean           expand,
                                           gboolean           open_all);
  gboolean (* select_cursor_parent)       (SitTreeView       *tree_view);
  gboolean (* start_interactive_search)   (SitTreeView       *tree_view);

  /*< private >*/
  gpointer _reserved[16];
};

GDK_AVAILABLE_IN_ALL
GType                  sit_tree_view_get_type                      (void) G_GNUC_CONST;

/* Creators */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitWidget             *sit_tree_view_new                           (void);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitWidget             *sit_tree_view_new_with_model                (SitTreeModel              *model);

/* Accessors */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeModel          *sit_tree_view_get_model                     (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_model                     (SitTreeView               *tree_view,
								    SitTreeModel              *model);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeSelection      *sit_tree_view_get_selection                 (SitTreeView               *tree_view);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_headers_visible           (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_headers_visible           (SitTreeView               *tree_view,
								    gboolean                   headers_visible);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_columns_autosize              (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_headers_clickable         (SitTreeView *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_headers_clickable         (SitTreeView               *tree_view,
								    gboolean                   setting);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_activate_on_single_click  (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_activate_on_single_click  (SitTreeView               *tree_view,
								    gboolean                   single);

/* Column functions */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                    sit_tree_view_append_column                 (SitTreeView               *tree_view,
								    SitTreeViewColumn         *column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                    sit_tree_view_remove_column                 (SitTreeView               *tree_view,
								    SitTreeViewColumn         *column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                    sit_tree_view_insert_column                 (SitTreeView               *tree_view,
								    SitTreeViewColumn         *column,
								    int                        position);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                    sit_tree_view_insert_column_with_attributes (SitTreeView               *tree_view,
								    int                        position,
								    const char                *title,
								    SitCellRenderer           *cell,
								    ...) G_GNUC_NULL_TERMINATED;
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                    sit_tree_view_insert_column_with_data_func  (SitTreeView               *tree_view,
								    int                        position,
								    const char                *title,
								    SitCellRenderer           *cell,
                                                                    SitTreeCellDataFunc        func,
                                                                    gpointer                   data,
                                                                    GDestroyNotify             dnotify);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
guint                  sit_tree_view_get_n_columns                 (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeViewColumn     *sit_tree_view_get_column                    (SitTreeView               *tree_view,
								    int                        n);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
GList                 *sit_tree_view_get_columns                   (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_move_column_after             (SitTreeView               *tree_view,
								    SitTreeViewColumn         *column,
								    SitTreeViewColumn         *base_column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_expander_column           (SitTreeView               *tree_view,
								    SitTreeViewColumn         *column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeViewColumn     *sit_tree_view_get_expander_column           (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_column_drag_function      (SitTreeView               *tree_view,
								    SitTreeViewColumnDropFunc  func,
								    gpointer                   user_data,
								    GDestroyNotify             destroy);

/* Actions */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_scroll_to_point               (SitTreeView               *tree_view,
								    int                        tree_x,
								    int                        tree_y);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_scroll_to_cell                (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *column,
								    gboolean                   use_align,
								    float                      row_align,
								    float                      col_align);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_row_activated                 (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_expand_all                    (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_collapse_all                  (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_expand_to_path                (SitTreeView               *tree_view,
								    SitTreePath               *path);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_expand_row                    (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    gboolean                   open_all);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_collapse_row                  (SitTreeView               *tree_view,
								    SitTreePath               *path);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_map_expanded_rows             (SitTreeView               *tree_view,
								    SitTreeViewMappingFunc     func,
								    gpointer                   data);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_row_expanded                  (SitTreeView               *tree_view,
								    SitTreePath               *path);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_reorderable               (SitTreeView               *tree_view,
								    gboolean                   reorderable);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_reorderable               (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_cursor                    (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *focus_column,
								    gboolean                   start_editing);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_cursor_on_cell            (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *focus_column,
								    SitCellRenderer           *focus_cell,
								    gboolean                   start_editing);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_get_cursor                    (SitTreeView               *tree_view,
								    SitTreePath              **path,
								    SitTreeViewColumn        **focus_column);


/* Layout information */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_path_at_pos               (SitTreeView               *tree_view,
								    int                        x,
								    int                        y,
								    SitTreePath              **path,
								    SitTreeViewColumn        **column,
								    int                       *cell_x,
								    int                       *cell_y);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_get_cell_area                 (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *column,
								    GdkRectangle              *rect);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_get_background_area           (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewColumn         *column,
								    GdkRectangle              *rect);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_get_visible_rect              (SitTreeView               *tree_view,
								    GdkRectangle              *visible_rect);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_visible_range             (SitTreeView               *tree_view,
								    SitTreePath              **start_path,
								    SitTreePath              **end_path);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_is_blank_at_pos               (SitTreeView               *tree_view,
                                                                    int                        x,
                                                                    int                        y,
                                                                    SitTreePath              **path,
                                                                    SitTreeViewColumn        **column,
                                                                    int                       *cell_x,
                                                                    int                       *cell_y);

/* Drag-and-Drop support */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_enable_model_drag_source      (SitTreeView               *tree_view,
								    GdkModifierType            start_button_mask,
								    GdkContentFormats         *formats,
								    GdkDragAction              actions);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_enable_model_drag_dest        (SitTreeView               *tree_view,
								    GdkContentFormats         *formats,
								    GdkDragAction              actions);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_unset_rows_drag_source        (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_unset_rows_drag_dest          (SitTreeView               *tree_view);


/* These are useful to implement your own custom stuff. */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_set_drag_dest_row             (SitTreeView               *tree_view,
								    SitTreePath               *path,
								    SitTreeViewDropPosition    pos);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                   sit_tree_view_get_drag_dest_row             (SitTreeView               *tree_view,
								    SitTreePath              **path,
								    SitTreeViewDropPosition   *pos);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean               sit_tree_view_get_dest_row_at_pos           (SitTreeView               *tree_view,
								    int                        drag_x,
								    int                        drag_y,
								    SitTreePath              **path,
								    SitTreeViewDropPosition   *pos);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
GdkPaintable          *sit_tree_view_create_row_drag_icon          (SitTreeView               *tree_view,
								    SitTreePath               *path);

/* Interactive search */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                       sit_tree_view_set_enable_search     (SitTreeView                *tree_view,
								gboolean                    enable_search);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean                   sit_tree_view_get_enable_search     (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                        sit_tree_view_get_search_column     (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                       sit_tree_view_set_search_column     (SitTreeView                *tree_view,
								int                         column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeViewSearchEqualFunc sit_tree_view_get_search_equal_func (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                       sit_tree_view_set_search_equal_func (SitTreeView                *tree_view,
								SitTreeViewSearchEqualFunc  search_equal_func,
								gpointer                    search_user_data,
								GDestroyNotify              search_destroy);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitEditable                  *sit_tree_view_get_search_entry         (SitTreeView                   *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                          sit_tree_view_set_search_entry         (SitTreeView                   *tree_view,
								      SitEditable                   *entry);

/* Convert between the different coordinate systems */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_widget_to_tree_coords       (SitTreeView *tree_view,
							int          wx,
							int          wy,
							int         *tx,
							int         *ty);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_tree_to_widget_coords       (SitTreeView *tree_view,
							int          tx,
							int          ty,
							int         *wx,
							int         *wy);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_widget_to_bin_window_coords (SitTreeView *tree_view,
							int          wx,
							int          wy,
							int         *bx,
							int         *by);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_bin_window_to_widget_coords (SitTreeView *tree_view,
							int          bx,
							int          by,
							int         *wx,
							int         *wy);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_tree_to_bin_window_coords   (SitTreeView *tree_view,
							int          tx,
							int          ty,
							int         *bx,
							int         *by);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void sit_tree_view_convert_bin_window_to_tree_coords   (SitTreeView *tree_view,
							int          bx,
							int          by,
							int         *tx,
							int         *ty);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void     sit_tree_view_set_fixed_height_mode (SitTreeView          *tree_view,
					      gboolean              enable);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean sit_tree_view_get_fixed_height_mode (SitTreeView          *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void     sit_tree_view_set_hover_selection   (SitTreeView          *tree_view,
					      gboolean              hover);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean sit_tree_view_get_hover_selection   (SitTreeView          *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void     sit_tree_view_set_hover_expand      (SitTreeView          *tree_view,
					      gboolean              expand);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean sit_tree_view_get_hover_expand      (SitTreeView          *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void     sit_tree_view_set_rubber_banding    (SitTreeView          *tree_view,
					      gboolean              enable);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean sit_tree_view_get_rubber_banding    (SitTreeView          *tree_view);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean sit_tree_view_is_rubber_banding_active (SitTreeView       *tree_view);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeViewRowSeparatorFunc sit_tree_view_get_row_separator_func (SitTreeView               *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                        sit_tree_view_set_row_separator_func (SitTreeView                *tree_view,
								  SitTreeViewRowSeparatorFunc func,
								  gpointer                    data,
								  GDestroyNotify              destroy);

GDK_DEPRECATED_IN_4_10_FOR(SitListView)
SitTreeViewGridLines        sit_tree_view_get_grid_lines         (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                        sit_tree_view_set_grid_lines         (SitTreeView                *tree_view,
								  SitTreeViewGridLines        grid_lines);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean                    sit_tree_view_get_enable_tree_lines  (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                        sit_tree_view_set_enable_tree_lines  (SitTreeView                *tree_view,
								  gboolean                    enabled);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                        sit_tree_view_set_show_expanders     (SitTreeView                *tree_view,
								  gboolean                    enabled);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean                    sit_tree_view_get_show_expanders     (SitTreeView                *tree_view);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void                        sit_tree_view_set_level_indentation  (SitTreeView                *tree_view,
								  int                         indentation);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int                         sit_tree_view_get_level_indentation  (SitTreeView                *tree_view);

/* Convenience functions for setting tooltips */
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void          sit_tree_view_set_tooltip_row    (SitTreeView       *tree_view,
						SitTooltip        *tooltip,
						SitTreePath       *path);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void          sit_tree_view_set_tooltip_cell   (SitTreeView       *tree_view,
						SitTooltip        *tooltip,
						SitTreePath       *path,
						SitTreeViewColumn *column,
						SitCellRenderer   *cell);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
gboolean      sit_tree_view_get_tooltip_context(SitTreeView       *tree_view,
						int                x,
						int                y,
						gboolean           keyboard_tip,
						SitTreeModel     **model,
						SitTreePath      **path,
						SitTreeIter       *iter);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
void          sit_tree_view_set_tooltip_column (SitTreeView       *tree_view,
					        int                column);
GDK_DEPRECATED_IN_4_10_FOR(SitListView)
int           sit_tree_view_get_tooltip_column (SitTreeView       *tree_view);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeView, g_object_unref)

G_END_DECLS


