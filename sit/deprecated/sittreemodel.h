/* sittreemodel.h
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

#include <glib-object.h>
#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_TREE_MODEL            (sit_tree_model_get_type ())
#define SIT_TREE_MODEL(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_MODEL, SitTreeModel))
#define SIT_IS_TREE_MODEL(obj)	       (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_MODEL))
#define SIT_TREE_MODEL_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_TREE_MODEL, SitTreeModelIface))

#define SIT_TYPE_TREE_ITER             (sit_tree_iter_get_type ())
#define SIT_TYPE_TREE_PATH             (sit_tree_path_get_type ())
#define SIT_TYPE_TREE_ROW_REFERENCE    (sit_tree_row_reference_get_type ())

typedef struct _SitTreeIter         SitTreeIter;
typedef struct _SitTreePath         SitTreePath;
typedef struct _SitTreeRowReference SitTreeRowReference;
typedef struct _SitTreeModel        SitTreeModel; /* Dummy typedef */
typedef struct _SitTreeModelIface   SitTreeModelIface;

/**
 * SitTreeModelForeachFunc:
 * @model: the `SitTreeModel` being iterated
 * @path: the current `SitTreePath`
 * @iter: the current `SitTreeIter`
 * @data: (closure): The user data passed to sit_tree_model_foreach()
 *
 * Type of the callback passed to sit_tree_model_foreach() to
 * iterate over the rows in a tree model.
 *
 * Returns: %TRUE to stop iterating, %FALSE to continue
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef gboolean (* SitTreeModelForeachFunc) (SitTreeModel *model, SitTreePath *path, SitTreeIter *iter, gpointer data);

/**
 * SitTreeModelFlags:
 * @SIT_TREE_MODEL_ITERS_PERSIST: iterators survive all signals
 *   emitted by the tree
 * @SIT_TREE_MODEL_LIST_ONLY: the model is a list only, and never
 *   has children
 *
 * These flags indicate various properties of a `SitTreeModel`.
 *
 * They are returned by [method@Sit.TreeModel.get_flags], and must be
 * static for the lifetime of the object. A more complete description
 * of %SIT_TREE_MODEL_ITERS_PERSIST can be found in the overview of
 * this section.
 *
 * Deprecated: 4.10: There is no replacement
 */
typedef enum
{
  SIT_TREE_MODEL_ITERS_PERSIST = 1 << 0,
  SIT_TREE_MODEL_LIST_ONLY = 1 << 1
} SitTreeModelFlags;

/**
 * SitTreeIter:
 * @stamp: a unique stamp to catch invalid iterators
 * @user_data: model-specific data
 * @user_data2: model-specific data
 * @user_data3: model-specific data
 *
 * The `SitTreeIter` is the primary structure
 * for accessing a `SitTreeModel`. Models are expected to put a unique
 * integer in the @stamp member, and put
 * model-specific data in the three @user_data
 * members.
 *
 * Deprecated: 4.10
 */
struct _SitTreeIter
{
  int stamp;
  gpointer user_data;
  gpointer user_data2;
  gpointer user_data3;
};

/**
 * SitTreeModelIface:
 * @row_changed: Signal emitted when a row in the model has changed.
 * @row_inserted: Signal emitted when a new row has been inserted in
 *    the model.
 * @row_has_child_toggled: Signal emitted when a row has gotten the
 *    first child row or lost its last child row.
 * @row_deleted: Signal emitted when a row has been deleted.
 * @rows_reordered: Signal emitted when the children of a node in the
 *    SitTreeModel have been reordered.
 * @get_flags: Get `SitTreeModelFlags` supported by this interface.
 * @get_n_columns: Get the number of columns supported by the model.
 * @get_column_type: Get the type of the column.
 * @get_iter: Sets iter to a valid iterator pointing to path.
 * @get_path: Gets a newly-created `SitTreePath` referenced by iter.
 * @get_value: Initializes and sets value to that at column.
 * @iter_next: Sets iter to point to the node following it at the
 *    current level.
 * @iter_previous: Sets iter to point to the previous node at the
 *    current level.
 * @iter_children: Sets iter to point to the first child of parent.
 * @iter_has_child: %TRUE if iter has children, %FALSE otherwise.
 * @iter_n_children: Gets the number of children that iter has.
 * @iter_nth_child: Sets iter to be the child of parent, using the
 *    given index.
 * @iter_parent: Sets iter to be the parent of child.
 * @ref_node: Lets the tree ref the node.
 * @unref_node: Lets the tree unref the node.
 */
struct _SitTreeModelIface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /* Signals */
  void         (* row_changed)           (SitTreeModel *tree_model,
					  SitTreePath  *path,
					  SitTreeIter  *iter);
  void         (* row_inserted)          (SitTreeModel *tree_model,
					  SitTreePath  *path,
					  SitTreeIter  *iter);
  void         (* row_has_child_toggled) (SitTreeModel *tree_model,
					  SitTreePath  *path,
					  SitTreeIter  *iter);
  void         (* row_deleted)           (SitTreeModel *tree_model,
					  SitTreePath  *path);
  void         (* rows_reordered)        (SitTreeModel *tree_model,
					  SitTreePath  *path,
					  SitTreeIter  *iter,
					  int          *new_order);

  /* Virtual Table */
  SitTreeModelFlags (* get_flags)  (SitTreeModel *tree_model);

  int          (* get_n_columns)   (SitTreeModel *tree_model);
  GType        (* get_column_type) (SitTreeModel *tree_model,
				    int           index_);
  gboolean     (* get_iter)        (SitTreeModel *tree_model,
				    SitTreeIter  *iter,
				    SitTreePath  *path);
  SitTreePath *(* get_path)        (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  void         (* get_value)       (SitTreeModel *tree_model,
				    SitTreeIter  *iter,
				    int           column,
				    GValue       *value);
  gboolean     (* iter_next)       (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  gboolean     (* iter_previous)   (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  gboolean     (* iter_children)   (SitTreeModel *tree_model,
				    SitTreeIter  *iter,
				    SitTreeIter  *parent);
  gboolean     (* iter_has_child)  (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  int          (* iter_n_children) (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  gboolean     (* iter_nth_child)  (SitTreeModel *tree_model,
				    SitTreeIter  *iter,
				    SitTreeIter  *parent,
				    int           n);
  gboolean     (* iter_parent)     (SitTreeModel *tree_model,
				    SitTreeIter  *iter,
				    SitTreeIter  *child);
  void         (* ref_node)        (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
  void         (* unref_node)      (SitTreeModel *tree_model,
				    SitTreeIter  *iter);
};


/* SitTreePath operations */
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_new              (void);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_new_from_string  (const char        *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_new_from_indices (int                first_index,
					     ...);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_new_from_indicesv (int              *indices,
					      gsize             length);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
char        *sit_tree_path_to_string        (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_new_first        (void);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void         sit_tree_path_append_index     (SitTreePath       *path,
					     int                index_);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void         sit_tree_path_prepend_index    (SitTreePath       *path,
					     int                index_);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int          sit_tree_path_get_depth        (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int         *sit_tree_path_get_indices      (SitTreePath       *path);

SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int         *sit_tree_path_get_indices_with_depth (SitTreePath *path,
						   int         *depth);

SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void         sit_tree_path_free             (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *sit_tree_path_copy             (const SitTreePath *path);
SIT_AVAILABLE_IN_ALL
GType        sit_tree_path_get_type         (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int          sit_tree_path_compare          (const SitTreePath *a,
					     const SitTreePath *b);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void         sit_tree_path_next             (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean     sit_tree_path_prev             (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean     sit_tree_path_up               (SitTreePath       *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void         sit_tree_path_down             (SitTreePath       *path);

SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean     sit_tree_path_is_ancestor      (SitTreePath       *path,
                                             SitTreePath       *descendant);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean     sit_tree_path_is_descendant    (SitTreePath       *path,
                                             SitTreePath       *ancestor);

/**
 * SitTreeRowReference:
 *
 * A SitTreeRowReference tracks model changes so that it always refers to the
 * same row (a `SitTreePath` refers to a position, not a fixed row). Create a
 * new SitTreeRowReference with sit_tree_row_reference_new().
 *
 * Deprecated: 4.10: Use [iface@Gio.ListModel] instead
 */

SIT_AVAILABLE_IN_ALL
GType                sit_tree_row_reference_get_type (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeRowReference *sit_tree_row_reference_new       (SitTreeModel        *model,
						       SitTreePath         *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeRowReference *sit_tree_row_reference_new_proxy (GObject             *proxy,
						       SitTreeModel        *model,
						       SitTreePath         *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath         *sit_tree_row_reference_get_path  (SitTreeRowReference *reference);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeModel        *sit_tree_row_reference_get_model (SitTreeRowReference *reference);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean             sit_tree_row_reference_valid     (SitTreeRowReference *reference);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeRowReference *sit_tree_row_reference_copy      (SitTreeRowReference *reference);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void                 sit_tree_row_reference_free      (SitTreeRowReference *reference);
/* These two functions are only needed if you created the row reference with a
 * proxy object */
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void                 sit_tree_row_reference_inserted  (GObject     *proxy,
						       SitTreePath *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void                 sit_tree_row_reference_deleted   (GObject     *proxy,
						       SitTreePath *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void                 sit_tree_row_reference_reordered (GObject     *proxy,
						       SitTreePath *path,
						       SitTreeIter *iter,
						       int         *new_order);

/* SitTreeIter operations */
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeIter *     sit_tree_iter_copy             (SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_iter_free             (SitTreeIter  *iter);
SIT_AVAILABLE_IN_ALL
GType             sit_tree_iter_get_type         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
GType             sit_tree_model_get_type        (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreeModelFlags sit_tree_model_get_flags       (SitTreeModel *tree_model);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int               sit_tree_model_get_n_columns   (SitTreeModel *tree_model);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
GType             sit_tree_model_get_column_type (SitTreeModel *tree_model,
						  int           index_);


/* Iterator movement */
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_get_iter        (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  SitTreePath  *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_get_iter_from_string (SitTreeModel *tree_model,
						       SitTreeIter  *iter,
						       const char   *path_string);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
char *           sit_tree_model_get_string_from_iter (SitTreeModel *tree_model,
                                                       SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_get_iter_first  (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
SitTreePath *     sit_tree_model_get_path        (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_get_value       (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  int           column,
						  GValue       *value);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_previous   (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_next       (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_children   (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  SitTreeIter  *parent);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_has_child  (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
int               sit_tree_model_iter_n_children (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_nth_child  (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  SitTreeIter  *parent,
						  int           n);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
gboolean          sit_tree_model_iter_parent     (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  SitTreeIter  *child);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_ref_node        (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_unref_node      (SitTreeModel *tree_model,
						  SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_get             (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  ...);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_get_valist      (SitTreeModel *tree_model,
						  SitTreeIter  *iter,
						  va_list       var_args);


SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void              sit_tree_model_foreach         (SitTreeModel            *model,
						  SitTreeModelForeachFunc  func,
						  gpointer                 user_data);

/* Signals */
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_row_changed           (SitTreeModel *tree_model,
					   SitTreePath  *path,
					   SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_row_inserted          (SitTreeModel *tree_model,
					   SitTreePath  *path,
					   SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_row_has_child_toggled (SitTreeModel *tree_model,
					   SitTreePath  *path,
					   SitTreeIter  *iter);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_row_deleted           (SitTreeModel *tree_model,
					   SitTreePath  *path);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_rows_reordered        (SitTreeModel *tree_model,
					   SitTreePath  *path,
					   SitTreeIter  *iter,
					   int          *new_order);
SIT_DEPRECATED_IN_4_10_FOR(GListModel)
void sit_tree_model_rows_reordered_with_length (SitTreeModel *tree_model,
						SitTreePath  *path,
						SitTreeIter  *iter,
						int          *new_order,
						int           length);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeModel, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeIter, sit_tree_iter_free)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreePath, sit_tree_path_free)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeRowReference, sit_tree_row_reference_free)

G_END_DECLS

