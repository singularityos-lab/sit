/* sittreerbtree.c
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

#include "config.h"
#include "sittreerbtreeprivate.h"
#include "sitdebug.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitTreeRBNode *sit_tree_rbnode_new                (SitTreeRBTree *tree,
                                                          int            height);
static void        sit_tree_rbnode_free               (SitTreeRBNode *node);
static void        sit_tree_rbnode_rotate_left        (SitTreeRBTree *tree,
                                                       SitTreeRBNode *node);
static void        sit_tree_rbnode_rotate_right       (SitTreeRBTree *tree,
                                                       SitTreeRBNode *node);
static void        sit_tree_rbtree_insert_fixup       (SitTreeRBTree *tree,
                                                       SitTreeRBNode *node);
static void        sit_tree_rbtree_remove_node_fixup  (SitTreeRBTree *tree,
                                                       SitTreeRBNode *node,
                                                       SitTreeRBNode *parent);
static inline void fixup_validation              (SitTreeRBTree *tree,
                                                  SitTreeRBNode *node);
static inline void fixup_total_count             (SitTreeRBTree *tree,
                                                  SitTreeRBNode *node);
static void        sit_tree_rbtree_test               (const char    *where,
                                                       SitTreeRBTree *tree);
static void        sit_tree_rbtree_debug_spew         (SitTreeRBTree *tree,
                                                       GString       *s);

static const SitTreeRBNode nil =
{
  /* .flags = */ SIT_TREE_RBNODE_BLACK,

  /* rest is NULL */
};

gboolean
sit_tree_rbtree_is_nil (SitTreeRBNode *node)
{
  return node == &nil;
}

static SitTreeRBNode *
sit_tree_rbnode_new (SitTreeRBTree *tree,
                     int            height)
{
  SitTreeRBNode *node = g_slice_new (SitTreeRBNode);

  node->left = (SitTreeRBNode *) &nil;
  node->right = (SitTreeRBNode *) &nil;
  node->parent = (SitTreeRBNode *) &nil;
  node->flags = SIT_TREE_RBNODE_RED;
  node->total_count = 1;
  node->count = 1;
  node->children = NULL;
  node->offset = height;
  return node;
}

static void
sit_tree_rbnode_free (SitTreeRBNode *node)
{
  g_slice_free (SitTreeRBNode, node);
}

static void
sit_tree_rbnode_rotate_left (SitTreeRBTree *tree,
                             SitTreeRBNode *node)
{
  int node_height, right_height;
  SitTreeRBNode *right;

  g_return_if_fail (!sit_tree_rbtree_is_nil (node));
  g_return_if_fail (!sit_tree_rbtree_is_nil (node->right));

  right = node->right;

  node_height = SIT_TREE_RBNODE_GET_HEIGHT (node);
  right_height = SIT_TREE_RBNODE_GET_HEIGHT (right);
  node->right = right->left;
  if (!sit_tree_rbtree_is_nil (right->left))
    right->left->parent = node;

  right->parent = node->parent;
  if (!sit_tree_rbtree_is_nil (node->parent))
    {
      if (node == node->parent->left)
        node->parent->left = right;
      else
        node->parent->right = right;
    }
  else
    {
      tree->root = right;
    }

  right->left = node;
  node->parent = right;

  node->count = 1 + node->left->count + node->right->count;
  right->count = 1 + right->left->count + right->right->count;

  node->offset = node_height + node->left->offset + node->right->offset +
                 (node->children ? node->children->root->offset : 0);
  right->offset = right_height + right->left->offset + right->right->offset +
                  (right->children ? right->children->root->offset : 0);

  fixup_validation (tree, node);
  fixup_validation (tree, right);
  fixup_total_count (tree, node);
  fixup_total_count (tree, right);
}

static void
sit_tree_rbnode_rotate_right (SitTreeRBTree *tree,
                              SitTreeRBNode *node)
{
  int node_height, left_height;
  SitTreeRBNode *left;

  g_return_if_fail (!sit_tree_rbtree_is_nil (node));
  g_return_if_fail (!sit_tree_rbtree_is_nil (node->left));

  left = node->left;

  node_height = SIT_TREE_RBNODE_GET_HEIGHT (node);
  left_height = SIT_TREE_RBNODE_GET_HEIGHT (left);

  node->left = left->right;
  if (!sit_tree_rbtree_is_nil (left->right))
    left->right->parent = node;

  left->parent = node->parent;
  if (!sit_tree_rbtree_is_nil (node->parent))
    {
      if (node == node->parent->right)
        node->parent->right = left;
      else
        node->parent->left = left;
    }
  else
    {
      tree->root = left;
    }

  /* link node and left */
  left->right = node;
  node->parent = left;

  node->count = 1 + node->left->count + node->right->count;
  left->count = 1 + left->left->count + left->right->count;

  node->offset = node_height + node->left->offset + node->right->offset +
                 (node->children ? node->children->root->offset : 0);
  left->offset = left_height + left->left->offset + left->right->offset +
                 (left->children ? left->children->root->offset : 0);

  fixup_validation (tree, node);
  fixup_validation (tree, left);
  fixup_total_count (tree, node);
  fixup_total_count (tree, left);
}

static void
sit_tree_rbtree_insert_fixup (SitTreeRBTree *tree,
                              SitTreeRBNode *node)
{
  /* check Red-Black properties */
  while (node != tree->root && SIT_TREE_RBNODE_GET_COLOR (node->parent) == SIT_TREE_RBNODE_RED)
    {
      /* we have a violation */
      if (node->parent == node->parent->parent->left)
        {
          SitTreeRBNode *y = node->parent->parent->right;
          if (SIT_TREE_RBNODE_GET_COLOR (y) == SIT_TREE_RBNODE_RED)
            {
              /* uncle is SIT_TREE_RBNODE_RED */
              SIT_TREE_RBNODE_SET_COLOR (node->parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (y, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (node->parent->parent, SIT_TREE_RBNODE_RED);
              node = node->parent->parent;
            }
          else
            {
              /* uncle is SIT_TREE_RBNODE_BLACK */
              if (node == node->parent->right)
                {
                  /* make node a left child */
                  node = node->parent;
                  sit_tree_rbnode_rotate_left (tree, node);
                }

              /* recolor and rotate */
              SIT_TREE_RBNODE_SET_COLOR (node->parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (node->parent->parent, SIT_TREE_RBNODE_RED);
              sit_tree_rbnode_rotate_right (tree, node->parent->parent);
            }
        }
      else
        {
          /* mirror image of above code */
          SitTreeRBNode *y = node->parent->parent->left;
          if (SIT_TREE_RBNODE_GET_COLOR (y) == SIT_TREE_RBNODE_RED)
            {
              /* uncle is SIT_TREE_RBNODE_RED */
              SIT_TREE_RBNODE_SET_COLOR (node->parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (y, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (node->parent->parent, SIT_TREE_RBNODE_RED);
              node = node->parent->parent;
            }
          else
            {
              /* uncle is SIT_TREE_RBNODE_BLACK */
              if (node == node->parent->left)
                {
                  node = node->parent;
                  sit_tree_rbnode_rotate_right (tree, node);
                }
              SIT_TREE_RBNODE_SET_COLOR (node->parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (node->parent->parent, SIT_TREE_RBNODE_RED);
              sit_tree_rbnode_rotate_left (tree, node->parent->parent);
            }
        }
    }
  SIT_TREE_RBNODE_SET_COLOR (tree->root, SIT_TREE_RBNODE_BLACK);
}

static void
sit_tree_rbtree_remove_node_fixup (SitTreeRBTree *tree,
                                   SitTreeRBNode *node,
                                   SitTreeRBNode *parent)
{
  while (node != tree->root && SIT_TREE_RBNODE_GET_COLOR (node) == SIT_TREE_RBNODE_BLACK)
    {
      if (node == parent->left)
        {
          SitTreeRBNode *w = parent->right;
          if (SIT_TREE_RBNODE_GET_COLOR (w) == SIT_TREE_RBNODE_RED)
            {
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (parent, SIT_TREE_RBNODE_RED);
              sit_tree_rbnode_rotate_left (tree, parent);
              w = parent->right;
            }
          g_assert (w);
          if (SIT_TREE_RBNODE_GET_COLOR (w->left) == SIT_TREE_RBNODE_BLACK && SIT_TREE_RBNODE_GET_COLOR (w->right) == SIT_TREE_RBNODE_BLACK)
            {
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_RED);
              node = parent;
            }
          else
            {
              if (SIT_TREE_RBNODE_GET_COLOR (w->right) == SIT_TREE_RBNODE_BLACK)
                {
                  SIT_TREE_RBNODE_SET_COLOR (w->left, SIT_TREE_RBNODE_BLACK);
                  SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_RED);
                  sit_tree_rbnode_rotate_right (tree, w);
                  w = parent->right;
                }
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_GET_COLOR (parent));
              SIT_TREE_RBNODE_SET_COLOR (parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (w->right, SIT_TREE_RBNODE_BLACK);
              sit_tree_rbnode_rotate_left (tree, parent);
              node = tree->root;
            }
        }
      else
        {
          SitTreeRBNode *w = parent->left;
          if (SIT_TREE_RBNODE_GET_COLOR (w) == SIT_TREE_RBNODE_RED)
            {
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (parent, SIT_TREE_RBNODE_RED);
              sit_tree_rbnode_rotate_right (tree, parent);
              w = parent->left;
            }
          g_assert (w);
          if (SIT_TREE_RBNODE_GET_COLOR (w->right) == SIT_TREE_RBNODE_BLACK && SIT_TREE_RBNODE_GET_COLOR (w->left) == SIT_TREE_RBNODE_BLACK)
            {
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_RED);
              node = parent;
            }
          else
            {
              if (SIT_TREE_RBNODE_GET_COLOR (w->left) == SIT_TREE_RBNODE_BLACK)
                {
                  SIT_TREE_RBNODE_SET_COLOR (w->right, SIT_TREE_RBNODE_BLACK);
                  SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_RED);
                  sit_tree_rbnode_rotate_left (tree, w);
                  w = parent->left;
                }
              SIT_TREE_RBNODE_SET_COLOR (w, SIT_TREE_RBNODE_GET_COLOR (parent));
              SIT_TREE_RBNODE_SET_COLOR (parent, SIT_TREE_RBNODE_BLACK);
              SIT_TREE_RBNODE_SET_COLOR (w->left, SIT_TREE_RBNODE_BLACK);
              sit_tree_rbnode_rotate_right (tree, parent);
              node = tree->root;
            }
        }

      parent = node->parent;
    }
  SIT_TREE_RBNODE_SET_COLOR (node, SIT_TREE_RBNODE_BLACK);
}

SitTreeRBTree *
sit_tree_rbtree_new (void)
{
  SitTreeRBTree *retval;

  retval = g_new (SitTreeRBTree, 1);
  retval->parent_tree = NULL;
  retval->parent_node = NULL;

  retval->root = (SitTreeRBNode *) &nil;

  return retval;
}

static void
sit_tree_rbtree_free_helper (SitTreeRBTree *tree,
                             SitTreeRBNode *node,
                             gpointer       data)
{
  if (node->children)
    sit_tree_rbtree_free (node->children);

  sit_tree_rbnode_free (node);
}

void
sit_tree_rbtree_free (SitTreeRBTree *tree)
{
  sit_tree_rbtree_traverse (tree,
                            tree->root,
                            G_POST_ORDER,
                            sit_tree_rbtree_free_helper,
                            NULL);

  if (tree->parent_node &&
      tree->parent_node->children == tree)
    tree->parent_node->children = NULL;
  g_free (tree);
}

static void
sit_rbnode_adjust (SitTreeRBTree *tree,
                   SitTreeRBNode *node,
                   int            count_diff,
                   int            total_count_diff,
                   int            offset_diff)
{
  while (tree && node && !sit_tree_rbtree_is_nil (node))
    {
      fixup_validation (tree, node);
      node->offset += offset_diff;
      node->count += count_diff;
      node->total_count += total_count_diff;

      node = node->parent;
      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;
          count_diff = 0;
        }
    }
}

void
sit_tree_rbtree_remove (SitTreeRBTree *tree)
{
  SitTreeRBTree *tmp_tree;

  if (SIT_DEBUG_CHECK (TREE))
    sit_tree_rbtree_test (G_STRLOC, tree);

  /* ugly hack to make fixup_validation work in the first iteration of the
   * loop below */
  SIT_TREE_RBNODE_UNSET_FLAG (tree->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID);

  sit_rbnode_adjust (tree->parent_tree,
                     tree->parent_node,
                     0,
                     -(int) tree->root->total_count,
                     -tree->root->offset);

  tmp_tree = tree->parent_tree;

  sit_tree_rbtree_free (tree);

  if (SIT_DEBUG_CHECK (TREE))
    sit_tree_rbtree_test (G_STRLOC, tmp_tree);
}


SitTreeRBNode *
sit_tree_rbtree_insert_after (SitTreeRBTree *tree,
                              SitTreeRBNode *current,
                              int            height,
                              gboolean       valid)
{
  SitTreeRBNode *node;
  gboolean right = TRUE;

  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("");
      g_string_append_printf (s, "sit_tree_rbtree_insert_after: %p\n", current);
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }

  if (current != NULL && !sit_tree_rbtree_is_nil (current->right))
    {
      current = current->right;
      while (!sit_tree_rbtree_is_nil (current->left))
        current = current->left;
      right = FALSE;
    }
  /* setup new node */
  node = sit_tree_rbnode_new (tree, height);

  /* insert node in tree */
  if (current)
    {
      node->parent = current;
      if (right)
        current->right = node;
      else
        current->left = node;
      sit_rbnode_adjust (tree, node->parent,
                         1, 1, height);
    }
  else
    {
      g_assert (sit_tree_rbtree_is_nil (tree->root));
      tree->root = node;
      sit_rbnode_adjust (tree->parent_tree, tree->parent_node,
                         0, 1, height);
    }

  if (valid)
    sit_tree_rbtree_node_mark_valid (tree, node);
  else
    sit_tree_rbtree_node_mark_invalid (tree, node);

  sit_tree_rbtree_insert_fixup (tree, node);

  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("sit_tree_rbtree_insert_after finished...\n");
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }

  return node;
}

SitTreeRBNode *
sit_tree_rbtree_insert_before (SitTreeRBTree *tree,
                               SitTreeRBNode *current,
                               int            height,
                               gboolean       valid)
{
  SitTreeRBNode *node;
  gboolean left = TRUE;

  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("");
      g_string_append_printf (s, "sit_tree_rbtree_insert_before: %p\n", current);
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }

  if (current != NULL && !sit_tree_rbtree_is_nil (current->left))
    {
      current = current->left;
      while (!sit_tree_rbtree_is_nil (current->right))
        current = current->right;
      left = FALSE;
    }

  /* setup new node */
  node = sit_tree_rbnode_new (tree, height);

  /* insert node in tree */
  if (current)
    {
      node->parent = current;
      if (left)
        current->left = node;
      else
        current->right = node;
      sit_rbnode_adjust (tree, node->parent,
                         1, 1, height);
    }
  else
    {
      g_assert (sit_tree_rbtree_is_nil (tree->root));
      tree->root = node;
      sit_rbnode_adjust (tree->parent_tree, tree->parent_node,
                         0, 1, height);
    }

  if (valid)
    sit_tree_rbtree_node_mark_valid (tree, node);
  else
    sit_tree_rbtree_node_mark_invalid (tree, node);

  sit_tree_rbtree_insert_fixup (tree, node);

  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("sit_tree_rbtree_insert_before finished...\n");
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }

  return node;
}

SitTreeRBNode *
sit_tree_rbtree_find_count (SitTreeRBTree *tree,
                            int            count)
{
  SitTreeRBNode *node;

  node = tree->root;
  while (!sit_tree_rbtree_is_nil (node) && (node->left->count + 1 != count))
    {
      if (node->left->count >= count)
        node = node->left;
      else
        {
          count -= (node->left->count + 1);
          node = node->right;
        }
    }
  if (sit_tree_rbtree_is_nil (node))
    return NULL;
  return node;
}

void
sit_tree_rbtree_node_set_height (SitTreeRBTree *tree,
                                 SitTreeRBNode *node,
                                 int            height)
{
  int diff = height - SIT_TREE_RBNODE_GET_HEIGHT (node);

  if (diff == 0)
    return;

  sit_rbnode_adjust (tree, node, 0, 0, diff);

  if (SIT_DEBUG_CHECK (TREE))
    sit_tree_rbtree_test (G_STRLOC, tree);
}

void
sit_tree_rbtree_node_mark_invalid (SitTreeRBTree *tree,
                                   SitTreeRBNode *node)
{
  if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID))
    return;

  SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_INVALID);
  do
    {
      if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID))
        return;
      SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);
      node = node->parent;
      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;
        }
    }
  while (node);
}

#if 0
/* Draconian version. */
void
sit_tree_rbtree_node_mark_invalid (SitTreeRBTree *tree,
                                   SitTreeRBNode *node)
{
  SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_INVALID);
  do
    {
      fixup_validation (tree, node);
      node = node->parent;
      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;
        }
    }
  while (node);
}
#endif

void
sit_tree_rbtree_node_mark_valid (SitTreeRBTree *tree,
                                 SitTreeRBNode *node)
{
  if ((!SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID)) &&
      (!SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID)))
    return;

  SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_INVALID);
  SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_COLUMN_INVALID);

  do
    {
      if ((SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID)) ||
          (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID)) ||
          (node->children && SIT_TREE_RBNODE_FLAG_SET (node->children->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID)) ||
          (SIT_TREE_RBNODE_FLAG_SET (node->left, SIT_TREE_RBNODE_DESCENDANTS_INVALID)) ||
          (SIT_TREE_RBNODE_FLAG_SET (node->right, SIT_TREE_RBNODE_DESCENDANTS_INVALID)))
        return;

      SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);
      node = node->parent;
      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;
        }
    }
  while (node);
}

#if 0
/* Draconian version */
void
sit_tree_rbtree_node_mark_valid (SitTreeRBTree *tree,
                                 SitTreeRBNode *node)
{
  SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_INVALID);
  SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_COLUMN_INVALID);

  do
    {
      fixup_validation (tree, node);
      node = node->parent;
      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;
        }
    }
  while (node);
}
#endif
/* Assume tree is the root node as it doesn't set DESCENDANTS_INVALID above.
 */
void
sit_tree_rbtree_column_invalid (SitTreeRBTree *tree)
{
  SitTreeRBNode *node;

  if (tree == NULL)
    return;

  for (node = sit_tree_rbtree_first (tree);
       node != NULL;
       node = sit_tree_rbtree_next (tree, node))
    {
      if (!(SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID)))
        SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_COLUMN_INVALID);
      SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);

      if (node->children)
        sit_tree_rbtree_column_invalid (node->children);
    }
}

void
sit_tree_rbtree_mark_invalid (SitTreeRBTree *tree)
{
  SitTreeRBNode *node;

  if (tree == NULL)
    return;

  for (node = sit_tree_rbtree_first (tree);
       node != NULL;
       node = sit_tree_rbtree_next (tree, node))
    {
      SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_INVALID);
      SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);

      if (node->children)
        sit_tree_rbtree_mark_invalid (node->children);
    }
}

void
sit_tree_rbtree_set_fixed_height (SitTreeRBTree *tree,
                                  int            height,
                                  gboolean       mark_valid)
{
  SitTreeRBNode *node;

  if (tree == NULL)
    return;

  for (node = sit_tree_rbtree_first (tree);
       node != NULL;
       node = sit_tree_rbtree_next (tree, node))
    {
      if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID))
        {
          sit_tree_rbtree_node_set_height (tree, node, height);
          if (mark_valid)
            sit_tree_rbtree_node_mark_valid (tree, node);
        }

      if (node->children)
        sit_tree_rbtree_set_fixed_height (node->children, height, mark_valid);
    }
}

static void
reorder_prepare (SitTreeRBTree *tree,
                 SitTreeRBNode *node,
                 gpointer       data)
{
  node->offset -= node->left->offset + node->right->offset;
  SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);
}

static void
reorder_fixup (SitTreeRBTree *tree,
               SitTreeRBNode *node,
               gpointer       data)
{
  node->offset += node->left->offset + node->right->offset;
  node->count = 1 + node->left->count + node->right->count;
  fixup_validation (tree, node);
  fixup_total_count (tree, node);
}

static void
reorder_copy_node (SitTreeRBTree *tree,
                   SitTreeRBNode *to,
                   SitTreeRBNode *from)
{
  to->flags = (to->flags & SIT_TREE_RBNODE_NON_COLORS) | SIT_TREE_RBNODE_GET_COLOR (from);

  to->left = from->left;
  if (!sit_tree_rbtree_is_nil (to->left))
    to->left->parent = to;

  to->right = from->right;
  if (!sit_tree_rbtree_is_nil (to->right))
    to->right->parent = to;

  to->parent = from->parent;
  if (sit_tree_rbtree_is_nil (to->parent))
    tree->root = to;
  else if (to->parent->left == from)
    to->parent->left = to;
  else if (to->parent->right == from)
    to->parent->right = to;
}

/* It basically pulls everything out of the tree, rearranges it, and puts it
 * back together.  Our strategy is to keep the old RBTree intact, and just
 * rearrange the contents.  When that is done, we go through and update the
 * heights.  There is probably a more elegant way to write this function.  If
 * anyone wants to spend the time writing it, patches will be accepted.
 */
void
sit_tree_rbtree_reorder (SitTreeRBTree *tree,
                         int           *new_order,
                         int            length)
{
  SitTreeRBNode **nodes;
  SitTreeRBNode *node;
  int i, j;

  g_return_if_fail (tree != NULL);
  g_return_if_fail (length > 0);
  g_return_if_fail (tree->root->count == length);

  nodes = g_new (SitTreeRBNode *, length);

  sit_tree_rbtree_traverse (tree, tree->root, G_PRE_ORDER, reorder_prepare, NULL);

  for (node = sit_tree_rbtree_first (tree), i = 0;
       node;
       node = sit_tree_rbtree_next (tree, node), i++)
    {
      nodes[i] = node;
    }

  for (i = 0; i < length; i++)
    {
      SitTreeRBNode tmp = { 0, };
      GSList *l, *cycle = NULL;

      tmp.offset = -1;

      /* already swapped */
      if (nodes[i] == NULL)
        continue;
      /* no need to swap */
      if (new_order[i] == i)
        continue;

      /* make a list out of the pending nodes */
      for (j = i; new_order[j] != i; j = new_order[j])
        {
          cycle = g_slist_prepend (cycle, nodes[j]);
          nodes[j] = NULL;
        }

      node = nodes[j];
      reorder_copy_node (tree, &tmp, node);
      for (l = cycle; l; l = l->next)
        {
          reorder_copy_node (tree, node, l->data);
          node = l->data;
        }

      reorder_copy_node (tree, node, &tmp);
      nodes[j] = NULL;
      g_slist_free (cycle);
    }

  sit_tree_rbtree_traverse (tree, tree->root, G_POST_ORDER, reorder_fixup, NULL);

  g_free (nodes);
}

/**
 * sit_tree_rbtree_contains:
 * @tree: a tree
 * @potential_child: a potential child of @tree
 *
 * Checks if @potential_child is a child (direct or via intermediate
 * trees) of @tree.
 *
 * Returns: %TRUE if @potential_child is a child of @tree.
 **/
gboolean
sit_tree_rbtree_contains (SitTreeRBTree *tree,
                          SitTreeRBTree *potential_child)
{
  g_return_val_if_fail (tree != NULL, FALSE);
  g_return_val_if_fail (potential_child != NULL, FALSE);

  do
    {
      potential_child = potential_child->parent_tree;
      if (potential_child == tree)
        return TRUE;
    }
  while (potential_child != NULL);

  return FALSE;
}

int
sit_tree_rbtree_node_find_offset (SitTreeRBTree *tree,
                                  SitTreeRBNode *node)
{
  SitTreeRBNode *last;
  int retval;

  g_assert (node);
  g_assert (node->left);

  retval = node->left->offset;

  while (tree && node && !sit_tree_rbtree_is_nil (node))
    {
      last = node;
      node = node->parent;

      /* Add left branch, plus children, iff we came from the right */
      if (node->right == last)
        retval += node->offset - node->right->offset;

      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;

          /* Add the parent node, plus the left branch. */
          if (node)
            retval += node->left->offset + SIT_TREE_RBNODE_GET_HEIGHT (node);
        }
    }
  return retval;
}

guint
sit_tree_rbtree_node_get_index (SitTreeRBTree *tree,
                                SitTreeRBNode *node)
{
  SitTreeRBNode *last;
  guint retval;

  g_assert (node);
  g_assert (node->left);

  retval = node->left->total_count;

  while (tree && node && !sit_tree_rbtree_is_nil (node))
    {
      last = node;
      node = node->parent;

      /* Add left branch, plus children, iff we came from the right */
      if (node->right == last)
        retval += node->total_count - node->right->total_count;

      if (sit_tree_rbtree_is_nil (node))
        {
          node = tree->parent_node;
          tree = tree->parent_tree;

          /* Add the parent node, plus the left branch. */
          if (node)
            retval += node->left->total_count + 1; /* 1 == SIT_TREE_RBNODE_GET_PARITY() */
        }
    }

  return retval;
}

static int
sit_rbtree_real_find_offset (SitTreeRBTree  *tree,
                             int             height,
                             SitTreeRBTree **new_tree,
                             SitTreeRBNode **new_node)
{
  SitTreeRBNode *tmp_node;

  g_assert (tree);

  if (height < 0)
    {
      *new_tree = NULL;
      *new_node = NULL;

      return 0;
    }


  tmp_node = tree->root;
  while (!sit_tree_rbtree_is_nil (tmp_node) &&
         (tmp_node->left->offset > height ||
          (tmp_node->offset - tmp_node->right->offset) < height))
    {
      if (tmp_node->left->offset > height)
        tmp_node = tmp_node->left;
      else
        {
          height -= (tmp_node->offset - tmp_node->right->offset);
          tmp_node = tmp_node->right;
        }
    }
  if (sit_tree_rbtree_is_nil (tmp_node))
    {
      *new_tree = NULL;
      *new_node = NULL;
      return 0;
    }
  if (tmp_node->children)
    {
      if ((tmp_node->offset -
           tmp_node->right->offset -
           tmp_node->children->root->offset) > height)
        {
          *new_tree = tree;
          *new_node = tmp_node;
          return (height - tmp_node->left->offset);
        }
      return sit_rbtree_real_find_offset (tmp_node->children,
                                          height - tmp_node->left->offset -
                                          (tmp_node->offset -
                                           tmp_node->left->offset -
                                           tmp_node->right->offset -
                                           tmp_node->children->root->offset),
                                          new_tree,
                                          new_node);
    }
  *new_tree = tree;
  *new_node = tmp_node;
  return (height - tmp_node->left->offset);
}

int
sit_tree_rbtree_find_offset (SitTreeRBTree  *tree,
                             int             height,
                             SitTreeRBTree **new_tree,
                             SitTreeRBNode **new_node)
{
  g_assert (tree);

  if ((height < 0) ||
      (height >= tree->root->offset))
    {
      *new_tree = NULL;
      *new_node = NULL;

      return 0;
    }
  return sit_rbtree_real_find_offset (tree, height, new_tree, new_node);
}

gboolean
sit_tree_rbtree_find_index (SitTreeRBTree  *tree,
                            guint           index,
                            SitTreeRBTree **new_tree,
                            SitTreeRBNode **new_node)
{
  SitTreeRBNode *tmp_node;

  g_assert (tree);

  tmp_node = tree->root;
  while (!sit_tree_rbtree_is_nil (tmp_node))
    {
      if (tmp_node->left->total_count > index)
        {
          tmp_node = tmp_node->left;
        }
      else if (tmp_node->total_count - tmp_node->right->total_count <= index)
        {
          index -= tmp_node->total_count - tmp_node->right->total_count;
          tmp_node = tmp_node->right;
        }
      else
        {
          index -= tmp_node->left->total_count;
          break;
        }
    }
  if (sit_tree_rbtree_is_nil (tmp_node))
    {
      *new_tree = NULL;
      *new_node = NULL;
      return FALSE;
    }

  if (index > 0)
    {
      g_assert (tmp_node->children);

      return sit_tree_rbtree_find_index (tmp_node->children,
                                         index - 1,
                                         new_tree,
                                         new_node);
    }

  *new_tree = tree;
  *new_node = tmp_node;
  return TRUE;
}

void
sit_tree_rbtree_remove_node (SitTreeRBTree *tree,
                             SitTreeRBNode *node)
{
  SitTreeRBNode *x, *y;
  int y_height;
  guint y_total_count;

  g_return_if_fail (tree != NULL);
  g_return_if_fail (node != NULL);


  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("");
      g_string_append_printf (s, "sit_tree_rbtree_remove_node: %p\n", node);
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }

  /* make sure we're deleting a node that's actually in the tree */
  for (x = node; !sit_tree_rbtree_is_nil (x->parent); x = x->parent)
    ;
  g_return_if_fail (x == tree->root);

  if (SIT_DEBUG_CHECK (TREE))
    sit_tree_rbtree_test (G_STRLOC, tree);

  if (sit_tree_rbtree_is_nil (node->left) ||
      sit_tree_rbtree_is_nil (node->right))
    {
      y = node;
    }
  else
    {
      y = node->right;

      while (!sit_tree_rbtree_is_nil (y->left))
        y = y->left;
    }

  y_height = SIT_TREE_RBNODE_GET_HEIGHT (y)
             + (y->children ? y->children->root->offset : 0);
  y_total_count = 1 + (y->children ? y->children->root->total_count : 0);

  /* x is y's only child, or nil */
  if (!sit_tree_rbtree_is_nil (y->left))
    x = y->left;
  else
    x = y->right;

  /* remove y from the parent chain */
  if (!sit_tree_rbtree_is_nil (x))
    x->parent = y->parent;
  if (!sit_tree_rbtree_is_nil (y->parent))
    {
      if (y == y->parent->left)
        y->parent->left = x;
      else
        y->parent->right = x;
    }
  else
    {
      tree->root = x;
    }

  /* We need to clean up the validity of the tree.
   */
  sit_rbnode_adjust (tree, y, -1, -(int) y_total_count, -y_height);

  if (SIT_TREE_RBNODE_GET_COLOR (y) == SIT_TREE_RBNODE_BLACK)
    sit_tree_rbtree_remove_node_fixup (tree, x, y->parent);

  if (y != node)
    {
      int node_height, node_total_count;

      /* We want to see how much we remove from the aggregate values.
       * This is all the children we remove plus the node's values.
       */
      node_height = SIT_TREE_RBNODE_GET_HEIGHT (node)
                    + (node->children ? node->children->root->offset : 0);
      node_total_count = 1
                         + (node->children ? node->children->root->total_count : 0);

      /* Move the node over */
      if (SIT_TREE_RBNODE_GET_COLOR (node) != SIT_TREE_RBNODE_GET_COLOR (y))
        y->flags ^= (SIT_TREE_RBNODE_BLACK | SIT_TREE_RBNODE_RED);

      y->left = node->left;
      if (!sit_tree_rbtree_is_nil (y->left))
        y->left->parent = y;
      y->right = node->right;
      if (!sit_tree_rbtree_is_nil (y->right))
        y->right->parent = y;
      y->parent = node->parent;
      if (!sit_tree_rbtree_is_nil (y->parent))
        {
          if (y->parent->left == node)
            y->parent->left = y;
          else
            y->parent->right = y;
        }
      else
        {
          tree->root = y;
        }
      y->count = node->count;
      y->total_count = node->total_count;
      y->offset = node->offset;

      sit_rbnode_adjust (tree, y,
                         0,
                         y_total_count - node_total_count,
                         y_height - node_height);
    }

  sit_tree_rbnode_free (node);

  if (SIT_DEBUG_CHECK (TREE))
    {
      GString *s;

      s = g_string_new ("sit_tree_rbtree_remove_node finished...\n");
      sit_tree_rbtree_debug_spew (tree, s);
      g_message ("%s", s->str);
      g_string_free (s, TRUE);
      sit_tree_rbtree_test (G_STRLOC, tree);
    }
}

SitTreeRBNode *
sit_tree_rbtree_first (SitTreeRBTree *tree)
{
  SitTreeRBNode *node;

  node = tree->root;

  if (sit_tree_rbtree_is_nil (node))
    return NULL;

  while (!sit_tree_rbtree_is_nil (node->left))
    node = node->left;

  return node;
}

SitTreeRBNode *
sit_tree_rbtree_next (SitTreeRBTree *tree,
                      SitTreeRBNode *node)
{
  g_return_val_if_fail (tree != NULL, NULL);
  g_return_val_if_fail (node != NULL, NULL);

  /* Case 1: the node's below us. */
  if (!sit_tree_rbtree_is_nil (node->right))
    {
      node = node->right;
      while (!sit_tree_rbtree_is_nil (node->left))
        node = node->left;
      return node;
    }

  /* Case 2: it's an ancestor */
  while (!sit_tree_rbtree_is_nil (node->parent))
    {
      if (node->parent->right == node)
        node = node->parent;
      else
        return (node->parent);
    }

  /* Case 3: There is no next node */
  return NULL;
}

SitTreeRBNode *
sit_tree_rbtree_prev (SitTreeRBTree *tree,
                      SitTreeRBNode *node)
{
  g_return_val_if_fail (tree != NULL, NULL);
  g_return_val_if_fail (node != NULL, NULL);

  /* Case 1: the node's below us. */
  if (!sit_tree_rbtree_is_nil (node->left))
    {
      node = node->left;
      while (!sit_tree_rbtree_is_nil (node->right))
        node = node->right;
      return node;
    }

  /* Case 2: it's an ancestor */
  while (!sit_tree_rbtree_is_nil (node->parent))
    {
      if (node->parent->left == node)
        node = node->parent;
      else
        return (node->parent);
    }

  /* Case 3: There is no next node */
  return NULL;
}

void
sit_tree_rbtree_next_full (SitTreeRBTree  *tree,
                           SitTreeRBNode  *node,
                           SitTreeRBTree **new_tree,
                           SitTreeRBNode **new_node)
{
  g_return_if_fail (tree != NULL);
  g_return_if_fail (node != NULL);
  g_return_if_fail (new_tree != NULL);
  g_return_if_fail (new_node != NULL);

  if (node->children)
    {
      *new_tree = node->children;
      *new_node = (*new_tree)->root;
      while (!sit_tree_rbtree_is_nil ((*new_node)->left))
        *new_node = (*new_node)->left;
      return;
    }

  *new_tree = tree;
  *new_node = sit_tree_rbtree_next (tree, node);

  while ((*new_node == NULL) &&
         (*new_tree != NULL))
    {
      *new_node = (*new_tree)->parent_node;
      *new_tree = (*new_tree)->parent_tree;
      if (*new_tree)
        *new_node = sit_tree_rbtree_next (*new_tree, *new_node);
    }
}

void
sit_tree_rbtree_prev_full (SitTreeRBTree  *tree,
                           SitTreeRBNode  *node,
                           SitTreeRBTree **new_tree,
                           SitTreeRBNode **new_node)
{
  g_return_if_fail (tree != NULL);
  g_return_if_fail (node != NULL);
  g_return_if_fail (new_tree != NULL);
  g_return_if_fail (new_node != NULL);

  *new_tree = tree;
  *new_node = sit_tree_rbtree_prev (tree, node);

  if (*new_node == NULL)
    {
      *new_node = (*new_tree)->parent_node;
      *new_tree = (*new_tree)->parent_tree;
    }
  else
    {
      while ((*new_node)->children)
        {
          *new_tree = (*new_node)->children;
          *new_node = (*new_tree)->root;
          while (!sit_tree_rbtree_is_nil ((*new_node)->right))
            *new_node = (*new_node)->right;
        }
    }
}

int
sit_tree_rbtree_get_depth (SitTreeRBTree *tree)
{
  SitTreeRBTree *tmp_tree;
  int depth = 0;

  tmp_tree = tree->parent_tree;
  while (tmp_tree)
    {
      ++depth;
      tmp_tree = tmp_tree->parent_tree;
    }

  return depth;
}

static void
sit_tree_rbtree_traverse_pre_order (SitTreeRBTree            *tree,
                                    SitTreeRBNode            *node,
                                    SitTreeRBTreeTraverseFunc func,
                                    gpointer                  data)
{
  if (sit_tree_rbtree_is_nil (node))
    return;

  (*func)(tree, node, data);
  sit_tree_rbtree_traverse_pre_order (tree, node->left, func, data);
  sit_tree_rbtree_traverse_pre_order (tree, node->right, func, data);
}

static void
sit_tree_rbtree_traverse_post_order (SitTreeRBTree            *tree,
                                     SitTreeRBNode            *node,
                                     SitTreeRBTreeTraverseFunc func,
                                     gpointer                  data)
{
  if (sit_tree_rbtree_is_nil (node))
    return;

  sit_tree_rbtree_traverse_post_order (tree, node->left, func, data);
  sit_tree_rbtree_traverse_post_order (tree, node->right, func, data);
  (*func)(tree, node, data);
}

void
sit_tree_rbtree_traverse (SitTreeRBTree            *tree,
                          SitTreeRBNode            *node,
                          GTraverseType             order,
                          SitTreeRBTreeTraverseFunc func,
                          gpointer                  data)
{
  g_return_if_fail (tree != NULL);
  g_return_if_fail (node != NULL);
  g_return_if_fail (func != NULL);
  g_return_if_fail (order <= G_LEVEL_ORDER);

  switch (order)
    {
    case G_PRE_ORDER:
      sit_tree_rbtree_traverse_pre_order (tree, node, func, data);
      break;

    case G_POST_ORDER:
      sit_tree_rbtree_traverse_post_order (tree, node, func, data);
      break;

    case G_IN_ORDER:
    case G_LEVEL_ORDER:
    default:
      g_warning ("unsupported traversal order.");
      break;
    }
}

static inline
void fixup_validation (SitTreeRBTree *tree,
                       SitTreeRBNode *node)
{
  if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID) ||
      SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID) ||
      SIT_TREE_RBNODE_FLAG_SET (node->left, SIT_TREE_RBNODE_DESCENDANTS_INVALID) ||
      SIT_TREE_RBNODE_FLAG_SET (node->right, SIT_TREE_RBNODE_DESCENDANTS_INVALID) ||
      (node->children != NULL && SIT_TREE_RBNODE_FLAG_SET (node->children->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID)))
    {
      SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);
    }
  else
    {
      SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID);
    }
}

static inline
void fixup_total_count (SitTreeRBTree *tree,
                        SitTreeRBNode *node)
{
  node->total_count = 1 +
                      (node->children != NULL ? node->children->root->total_count : 0) +
                      node->left->total_count + node->right->total_count;
}

#ifndef G_DISABLE_ASSERT
static guint
get_total_count (SitTreeRBNode *node)
{
  guint child_total = 0;

  child_total += (guint) node->left->total_count;
  child_total += (guint) node->right->total_count;

  if (node->children)
    child_total += (guint) node->children->root->total_count;

  return child_total + 1;
}

static guint
count_total (SitTreeRBTree *tree,
             SitTreeRBNode *node)
{
  guint res;

  if (sit_tree_rbtree_is_nil (node))
    return 0;

  res =
    count_total (tree, node->left) +
    count_total (tree, node->right) +
    (guint) 1 +
    (node->children ? count_total (node->children, node->children->root) : 0);

  if (res != node->total_count)
    g_error ("total count incorrect for node");

  if (get_total_count (node) != node->total_count)
    g_error ("Node has incorrect total count %u, should be %u", node->total_count, get_total_count (node));

  return res;
}

static int
_count_nodes (SitTreeRBTree *tree,
              SitTreeRBNode *node)
{
  int res;
  if (sit_tree_rbtree_is_nil (node))
    return 0;

  g_assert (node->left);
  g_assert (node->right);

  res = (_count_nodes (tree, node->left) +
         _count_nodes (tree, node->right) + 1);

  if (res != node->count)
    g_error ("Tree failed");
  return res;
}
#endif /* G_DISABLE_ASSERT */

static void
sit_tree_rbtree_test_height (SitTreeRBTree *tree,
                             SitTreeRBNode *node)
{
  int computed_offset = 0;

  /* This whole test is sort of a useless truism. */

  if (!sit_tree_rbtree_is_nil (node->left))
    computed_offset += node->left->offset;

  if (!sit_tree_rbtree_is_nil (node->right))
    computed_offset += node->right->offset;

  if (node->children && !sit_tree_rbtree_is_nil (node->children->root))
    computed_offset += node->children->root->offset;

  if (SIT_TREE_RBNODE_GET_HEIGHT (node) + computed_offset != node->offset)
    g_error ("node has broken offset");

  if (!sit_tree_rbtree_is_nil (node->left))
    sit_tree_rbtree_test_height (tree, node->left);

  if (!sit_tree_rbtree_is_nil (node->right))
    sit_tree_rbtree_test_height (tree, node->right);

  if (node->children && !sit_tree_rbtree_is_nil (node->children->root))
    sit_tree_rbtree_test_height (node->children, node->children->root);
}

static void
sit_tree_rbtree_test_dirty (SitTreeRBTree *tree,
                            SitTreeRBNode *node,
                            int            expected_dirtyness)
{
  g_assert (node);

  if (expected_dirtyness)
    {
      g_assert (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID) ||
                SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID) ||
                SIT_TREE_RBNODE_FLAG_SET (node->left, SIT_TREE_RBNODE_DESCENDANTS_INVALID) ||
                SIT_TREE_RBNODE_FLAG_SET (node->right, SIT_TREE_RBNODE_DESCENDANTS_INVALID) ||
                (node->children && SIT_TREE_RBNODE_FLAG_SET (node->children->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID)));
    }
  else
    {
      g_assert (!SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID) &&
                !SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID));
      if (!sit_tree_rbtree_is_nil (node->left))
        g_assert (!SIT_TREE_RBNODE_FLAG_SET (node->left, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
      if (!sit_tree_rbtree_is_nil (node->right))
        g_assert (!SIT_TREE_RBNODE_FLAG_SET (node->right, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
      if (node->children != NULL)
        g_assert (!SIT_TREE_RBNODE_FLAG_SET (node->children->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
    }

  if (!sit_tree_rbtree_is_nil (node->left))
    sit_tree_rbtree_test_dirty (tree, node->left, SIT_TREE_RBNODE_FLAG_SET (node->left, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
  if (!sit_tree_rbtree_is_nil (node->right))
    sit_tree_rbtree_test_dirty (tree, node->right, SIT_TREE_RBNODE_FLAG_SET (node->right, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
  if (node->children != NULL && !sit_tree_rbtree_is_nil (node->children->root))
    sit_tree_rbtree_test_dirty (node->children, node->children->root, SIT_TREE_RBNODE_FLAG_SET (node->children->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
}

static void sit_tree_rbtree_test_structure (SitTreeRBTree *tree);

static void
sit_tree_rbtree_test_structure_helper (SitTreeRBTree *tree,
                                       SitTreeRBNode *node)
{
  g_assert (!sit_tree_rbtree_is_nil (node));

  g_assert (node->left != NULL);
  g_assert (node->right != NULL);
  g_assert (node->parent != NULL);

  if (!sit_tree_rbtree_is_nil (node->left))
    {
      g_assert (node->left->parent == node);
      sit_tree_rbtree_test_structure_helper (tree, node->left);
    }
  if (!sit_tree_rbtree_is_nil (node->right))
    {
      g_assert (node->right->parent == node);
      sit_tree_rbtree_test_structure_helper (tree, node->right);
    }

  if (node->children != NULL)
    {
      g_assert (node->children->parent_tree == tree);
      g_assert (node->children->parent_node == node);

      sit_tree_rbtree_test_structure (node->children);
    }
}
static void
sit_tree_rbtree_test_structure (SitTreeRBTree *tree)
{
  g_assert (tree->root);
  if (sit_tree_rbtree_is_nil (tree->root))
    return;

  g_assert (sit_tree_rbtree_is_nil (tree->root->parent));
  sit_tree_rbtree_test_structure_helper (tree, tree->root);
}

static void
sit_tree_rbtree_test (const char    *where,
                      SitTreeRBTree *tree)
{
  SitTreeRBTree *tmp_tree;

  if (tree == NULL)
    return;

  /* Test the entire tree */
  tmp_tree = tree;
  while (tmp_tree->parent_tree)
    tmp_tree = tmp_tree->parent_tree;

  if (sit_tree_rbtree_is_nil (tmp_tree->root))
    return;

  sit_tree_rbtree_test_structure (tmp_tree);

  g_assert ((_count_nodes (tmp_tree, tmp_tree->root->left) +
             _count_nodes (tmp_tree, tmp_tree->root->right) + 1) == tmp_tree->root->count);


  sit_tree_rbtree_test_height (tmp_tree, tmp_tree->root);
  sit_tree_rbtree_test_dirty (tmp_tree, tmp_tree->root, SIT_TREE_RBNODE_FLAG_SET (tmp_tree->root, SIT_TREE_RBNODE_DESCENDANTS_INVALID));
  g_assert (count_total (tmp_tree, tmp_tree->root) == tmp_tree->root->total_count);
}

static void
sit_tree_rbtree_debug_spew_helper (SitTreeRBTree *tree,
                                   SitTreeRBNode *node,
                                   GString       *s,
                                   int            depth)
{
  int i;
  for (i = 0; i < depth; i++)
    g_string_append (s, "\t");

  g_string_append_printf (s, "(%p - %s) (Offset %d) (Parity %d) (Validity %d%d%d)\n",
                          node,
                          (SIT_TREE_RBNODE_GET_COLOR (node) == SIT_TREE_RBNODE_BLACK) ? "BLACK" : " RED ",
                          node->offset,
                          node->total_count,
                          (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_DESCENDANTS_INVALID)) ? 1 : 0,
                          (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_INVALID)) ? 1 : 0,
                          (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_COLUMN_INVALID)) ? 1 : 0);
  if (node->children != NULL)
    {
      g_string_append (s, "Looking at child.\n");
      sit_tree_rbtree_debug_spew (node->children, s);
      g_string_append (s, "Done looking at child.\n");
    }
  if (!sit_tree_rbtree_is_nil (node->left))
    {
      sit_tree_rbtree_debug_spew_helper (tree, node->left, s, depth + 1);
    }
  if (!sit_tree_rbtree_is_nil (node->right))
    {
      sit_tree_rbtree_debug_spew_helper (tree, node->right, s, depth + 1);
    }
}

static void
sit_tree_rbtree_debug_spew (SitTreeRBTree *tree,
                            GString       *s)
{
  g_return_if_fail (tree != NULL);

  if (sit_tree_rbtree_is_nil (tree->root))
    g_string_append (s, "Empty tree...");
  else
    sit_tree_rbtree_debug_spew_helper (tree, tree->root, s, 0);
}
