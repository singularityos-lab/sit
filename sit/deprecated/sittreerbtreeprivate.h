/* sitrbtreeprivate.h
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

/* A Red-Black Tree implementation used specifically by SitTreeView.
 */
#pragma once

#include <glib.h>


G_BEGIN_DECLS


typedef enum
{
  SIT_TREE_RBNODE_BLACK = 1 << 0,
  SIT_TREE_RBNODE_RED = 1 << 1,
  SIT_TREE_RBNODE_IS_PARENT = 1 << 2,
  SIT_TREE_RBNODE_IS_SELECTED = 1 << 3,
  SIT_TREE_RBNODE_IS_PRELIT = 1 << 4,
  SIT_TREE_RBNODE_INVALID = 1 << 7,
  SIT_TREE_RBNODE_COLUMN_INVALID = 1 << 8,
  SIT_TREE_RBNODE_DESCENDANTS_INVALID = 1 << 9,
  SIT_TREE_RBNODE_NON_COLORS = SIT_TREE_RBNODE_IS_PARENT |
                            SIT_TREE_RBNODE_IS_SELECTED |
                            SIT_TREE_RBNODE_IS_PRELIT |
                          SIT_TREE_RBNODE_INVALID |
                          SIT_TREE_RBNODE_COLUMN_INVALID |
                          SIT_TREE_RBNODE_DESCENDANTS_INVALID
} SitTreeRBNodeColor;

typedef struct _SitTreeRBTree SitTreeRBTree;
typedef struct _SitTreeRBNode SitTreeRBNode;
typedef struct _SitTreeRBTreeView SitTreeRBTreeView;

typedef void (*SitTreeRBTreeTraverseFunc) (SitTreeRBTree  *tree,
                                       SitTreeRBNode  *node,
                                       gpointer  data);

struct _SitTreeRBTree
{
  SitTreeRBNode *root;
  SitTreeRBTree *parent_tree;
  SitTreeRBNode *parent_node;
};

struct _SitTreeRBNode
{
  guint flags : 14;

  /* count is the number of nodes beneath us, plus 1 for ourselves.
   * i.e. node->left->count + node->right->count + 1
   */
  int count;

  SitTreeRBNode *left;
  SitTreeRBNode *right;
  SitTreeRBNode *parent;

  /* count the number of total nodes beneath us, including nodes
   * of children trees.
   * i.e. node->left->count + node->right->count + node->children->root->count + 1
   */
  guint total_count;
  
  /* this is the total of sizes of
   * node->left, node->right, our own height, and the height
   * of all trees in ->children, iff children exists because
   * the thing is expanded.
   */
  int offset;

  /* Child trees */
  SitTreeRBTree *children;
};


#define SIT_TREE_RBNODE_GET_COLOR(node)                (node?(((node->flags&SIT_TREE_RBNODE_RED)==SIT_TREE_RBNODE_RED)?SIT_TREE_RBNODE_RED:SIT_TREE_RBNODE_BLACK):SIT_TREE_RBNODE_BLACK)
#define SIT_TREE_RBNODE_SET_COLOR(node,color)         if((node->flags&color)!=color)node->flags=node->flags^(SIT_TREE_RBNODE_RED|SIT_TREE_RBNODE_BLACK)
#define SIT_TREE_RBNODE_GET_HEIGHT(node)                 (node->offset-(node->left->offset+node->right->offset+(node->children?node->children->root->offset:0)))
#define SIT_TREE_RBNODE_SET_FLAG(node, flag)           G_STMT_START{ (node->flags|=flag); }G_STMT_END
#define SIT_TREE_RBNODE_UNSET_FLAG(node, flag)         G_STMT_START{ (node->flags&=~(flag)); }G_STMT_END
#define SIT_TREE_RBNODE_FLAG_SET(node, flag)         (node?(((node->flags&flag)==flag)?TRUE:FALSE):FALSE)


SitTreeRBTree * sit_tree_rbtree_new                     (void);
void            sit_tree_rbtree_free                    (SitTreeRBTree                 *tree);
void            sit_tree_rbtree_remove                  (SitTreeRBTree                 *tree);
void            sit_tree_rbtree_destroy                 (SitTreeRBTree                 *tree);
SitTreeRBNode * sit_tree_rbtree_insert_before           (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         int                            height,
                                                         gboolean                       valid);
SitTreeRBNode * sit_tree_rbtree_insert_after            (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         int                            height,
                                                         gboolean                       valid);
void            sit_tree_rbtree_remove_node             (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
gboolean        sit_tree_rbtree_is_nil                  (SitTreeRBNode                 *node);
void            sit_tree_rbtree_reorder                 (SitTreeRBTree                 *tree,
                                                         int                           *new_order,
                                                         int                            length);
gboolean        sit_tree_rbtree_contains                (SitTreeRBTree                 *tree,
                                                         SitTreeRBTree                 *potential_child);
SitTreeRBNode * sit_tree_rbtree_find_count              (SitTreeRBTree                 *tree,
                                                         int                            count);
void            sit_tree_rbtree_node_set_height         (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         int                            height);
void            sit_tree_rbtree_node_mark_invalid       (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
void            sit_tree_rbtree_node_mark_valid         (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
void            sit_tree_rbtree_column_invalid          (SitTreeRBTree                 *tree);
void            sit_tree_rbtree_mark_invalid            (SitTreeRBTree                 *tree);
void            sit_tree_rbtree_set_fixed_height        (SitTreeRBTree                 *tree,
                                                         int                            height,
                                                         gboolean                       mark_valid);
int             sit_tree_rbtree_node_find_offset        (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
guint           sit_tree_rbtree_node_get_index          (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
gboolean        sit_tree_rbtree_find_index              (SitTreeRBTree                 *tree,
                                                         guint                          index,
                                                         SitTreeRBTree                **new_tree,
                                                         SitTreeRBNode                **new_node);
int             sit_tree_rbtree_find_offset             (SitTreeRBTree                 *tree,
                                                         int                            offset,
                                                         SitTreeRBTree                **new_tree,
                                                         SitTreeRBNode                **new_node);
void            sit_tree_rbtree_traverse                (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         GTraverseType                  order,
                                                         SitTreeRBTreeTraverseFunc      func,
                                                         gpointer                       data);
SitTreeRBNode * sit_tree_rbtree_first                   (SitTreeRBTree                 *tree);
SitTreeRBNode * sit_tree_rbtree_next                    (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
SitTreeRBNode * sit_tree_rbtree_prev                    (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node);
void            sit_tree_rbtree_next_full               (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         SitTreeRBTree                **new_tree,
                                                         SitTreeRBNode                **new_node);
void            sit_tree_rbtree_prev_full               (SitTreeRBTree                 *tree,
                                                         SitTreeRBNode                 *node,
                                                         SitTreeRBTree                **new_tree,
                                                         SitTreeRBNode                **new_node);

int             sit_tree_rbtree_get_depth               (SitTreeRBTree                 *tree);


G_END_DECLS


