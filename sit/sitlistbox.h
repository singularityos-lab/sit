/*
 * Copyright (c) 2013 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 *
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS


#define SIT_TYPE_LIST_BOX (sit_list_box_get_type ())
#define SIT_LIST_BOX(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LIST_BOX, SitListBox))
#define SIT_IS_LIST_BOX(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LIST_BOX))

typedef struct _SitListBox        SitListBox;
typedef struct _SitListBoxRow        SitListBoxRow;
typedef struct _SitListBoxRowClass   SitListBoxRowClass;

#define SIT_TYPE_LIST_BOX_ROW            (sit_list_box_row_get_type ())
#define SIT_LIST_BOX_ROW(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LIST_BOX_ROW, SitListBoxRow))
#define SIT_LIST_BOX_ROW_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_LIST_BOX_ROW, SitListBoxRowClass))
#define SIT_IS_LIST_BOX_ROW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LIST_BOX_ROW))
#define SIT_IS_LIST_BOX_ROW_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_LIST_BOX_ROW))
#define SIT_LIST_BOX_ROW_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_LIST_BOX_ROW, SitListBoxRowClass))

struct _SitListBoxRow
{
  SitWidget parent_instance;
};

/**
 * SitListBoxRowClass:
 * @parent_class: The parent class.
 * @activate:
 */
struct _SitListBoxRowClass
{
  SitWidgetClass parent_class;

  /*< public >*/

  void (* activate) (SitListBoxRow *row);

  /*< private >*/

  gpointer padding[8];
};

/**
 * SitListBoxFilterFunc:
 * @row: the row that may be filtered
 * @user_data: (closure): user data
 *
 * Will be called whenever the row changes or is added and lets you control
 * if the row should be visible or not.
 *
 * Returns: %TRUE if the row should be visible, %FALSE otherwise
 */
typedef gboolean (*SitListBoxFilterFunc) (SitListBoxRow *row,
                                          gpointer       user_data);

/**
 * SitListBoxSortFunc:
 * @row1: the first row
 * @row2: the second row
 * @user_data: (closure): user data
 *
 * Compare two rows to determine which should be first.
 *
 * Returns: < 0 if @row1 should be before @row2, 0 if they are
 *   equal and > 0 otherwise
 */
typedef int (*SitListBoxSortFunc) (SitListBoxRow *row1,
                                   SitListBoxRow *row2,
                                   gpointer       user_data);

/**
 * SitListBoxUpdateHeaderFunc:
 * @row: the row to update
 * @before: (nullable): the row before @row, or %NULL if it is first
 * @user_data: (closure): user data
 *
 * Whenever @row changes or which row is before @row changes this
 * is called, which lets you update the header on @row.
 *
 * You may remove or set a new one via [method@Sit.ListBoxRow.set_header]
 * or just change the state of the current header widget.
 */
typedef void (*SitListBoxUpdateHeaderFunc) (SitListBoxRow *row,
                                            SitListBoxRow *before,
                                            gpointer       user_data);

/**
 * SitListBoxCreateWidgetFunc:
 * @item: (type GObject): the item from the model for which to create a widget for
 * @user_data: (closure): user data
 *
 * Called for list boxes that are bound to a `GListModel` with
 * sit_list_box_bind_model() for each item that gets added to the model.
 *
 * If the widget returned is not a #SitListBoxRow widget, then the widget
 * will be inserted as the child of an intermediate #SitListBoxRow.
 *
 * Returns: (transfer full): a `SitWidget` that represents @item
 */
typedef SitWidget * (*SitListBoxCreateWidgetFunc) (gpointer item,
                                                   gpointer user_data);

SIT_AVAILABLE_IN_ALL
GType      sit_list_box_row_get_type      (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget* sit_list_box_row_new           (void);

SIT_AVAILABLE_IN_ALL
void       sit_list_box_row_set_child     (SitListBoxRow *row,
                                           SitWidget      *child);
SIT_AVAILABLE_IN_ALL
SitWidget *sit_list_box_row_get_child     (SitListBoxRow *row);

SIT_AVAILABLE_IN_ALL
SitWidget* sit_list_box_row_get_header    (SitListBoxRow *row);
SIT_AVAILABLE_IN_ALL
void       sit_list_box_row_set_header    (SitListBoxRow *row,
                                           SitWidget     *header);
SIT_AVAILABLE_IN_ALL
int        sit_list_box_row_get_index     (SitListBoxRow *row);
SIT_AVAILABLE_IN_ALL
void       sit_list_box_row_changed       (SitListBoxRow *row);

SIT_AVAILABLE_IN_ALL
gboolean   sit_list_box_row_is_selected   (SitListBoxRow *row);

SIT_AVAILABLE_IN_ALL
void       sit_list_box_row_set_selectable (SitListBoxRow *row,
                                            gboolean       selectable);
SIT_AVAILABLE_IN_ALL
gboolean   sit_list_box_row_get_selectable (SitListBoxRow *row);


SIT_AVAILABLE_IN_ALL
void       sit_list_box_row_set_activatable (SitListBoxRow *row,
                                             gboolean       activatable);
SIT_AVAILABLE_IN_ALL
gboolean   sit_list_box_row_get_activatable (SitListBoxRow *row);

SIT_AVAILABLE_IN_ALL
GType          sit_list_box_get_type                     (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
void           sit_list_box_prepend                      (SitListBox                    *box,
                                                          SitWidget                     *child);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_append                       (SitListBox                    *box,
                                                          SitWidget                     *child);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_insert                       (SitListBox                    *box,
                                                          SitWidget                     *child,
                                                          int                            position);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_remove                       (SitListBox                    *box,
                                                          SitWidget                     *child);
SIT_AVAILABLE_IN_4_12
void           sit_list_box_remove_all                   (SitListBox                    *box);

SIT_AVAILABLE_IN_ALL
SitListBoxRow* sit_list_box_get_selected_row             (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
SitListBoxRow* sit_list_box_get_row_at_index             (SitListBox                    *box,
                                                          int                            index_);
SIT_AVAILABLE_IN_ALL
SitListBoxRow* sit_list_box_get_row_at_y                 (SitListBox                    *box,
                                                          int                            y);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_select_row                   (SitListBox                    *box,
                                                          SitListBoxRow                 *row);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_placeholder              (SitListBox                    *box,
                                                          SitWidget                     *placeholder);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_adjustment               (SitListBox                    *box,
                                                          SitAdjustment                 *adjustment);
SIT_AVAILABLE_IN_ALL
SitAdjustment *sit_list_box_get_adjustment               (SitListBox                    *box);

typedef void (* SitListBoxForeachFunc) (SitListBox      *box,
                                        SitListBoxRow   *row,
                                        gpointer         user_data);

SIT_AVAILABLE_IN_ALL
void           sit_list_box_selected_foreach             (SitListBox                    *box,
                                                          SitListBoxForeachFunc          func,
                                                          gpointer                       data);
SIT_AVAILABLE_IN_ALL
GList         *sit_list_box_get_selected_rows            (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_unselect_row                 (SitListBox                    *box,
                                                          SitListBoxRow                 *row);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_select_all                   (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_unselect_all                 (SitListBox                    *box);

SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_selection_mode           (SitListBox                    *box,
                                                          SitSelectionMode               mode);
SIT_AVAILABLE_IN_ALL
SitSelectionMode sit_list_box_get_selection_mode         (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_filter_func              (SitListBox                    *box,
                                                          SitListBoxFilterFunc           filter_func,
                                                          gpointer                       user_data,
                                                          GDestroyNotify                 destroy);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_header_func              (SitListBox                    *box,
                                                          SitListBoxUpdateHeaderFunc     update_header,
                                                          gpointer                       user_data,
                                                          GDestroyNotify                 destroy);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_invalidate_filter            (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_invalidate_sort              (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_invalidate_headers           (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_sort_func                (SitListBox                    *box,
                                                          SitListBoxSortFunc             sort_func,
                                                          gpointer                       user_data,
                                                          GDestroyNotify                 destroy);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_activate_on_single_click (SitListBox                    *box,
                                                          gboolean                       single);
SIT_AVAILABLE_IN_ALL
gboolean       sit_list_box_get_activate_on_single_click (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_drag_unhighlight_row         (SitListBox                    *box);
SIT_AVAILABLE_IN_ALL
void           sit_list_box_drag_highlight_row           (SitListBox                    *box,
                                                          SitListBoxRow                 *row);
SIT_AVAILABLE_IN_ALL
SitWidget*     sit_list_box_new                          (void);


SIT_AVAILABLE_IN_ALL
void           sit_list_box_bind_model                   (SitListBox                   *box,
                                                          GListModel                   *model,
                                                          SitListBoxCreateWidgetFunc    create_widget_func,
                                                          gpointer                      user_data,
                                                          GDestroyNotify                user_data_free_func);

SIT_AVAILABLE_IN_ALL
void           sit_list_box_set_show_separators          (SitListBox                   *box,
                                                          gboolean                      show_separators);
SIT_AVAILABLE_IN_ALL
gboolean       sit_list_box_get_show_separators          (SitListBox                   *box);

SIT_AVAILABLE_IN_4_18
void               sit_list_box_set_tab_behavior (SitListBox         *box,
                                                  SitListTabBehavior  behavior);
SIT_AVAILABLE_IN_4_18
SitListTabBehavior sit_list_box_get_tab_behavior (SitListBox         *box);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitListBox, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitListBoxRow, g_object_unref)

G_END_DECLS

