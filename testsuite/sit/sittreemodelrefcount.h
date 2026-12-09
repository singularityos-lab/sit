/* sittreemodelrefcount.h
 * Copyright (C) 2011  Kristian Rietveld <kris@gtk.org>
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

#include <sit/sit.h>

G_BEGIN_DECLS

#define SIT_TYPE_TREE_MODEL_REF_COUNT              (sit_tree_model_ref_count_get_type ())
#define SIT_TREE_MODEL_REF_COUNT(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_MODEL_REF_COUNT, SitTreeModelRefCount))
#define SIT_TREE_MODEL_REF_COUNT_CLASS(vtable)     (G_TYPE_CHECK_CLASS_CAST ((vtable), SIT_TYPE_TREE_MODEL_REF_COUNT, SitTreeModelRefCountClass))
#define SIT_IS_TREE_MODEL_REF_COUNT(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_MODEL_REF_COUNT))
#define SIT_IS_TREE_MODEL_REF_COUNT_CLASS(vtable)  (G_TYPE_CHECK_CLASS_TYPE ((vtable), SIT_TYPE_TREE_MODEL_REF_COUNT))
#define SIT_TREE_MODEL_REF_COUNT_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TREE_MODEL_REF_COUNT, SitTreeModelRefCountClass))


typedef struct _SitTreeModelRefCount        SitTreeModelRefCount;
typedef struct _SitTreeModelRefCountClass   SitTreeModelRefCountClass;
typedef struct _SitTreeModelRefCountPrivate SitTreeModelRefCountPrivate;

struct _SitTreeModelRefCount
{
  SitTreeStore parent;

  /* < private > */
  SitTreeModelRefCountPrivate *priv;
};

struct _SitTreeModelRefCountClass
{
  SitTreeStoreClass parent_class;
};


GType         sit_tree_model_ref_count_get_type    (void) G_GNUC_CONST;
SitTreeModel *sit_tree_model_ref_count_new         (void);

void          sit_tree_model_ref_count_dump        (SitTreeModelRefCount *ref_model);
gboolean      sit_tree_model_ref_count_check_level (SitTreeModelRefCount *ref_model,
                                                    SitTreeIter          *parent,
                                                    int                   expected_ref_count,
                                                    gboolean              recurse,
                                                    gboolean              may_assert);
gboolean      sit_tree_model_ref_count_check_node  (SitTreeModelRefCount *ref_model,
                                                    SitTreeIter          *iter,
                                                    int                   expected_ref_count,
                                                    gboolean              may_assert);

/* A couple of helpers for the tests.  Since this model will never be used
 * outside of unit tests anyway, it is probably fine to have these here
 * without namespacing.
 */

static inline void
assert_entire_model_unreferenced (SitTreeModelRefCount *ref_model)
{
  sit_tree_model_ref_count_check_level (ref_model, NULL, 0, TRUE, TRUE);
}

static inline void
assert_root_level_unreferenced (SitTreeModelRefCount *ref_model)
{
  sit_tree_model_ref_count_check_level (ref_model, NULL, 0, FALSE, TRUE);
}

static inline void
assert_level_unreferenced (SitTreeModelRefCount *ref_model,
                           SitTreeIter          *iter)
{
  sit_tree_model_ref_count_check_level (ref_model, iter, 0, FALSE, TRUE);
}

static inline void
assert_entire_model_referenced (SitTreeModelRefCount *ref_model,
                                int                   ref_count)
{
  sit_tree_model_ref_count_check_level (ref_model, NULL, ref_count, TRUE, TRUE);
}

static inline void
assert_not_entire_model_referenced (SitTreeModelRefCount *ref_model,
                                    int                   ref_count)
{
  g_assert_cmpint (sit_tree_model_ref_count_check_level (ref_model, NULL,
                                                         ref_count,
                                                         TRUE, FALSE),
                   ==, FALSE);
}

static inline void
assert_root_level_referenced (SitTreeModelRefCount *ref_model,
                              int                   ref_count)
{
  sit_tree_model_ref_count_check_level (ref_model, NULL, ref_count,
                                        FALSE, TRUE);
}

static inline void
assert_level_referenced (SitTreeModelRefCount *ref_model,
                         int                   ref_count,
                         SitTreeIter          *iter)
{
  sit_tree_model_ref_count_check_level (ref_model, iter, ref_count,
                                        FALSE, TRUE);
}

static inline void
assert_node_ref_count (SitTreeModelRefCount *ref_model,
                       SitTreeIter          *iter,
                       int                   ref_count)
{
  sit_tree_model_ref_count_check_node (ref_model, iter, ref_count, TRUE);
}
