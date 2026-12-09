/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_TREE_LIST_MODEL (sit_tree_list_model_get_type ())
#define SIT_TYPE_TREE_LIST_ROW (sit_tree_list_row_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitTreeListModel, sit_tree_list_model, SIT, TREE_LIST_MODEL, GObject)
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitTreeListRow, sit_tree_list_row, SIT, TREE_LIST_ROW, GObject)

/**
 * SitTreeListModelCreateModelFunc:
 * @item: (type GObject): The item that is being expanded
 * @user_data: User data passed when registering the function
 *
 * Prototype of the function called to create new child models when
 * sit_tree_list_row_set_expanded() is called.
 *
 * This function can return %NULL to indicate that @item is guaranteed to be
 * a leaf node and will never have children. If it does not have children but
 * may get children later, it should return an empty model that is filled once
 * children arrive.
 *
 * Returns: (nullable) (transfer full): The model tracking the children of
 *   @item or %NULL if @item can never have children
 */
typedef GListModel * (* SitTreeListModelCreateModelFunc) (gpointer item, gpointer user_data);

SIT_AVAILABLE_IN_ALL
SitTreeListModel *      sit_tree_list_model_new                 (GListModel             *root,
                                                                 gboolean                passthrough,
                                                                 gboolean                autoexpand,
                                                                 SitTreeListModelCreateModelFunc create_func,
                                                                 gpointer                user_data,
                                                                 GDestroyNotify          user_destroy);

SIT_AVAILABLE_IN_ALL
GListModel *            sit_tree_list_model_get_model           (SitTreeListModel       *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_tree_list_model_get_passthrough     (SitTreeListModel       *self);
SIT_AVAILABLE_IN_ALL
void                    sit_tree_list_model_set_autoexpand      (SitTreeListModel       *self,
                                                                 gboolean                autoexpand);
SIT_AVAILABLE_IN_ALL
gboolean                sit_tree_list_model_get_autoexpand      (SitTreeListModel       *self);

SIT_AVAILABLE_IN_ALL
SitTreeListRow *        sit_tree_list_model_get_child_row       (SitTreeListModel       *self,
                                                                 guint                   position);
SIT_AVAILABLE_IN_ALL
SitTreeListRow *        sit_tree_list_model_get_row             (SitTreeListModel       *self,
                                                                 guint                   position);

SIT_AVAILABLE_IN_ALL
gpointer                sit_tree_list_row_get_item              (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
void                    sit_tree_list_row_set_expanded          (SitTreeListRow         *self,
                                                                 gboolean                expanded);
SIT_AVAILABLE_IN_ALL
gboolean                sit_tree_list_row_get_expanded          (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_tree_list_row_is_expandable         (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
guint                   sit_tree_list_row_get_position          (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
guint                   sit_tree_list_row_get_depth             (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
GListModel *            sit_tree_list_row_get_children          (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
SitTreeListRow *        sit_tree_list_row_get_parent            (SitTreeListRow         *self);
SIT_AVAILABLE_IN_ALL
SitTreeListRow *        sit_tree_list_row_get_child_row         (SitTreeListRow         *self,
                                                                 guint                   position);


G_END_DECLS

