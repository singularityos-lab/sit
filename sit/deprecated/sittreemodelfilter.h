/* sittreemodelfilter.h
 * Copyright (C) 2000,2001  Red Hat, Inc., Jonathan Blandford <jrb@redhat.com>
 * Copyright (C) 2001-2003  Kristian Rietveld <kris@gtk.org>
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

#include <sit/deprecated/sittreemodel.h>

G_BEGIN_DECLS

#define SIT_TYPE_TREE_MODEL_FILTER              (sit_tree_model_filter_get_type ())
#define SIT_TREE_MODEL_FILTER(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_MODEL_FILTER, SitTreeModelFilter))
#define SIT_TREE_MODEL_FILTER_CLASS(vtable)     (G_TYPE_CHECK_CLASS_CAST ((vtable), SIT_TYPE_TREE_MODEL_FILTER, SitTreeModelFilterClass))
#define SIT_IS_TREE_MODEL_FILTER(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_MODEL_FILTER))
#define SIT_IS_TREE_MODEL_FILTER_CLASS(vtable)  (G_TYPE_CHECK_CLASS_TYPE ((vtable), SIT_TYPE_TREE_MODEL_FILTER))
#define SIT_TREE_MODEL_FILTER_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TREE_MODEL_FILTER, SitTreeModelFilterClass))

/**
 * SitTreeModelFilterVisibleFunc:
 * @model: the child model of the `SitTreeModelFilter`
 * @iter: a `SitTreeIter` pointing to the row in @model whose visibility
 *   is determined
 * @data: (closure): user data given to sit_tree_model_filter_set_visible_func()
 *
 * A function which decides whether the row indicated by @iter is visible.
 *
 * Returns: Whether the row indicated by @iter is visible.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef gboolean (* SitTreeModelFilterVisibleFunc) (SitTreeModel *model,
                                                    SitTreeIter  *iter,
                                                    gpointer      data);

/**
 * SitTreeModelFilterModifyFunc:
 * @model: the `SitTreeModelFilter`
 * @iter: a `SitTreeIter` pointing to the row whose display values are determined
 * @value: (out caller-allocates): A `GValue` which is already initialized for
 *  with the correct type for the column @column.
 * @column: the column whose display value is determined
 * @data: (closure): user data given to sit_tree_model_filter_set_modify_func()
 *
 * A function which calculates display values from raw values in the model.
 * It must fill @value with the display value for the column @column in the
 * row indicated by @iter.
 *
 * Since this function is called for each data access, it’s not a
 * particularly efficient operation.
 *
 * Deprecated: 4.20: There is no replacement
 */

typedef void (* SitTreeModelFilterModifyFunc) (SitTreeModel *model,
                                               SitTreeIter  *iter,
                                               GValue       *value,
                                               int           column,
                                               gpointer      data);

typedef struct _SitTreeModelFilter          SitTreeModelFilter;
typedef struct _SitTreeModelFilterClass     SitTreeModelFilterClass;
typedef struct _SitTreeModelFilterPrivate   SitTreeModelFilterPrivate;

struct _SitTreeModelFilter
{
  GObject parent;

  /*< private >*/
  SitTreeModelFilterPrivate *priv;
};

struct _SitTreeModelFilterClass
{
  GObjectClass parent_class;

  gboolean (* visible) (SitTreeModelFilter *self,
                        SitTreeModel       *child_model,
                        SitTreeIter        *iter);
  void (* modify) (SitTreeModelFilter *self,
                   SitTreeModel       *child_model,
                   SitTreeIter        *iter,
                   GValue             *value,
                   int                 column);

  /*< private >*/

  gpointer padding[8];
};

/* base */
SIT_AVAILABLE_IN_ALL
GType         sit_tree_model_filter_get_type                   (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreeModel *sit_tree_model_filter_new                        (SitTreeModel                 *child_model,
                                                                SitTreePath                  *root);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_set_visible_func           (SitTreeModelFilter           *filter,
                                                                SitTreeModelFilterVisibleFunc func,
                                                                gpointer                      data,
                                                                GDestroyNotify                destroy);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_set_modify_func            (SitTreeModelFilter           *filter,
                                                                int                           n_columns,
                                                                GType                        *types,
                                                                SitTreeModelFilterModifyFunc  func,
                                                                gpointer                      data,
                                                                GDestroyNotify                destroy);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_set_visible_column         (SitTreeModelFilter           *filter,
                                                                int                           column);

SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreeModel *sit_tree_model_filter_get_model                  (SitTreeModelFilter           *filter);

/* conversion */
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
gboolean      sit_tree_model_filter_convert_child_iter_to_iter (SitTreeModelFilter           *filter,
                                                                SitTreeIter                  *filter_iter,
                                                                SitTreeIter                  *child_iter);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_convert_iter_to_child_iter (SitTreeModelFilter           *filter,
                                                                SitTreeIter                  *child_iter,
                                                                SitTreeIter                  *filter_iter);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreePath  *sit_tree_model_filter_convert_child_path_to_path (SitTreeModelFilter           *filter,
                                                                SitTreePath                  *child_path);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
SitTreePath  *sit_tree_model_filter_convert_path_to_child_path (SitTreeModelFilter           *filter,
                                                                SitTreePath                  *filter_path);

/* extras */
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_refilter                   (SitTreeModelFilter           *filter);
SIT_DEPRECATED_IN_4_10_FOR(SitFilterListModel)
void          sit_tree_model_filter_clear_cache                (SitTreeModelFilter           *filter);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeModelFilter, g_object_unref)

G_END_DECLS

