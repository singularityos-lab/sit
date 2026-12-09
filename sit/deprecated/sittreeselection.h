/* sittreeselection.h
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

#include <sit/deprecated/sittreeview.h>

G_BEGIN_DECLS


#define SIT_TYPE_TREE_SELECTION			(sit_tree_selection_get_type ())
#define SIT_TREE_SELECTION(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_SELECTION, SitTreeSelection))
#define SIT_IS_TREE_SELECTION(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_SELECTION))

/**
 * SitTreeSelectionFunc:
 * @selection: A `SitTreeSelection`
 * @model: A `SitTreeModel` being viewed
 * @path: The `SitTreePath` of the row in question
 * @path_currently_selected: %TRUE, if the path is currently selected
 * @data: (closure): user data
 *
 * A function used by sit_tree_selection_set_select_function() to filter
 * whether or not a row may be selected. It is called whenever a row's
 * state might change.
 *
 * A return value of %TRUE indicates to @selection that it is okay to
 * change the selection.
 *
 * Returns: %TRUE, if the selection state of the row can be toggled
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean (* SitTreeSelectionFunc)    (SitTreeSelection  *selection,
					      SitTreeModel      *model,
					      SitTreePath       *path,
                                              gboolean           path_currently_selected,
					      gpointer           data);

/**
 * SitTreeSelectionForeachFunc:
 * @model: The `SitTreeModel` being viewed
 * @path: The `SitTreePath` of a selected row
 * @iter: A `SitTreeIter` pointing to a selected row
 * @data: (closure): user data
 *
 * A function used by sit_tree_selection_selected_foreach() to map all
 * selected rows.  It will be called on every selected row in the view.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef void (* SitTreeSelectionForeachFunc) (SitTreeModel      *model,
					      SitTreePath       *path,
					      SitTreeIter       *iter,
					      gpointer           data);


SIT_AVAILABLE_IN_ALL
GType            sit_tree_selection_get_type            (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_set_mode            (SitTreeSelection            *selection,
							 SitSelectionMode             type);
SIT_DEPRECATED_IN_4_10
SitSelectionMode sit_tree_selection_get_mode        (SitTreeSelection            *selection);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_set_select_function (SitTreeSelection            *selection,
							 SitTreeSelectionFunc         func,
							 gpointer                     data,
							 GDestroyNotify               destroy);
SIT_DEPRECATED_IN_4_10
gpointer         sit_tree_selection_get_user_data       (SitTreeSelection            *selection);
SIT_DEPRECATED_IN_4_10
SitTreeView*     sit_tree_selection_get_tree_view       (SitTreeSelection            *selection);

SIT_DEPRECATED_IN_4_10
SitTreeSelectionFunc sit_tree_selection_get_select_function (SitTreeSelection        *selection);

/* Only meaningful if SIT_SELECTION_SINGLE or SIT_SELECTION_BROWSE is set */
/* Use selected_foreach or get_selected_rows for SIT_SELECTION_MULTIPLE */
SIT_DEPRECATED_IN_4_10
gboolean         sit_tree_selection_get_selected        (SitTreeSelection            *selection,
							 SitTreeModel               **model,
							 SitTreeIter                 *iter);
SIT_DEPRECATED_IN_4_10
GList *          sit_tree_selection_get_selected_rows   (SitTreeSelection            *selection,
                                                         SitTreeModel               **model);
SIT_DEPRECATED_IN_4_10
int              sit_tree_selection_count_selected_rows (SitTreeSelection            *selection);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_selected_foreach    (SitTreeSelection            *selection,
							 SitTreeSelectionForeachFunc  func,
							 gpointer                     data);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_select_path         (SitTreeSelection            *selection,
							 SitTreePath                 *path);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_unselect_path       (SitTreeSelection            *selection,
							 SitTreePath                 *path);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_select_iter         (SitTreeSelection            *selection,
							 SitTreeIter                 *iter);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_unselect_iter       (SitTreeSelection            *selection,
							 SitTreeIter                 *iter);
SIT_DEPRECATED_IN_4_10
gboolean         sit_tree_selection_path_is_selected    (SitTreeSelection            *selection,
							 SitTreePath                 *path);
SIT_DEPRECATED_IN_4_10
gboolean         sit_tree_selection_iter_is_selected    (SitTreeSelection            *selection,
							 SitTreeIter                 *iter);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_select_all          (SitTreeSelection            *selection);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_unselect_all        (SitTreeSelection            *selection);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_select_range        (SitTreeSelection            *selection,
							 SitTreePath                 *start_path,
							 SitTreePath                 *end_path);
SIT_DEPRECATED_IN_4_10
void             sit_tree_selection_unselect_range      (SitTreeSelection            *selection,
                                                         SitTreePath                 *start_path,
							 SitTreePath                 *end_path);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeSelection, g_object_unref)

G_END_DECLS

