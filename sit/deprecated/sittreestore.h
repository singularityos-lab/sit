/* sittreestore.h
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
#include <stdarg.h>


G_BEGIN_DECLS


#define SIT_TYPE_TREE_STORE			(sit_tree_store_get_type ())
#define SIT_TREE_STORE(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_STORE, SitTreeStore))
#define SIT_TREE_STORE_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TREE_STORE, SitTreeStoreClass))
#define SIT_IS_TREE_STORE(obj)			(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_STORE))
#define SIT_IS_TREE_STORE_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TREE_STORE))
#define SIT_TREE_STORE_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TREE_STORE, SitTreeStoreClass))

typedef struct _SitTreeStore        SitTreeStore;
typedef struct _SitTreeStoreClass   SitTreeStoreClass;
typedef struct _SitTreeStorePrivate SitTreeStorePrivate;

struct _SitTreeStore
{
  GObject parent;

  SitTreeStorePrivate *priv;
};

struct _SitTreeStoreClass
{
  GObjectClass parent_class;

  /*< private >*/
  gpointer padding[8];
};


SIT_AVAILABLE_IN_ALL
GType         sit_tree_store_get_type         (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
SitTreeStore *sit_tree_store_new              (int           n_columns,
					       ...);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
SitTreeStore *sit_tree_store_newv             (int           n_columns,
					       GType        *types);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_set_column_types (SitTreeStore *tree_store,
					       int           n_columns,
					       GType        *types);

/* NOTE: use sit_tree_model_get to get values from a SitTreeStore */

SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_set_value        (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       int           column,
					       GValue       *value);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_set              (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       ...);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_set_valuesv      (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       int          *columns,
					       GValue       *values,
					       int           n_values);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_set_valist       (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       va_list       var_args);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
gboolean      sit_tree_store_remove           (SitTreeStore *tree_store,
					       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_insert           (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *parent,
					       int           position);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_insert_before    (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *parent,
					       SitTreeIter  *sibling);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_insert_after     (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *parent,
					       SitTreeIter  *sibling);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_insert_with_values (SitTreeStore *tree_store,
						 SitTreeIter  *iter,
						 SitTreeIter  *parent,
						 int           position,
						 ...);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_insert_with_valuesv (SitTreeStore *tree_store,
						  SitTreeIter  *iter,
						  SitTreeIter  *parent,
						  int           position,
						  int          *columns,
						  GValue       *values,
						  int           n_values);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_prepend          (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *parent);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_append           (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *parent);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
gboolean      sit_tree_store_is_ancestor      (SitTreeStore *tree_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *descendant);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
int           sit_tree_store_iter_depth       (SitTreeStore *tree_store,
					       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_clear            (SitTreeStore *tree_store);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
gboolean      sit_tree_store_iter_is_valid    (SitTreeStore *tree_store,
                                               SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_reorder          (SitTreeStore *tree_store,
                                               SitTreeIter  *parent,
                                               int          *new_order);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_swap             (SitTreeStore *tree_store,
                                               SitTreeIter  *a,
                                               SitTreeIter  *b);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_move_before      (SitTreeStore *tree_store,
                                               SitTreeIter  *iter,
                                               SitTreeIter  *position);
SIT_DEPRECATED_IN_4_10_FOR(SitTreeListModel)
void          sit_tree_store_move_after       (SitTreeStore *tree_store,
                                               SitTreeIter  *iter,
                                               SitTreeIter  *position);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeStore, g_object_unref)

G_END_DECLS


