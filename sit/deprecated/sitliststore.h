/* sitliststore.h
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


#define SIT_TYPE_LIST_STORE	       (sit_list_store_get_type ())
#define SIT_LIST_STORE(obj)	       (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LIST_STORE, SitListStore))
#define SIT_LIST_STORE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_LIST_STORE, SitListStoreClass))
#define SIT_IS_LIST_STORE(obj)	       (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LIST_STORE))
#define SIT_IS_LIST_STORE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_LIST_STORE))
#define SIT_LIST_STORE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_LIST_STORE, SitListStoreClass))

typedef struct _SitListStore              SitListStore;
typedef struct _SitListStorePrivate       SitListStorePrivate;
typedef struct _SitListStoreClass         SitListStoreClass;

struct _SitListStore
{
  GObject parent;

  /*< private >*/
  SitListStorePrivate *priv;
};

struct _SitListStoreClass
{
  GObjectClass parent_class;

  /*< private >*/
  gpointer padding[8];
};


SIT_AVAILABLE_IN_ALL
GType         sit_list_store_get_type         (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
SitListStore *sit_list_store_new              (int           n_columns,
					       ...);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
SitListStore *sit_list_store_newv             (int           n_columns,
					       GType        *types);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_set_column_types (SitListStore *list_store,
					       int           n_columns,
					       GType        *types);

/* NOTE: use sit_tree_model_get to get values from a SitListStore */

SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_set_value        (SitListStore *list_store,
					       SitTreeIter  *iter,
					       int           column,
					       GValue       *value);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_set              (SitListStore *list_store,
					       SitTreeIter  *iter,
					       ...);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_set_valuesv      (SitListStore *list_store,
					       SitTreeIter  *iter,
					       int          *columns,
					       GValue       *values,
					       int           n_values);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_set_valist       (SitListStore *list_store,
					       SitTreeIter  *iter,
					       va_list       var_args);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
gboolean      sit_list_store_remove           (SitListStore *list_store,
					       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_insert           (SitListStore *list_store,
					       SitTreeIter  *iter,
					       int           position);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_insert_before    (SitListStore *list_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *sibling);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_insert_after     (SitListStore *list_store,
					       SitTreeIter  *iter,
					       SitTreeIter  *sibling);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_insert_with_values  (SitListStore *list_store,
						  SitTreeIter  *iter,
						  int           position,
						  ...);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_insert_with_valuesv (SitListStore *list_store,
						  SitTreeIter  *iter,
						  int           position,
						  int          *columns,
						  GValue       *values,
						  int           n_values);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_prepend          (SitListStore *list_store,
					       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_append           (SitListStore *list_store,
					       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_clear            (SitListStore *list_store);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
gboolean      sit_list_store_iter_is_valid    (SitListStore *list_store,
                                               SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_reorder          (SitListStore *store,
                                               int          *new_order);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_swap             (SitListStore *store,
                                               SitTreeIter  *a,
                                               SitTreeIter  *b);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_move_after       (SitListStore *store,
                                               SitTreeIter  *iter,
                                               SitTreeIter  *position);
SIT_DEPRECATED_IN_4_10_FOR(GListStore)
void          sit_list_store_move_before      (SitListStore *store,
                                               SitTreeIter  *iter,
                                               SitTreeIter  *position);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitListStore, g_object_unref)

G_END_DECLS


