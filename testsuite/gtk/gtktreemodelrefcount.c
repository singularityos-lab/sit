/* gtktreemodelrefcount.c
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

#include "config.h"
#include "gtktreemodelrefcount.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* The purpose of this SitTreeModel is to keep record of the reference count
 * of each node.  The reference count does not effect the functioning of
 * the model in any way.  Because this model is a subclass of SitTreeStore,
 * the SitTreeStore API should be used to add to and remove nodes from
 * this model.  We depend on the iter format of SitTreeStore, which means
 * that this model needs to be revised in case the iter format of
 * SitTreeStore is modified.  Currently, we make use of the fact that
 * the value stored in the user_data field is unique for each node.
 */

struct _SitTreeModelRefCountPrivate
{
  GHashTable *node_hash;
};

typedef struct
{
  int ref_count;
}
NodeInfo;


static void      sit_tree_model_ref_count_tree_model_init (SitTreeModelIface *iface);
static void      sit_tree_model_ref_count_finalize        (GObject           *object);

static NodeInfo *node_info_new                            (void);
static void      node_info_free                           (NodeInfo          *info);

/* SitTreeModel interface */
static void      sit_tree_model_ref_count_ref_node        (SitTreeModel      *model,
                                                           SitTreeIter       *iter);
static void      sit_tree_model_ref_count_unref_node      (SitTreeModel      *model,
                                                           SitTreeIter       *iter);


G_DEFINE_TYPE_WITH_CODE (SitTreeModelRefCount, sit_tree_model_ref_count, SIT_TYPE_TREE_STORE,
                         G_ADD_PRIVATE (SitTreeModelRefCount)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TREE_MODEL,
                                                sit_tree_model_ref_count_tree_model_init))

static void
row_removed (SitTreeModelRefCount *ref_model,
             SitTreePath *path)
{
  GHashTableIter iter;
  SitTreeIter tree_iter;

  if (!sit_tree_model_get_iter_first (SIT_TREE_MODEL (ref_model), &tree_iter))
    {
      g_hash_table_remove_all (ref_model->priv->node_hash);
      return;
    }

  g_hash_table_iter_init (&iter, ref_model->priv->node_hash);

  while (g_hash_table_iter_next (&iter, &tree_iter.user_data, NULL))
    {
      if (!sit_tree_store_iter_is_valid (SIT_TREE_STORE (ref_model), &tree_iter))
        g_hash_table_iter_remove (&iter);
    }
}

static void
sit_tree_model_ref_count_init (SitTreeModelRefCount *ref_model)
{
  ref_model->priv = sit_tree_model_ref_count_get_instance_private (ref_model); 

  ref_model->priv->node_hash = g_hash_table_new_full (g_direct_hash,
                                                      g_direct_equal,
                                                      NULL,
                                                      (GDestroyNotify)node_info_free);

  g_signal_connect (ref_model, "row-deleted", G_CALLBACK (row_removed), NULL);
}

static void
sit_tree_model_ref_count_class_init (SitTreeModelRefCountClass *ref_model_class)
{
  G_OBJECT_CLASS (ref_model_class)->finalize = sit_tree_model_ref_count_finalize;
}

static void
sit_tree_model_ref_count_tree_model_init (SitTreeModelIface *iface)
{
  iface->ref_node = sit_tree_model_ref_count_ref_node;
  iface->unref_node = sit_tree_model_ref_count_unref_node;
}

static void
sit_tree_model_ref_count_finalize (GObject *object)
{
  SitTreeModelRefCount *ref_model = SIT_TREE_MODEL_REF_COUNT (object);

  if (ref_model->priv->node_hash)
    {
      g_hash_table_destroy (ref_model->priv->node_hash);
      ref_model->priv->node_hash = NULL;
    }

  G_OBJECT_CLASS (sit_tree_model_ref_count_parent_class)->finalize (object);
}


static NodeInfo *
node_info_new (void)
{
  NodeInfo *info = g_new (NodeInfo, 1);
  info->ref_count = 0;

  return info;
}

static void
node_info_free (NodeInfo *info)
{
  g_free (info);
}

static void
sit_tree_model_ref_count_ref_node (SitTreeModel *model,
                                   SitTreeIter  *iter)
{
  NodeInfo *info;
  SitTreeModelRefCount *ref_model = SIT_TREE_MODEL_REF_COUNT (model);

  info = g_hash_table_lookup (ref_model->priv->node_hash, iter->user_data);
  if (!info)
    {
      info = node_info_new ();

      g_hash_table_insert (ref_model->priv->node_hash, iter->user_data, info);
    }

  info->ref_count++;
}

static void
sit_tree_model_ref_count_unref_node (SitTreeModel *model,
                                     SitTreeIter  *iter)
{
  NodeInfo *info;
  SitTreeModelRefCount *ref_model = SIT_TREE_MODEL_REF_COUNT (model);

  info = g_hash_table_lookup (ref_model->priv->node_hash, iter->user_data);
  g_assert_nonnull (info);
  g_assert_cmpint (info->ref_count, >, 0);

  info->ref_count--;
}


SitTreeModel *
sit_tree_model_ref_count_new (void)
{
  SitTreeModel *retval;

  retval = g_object_new (sit_tree_model_ref_count_get_type (), NULL);

  return retval;
}

static void
dump_iter (SitTreeModelRefCount *ref_model,
           SitTreeIter          *iter)
{
  char *path_str;
  NodeInfo *info;
  SitTreePath *path;

  path = sit_tree_model_get_path (SIT_TREE_MODEL (ref_model), iter);
  path_str = sit_tree_path_to_string (path);
  sit_tree_path_free (path);

  info = g_hash_table_lookup (ref_model->priv->node_hash, iter->user_data);
  if (!info)
    g_print ("%-16s ref_count=0\n", path_str);
  else
    g_print ("%-16s ref_count=%d\n", path_str, info->ref_count);

  g_free (path_str);
}

static void
sit_tree_model_ref_count_dump_recurse (SitTreeModelRefCount *ref_model,
                                       SitTreeIter          *iter)
{
  do
    {
      SitTreeIter child;

      dump_iter (ref_model, iter);

      if (sit_tree_model_iter_children (SIT_TREE_MODEL (ref_model),
                                        &child, iter))
        sit_tree_model_ref_count_dump_recurse (ref_model, &child);
    }
  while (sit_tree_model_iter_next (SIT_TREE_MODEL (ref_model), iter));
}

void
sit_tree_model_ref_count_dump (SitTreeModelRefCount *ref_model)
{
  SitTreeIter iter;

  if (!sit_tree_model_get_iter_first (SIT_TREE_MODEL (ref_model), &iter))
    return;

  sit_tree_model_ref_count_dump_recurse (ref_model, &iter);
}

static gboolean
check_iter (SitTreeModelRefCount *ref_model,
            SitTreeIter          *iter,
            int                   expected_ref_count,
            gboolean              may_assert)
{
  NodeInfo *info;

  if (may_assert)
    g_assert_true (sit_tree_store_iter_is_valid (SIT_TREE_STORE (ref_model), iter));

  info = g_hash_table_lookup (ref_model->priv->node_hash, iter->user_data);
  if (!info)
    {
      if (expected_ref_count == 0)
        return TRUE;
      else
        {
          if (may_assert)
            g_error ("Expected ref count %d, but node has never been referenced.", expected_ref_count);
          return FALSE;
        }
    }

  if (may_assert)
    {
      if (expected_ref_count == 0)
        g_assert_cmpint (expected_ref_count, ==, info->ref_count);
      else
        g_assert_cmpint (expected_ref_count, <=, info->ref_count);
    }

  return expected_ref_count == info->ref_count;
}

gboolean
sit_tree_model_ref_count_check_level (SitTreeModelRefCount *ref_model,
                                      SitTreeIter          *parent,
                                      int                   expected_ref_count,
                                      gboolean              recurse,
                                      gboolean              may_assert)
{
  SitTreeIter iter;

  if (!sit_tree_model_iter_children (SIT_TREE_MODEL (ref_model),
                                     &iter, parent))
    return TRUE;

  do
    {
      if (!check_iter (ref_model, &iter, expected_ref_count, may_assert))
        return FALSE;

      if (recurse &&
          sit_tree_model_iter_has_child (SIT_TREE_MODEL (ref_model), &iter))
        {
          if (!sit_tree_model_ref_count_check_level (ref_model, &iter,
                                                     expected_ref_count,
                                                     recurse, may_assert))
            return FALSE;
        }
    }
  while (sit_tree_model_iter_next (SIT_TREE_MODEL (ref_model), &iter));

  return TRUE;
}

gboolean
sit_tree_model_ref_count_check_node (SitTreeModelRefCount *ref_model,
                                     SitTreeIter          *iter,
                                     int                   expected_ref_count,
                                     gboolean              may_assert)
{
  return check_iter (ref_model, iter, expected_ref_count, may_assert);
}
