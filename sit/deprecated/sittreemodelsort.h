/* sittreemodelsort.h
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

#include <sit/display.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sittreesortable.h>

G_BEGIN_DECLS

#define SIT_TYPE_TREE_MODEL_SORT			(sit_tree_model_sort_get_type ())
#define SIT_TREE_MODEL_SORT(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_MODEL_SORT, SitTreeModelSort))
#define SIT_TREE_MODEL_SORT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TREE_MODEL_SORT, SitTreeModelSortClass))
#define SIT_IS_TREE_MODEL_SORT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_MODEL_SORT))
#define SIT_IS_TREE_MODEL_SORT_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TREE_MODEL_SORT))
#define SIT_TREE_MODEL_SORT_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TREE_MODEL_SORT, SitTreeModelSortClass))

typedef struct _SitTreeModelSort        SitTreeModelSort;
typedef struct _SitTreeModelSortClass   SitTreeModelSortClass;
typedef struct _SitTreeModelSortPrivate SitTreeModelSortPrivate;

struct _SitTreeModelSort
{
  GObject parent;

  /* < private > */
  SitTreeModelSortPrivate *priv;
};

struct _SitTreeModelSortClass
{
  GObjectClass parent_class;

  /* < private > */
  gpointer padding[8];
};


SIT_AVAILABLE_IN_ALL
GType         sit_tree_model_sort_get_type                   (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreeModel *sit_tree_model_sort_new_with_model             (SitTreeModel     *child_model);

SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreeModel *sit_tree_model_sort_get_model                  (SitTreeModelSort *tree_model);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreePath  *sit_tree_model_sort_convert_child_path_to_path (SitTreeModelSort *tree_model_sort,
							      SitTreePath      *child_path);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
gboolean      sit_tree_model_sort_convert_child_iter_to_iter (SitTreeModelSort *tree_model_sort,
							      SitTreeIter      *sort_iter,
							      SitTreeIter      *child_iter);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreePath  *sit_tree_model_sort_convert_path_to_child_path (SitTreeModelSort *tree_model_sort,
							      SitTreePath      *sorted_path);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_sort_convert_iter_to_child_iter (SitTreeModelSort *tree_model_sort,
							      SitTreeIter      *child_iter,
							      SitTreeIter      *sorted_iter);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_sort_reset_default_sort_func    (SitTreeModelSort *tree_model_sort);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_sort_clear_cache                (SitTreeModelSort *tree_model_sort);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
gboolean      sit_tree_model_sort_iter_is_valid              (SitTreeModelSort *tree_model_sort,
                                                              SitTreeIter      *iter);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeModelSort, g_object_unref)

G_END_DECLS

