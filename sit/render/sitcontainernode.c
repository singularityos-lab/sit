/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcontainernodeprivate.h"

#include "sitdiffprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"

/* maximal number of rectangles we keep in a diff region before we throw
 * the towel and just use the bounding box of the parent node.
 * Meant to avoid performance corner cases.
 */
#define MAX_RECTS_IN_DIFF 30

/**
 * SitContainerNode:
 *
 * A render node that can contain other render nodes.
 */
struct _SitContainerNode
{
  SitRenderNode render_node;

  gboolean disjoint;
  graphene_rect_t opaque; /* Can be 0 0 0 0 to mean no opacity */
  guint n_children;
  SitRenderNode **children;
};

static void
sit_container_node_finalize (SitRenderNode *node)
{
  SitContainerNode *container = (SitContainerNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_CONTAINER_NODE));

  for (guint i = 0; i < container->n_children; i++)
    sit_render_node_unref (container->children[i]);

  g_free (container->children);

  parent_class->finalize (node);
}

static void
sit_container_node_draw (SitRenderNode *node,
                         cairo_t       *cr,
                         SitCairoData  *data)
{
  SitContainerNode *container = (SitContainerNode *) node;
  guint i;

  for (i = 0; i < container->n_children; i++)
    {
      sit_render_node_draw_full (container->children[i], cr, data);
    }
}

static int
sit_container_node_compare_func (gconstpointer elem1, gconstpointer elem2, gpointer data)
{
  return sit_render_node_can_diff ((const SitRenderNode *) elem1, (const SitRenderNode *) elem2) ? 0 : 1;
}

static SitDiffResult
sit_container_node_keep_func (gconstpointer elem1, gconstpointer elem2, gpointer user_data)
{
  SitDiffData *data = user_data;
  sit_render_node_diff ((SitRenderNode *) elem1, (SitRenderNode *) elem2, data);
  if (cairo_region_num_rectangles (data->region) > MAX_RECTS_IN_DIFF)
    return SIT_DIFF_ABORTED;

  return SIT_DIFF_OK;
}

static SitDiffResult
sit_container_node_change_func (gconstpointer elem, gsize idx, gpointer user_data)
{
  const SitRenderNode *node = elem;
  SitDiffData *data = user_data;
  cairo_rectangle_int_t rect;

  sit_rect_to_cairo_grow (&node->bounds, &rect);
  cairo_region_union_rectangle (data->region, &rect);
  if (cairo_region_num_rectangles (data->region) > MAX_RECTS_IN_DIFF)
    return SIT_DIFF_ABORTED;

  return SIT_DIFF_OK;
}

static SitDiffSettings *
sit_container_node_get_diff_settings (void)
{
  static SitDiffSettings *settings = NULL;

  if (G_LIKELY (settings))
    return settings;

  settings = sit_diff_settings_new (sit_container_node_compare_func,
                                    sit_container_node_keep_func,
                                    sit_container_node_change_func,
                                    sit_container_node_change_func);
  sit_diff_settings_set_allow_abort (settings, TRUE);

  return settings;
}

static gboolean
sit_render_node_diff_multiple (SitRenderNode **nodes1,
                               gsize           n_nodes1,
                               SitRenderNode **nodes2,
                               gsize           n_nodes2,
                               SitDiffData    *data)
{
  return sit_diff ((gconstpointer *) nodes1, n_nodes1,
                   (gconstpointer *) nodes2, n_nodes2,
                   sit_container_node_get_diff_settings (),
                   data) == SIT_DIFF_OK;
}

void
sit_container_node_diff_with (SitRenderNode *container,
                              SitRenderNode *other,
                              SitDiffData   *data)
{
  SitContainerNode *self = (SitContainerNode *) container;

  if (sit_render_node_diff_multiple (self->children,
                                     self->n_children,
                                     &other,
                                     1,
                                     data))
    return;

  sit_render_node_diff_impossible (container, other, data);
}

static void
sit_container_node_diff (SitRenderNode *node1,
                         SitRenderNode *node2,
                         SitDiffData   *data)
{
  SitContainerNode *self1 = (SitContainerNode *) node1;
  SitContainerNode *self2 = (SitContainerNode *) node2;

  if (sit_render_node_diff_multiple (self1->children,
                                     self1->n_children,
                                     self2->children,
                                     self2->n_children,
                                     data))
    return;

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode **
sit_container_node_get_children (SitRenderNode *node,
                                 gsize         *n_children)
{
  SitContainerNode *self = (SitContainerNode *) node;

  *n_children = self->n_children;

  return self->children;
}

static SitRenderNode *
sit_container_node_replay (SitRenderNode   *node,
                           SitRenderReplay *replay)
{
  SitContainerNode *self = (SitContainerNode *) node;
  SitRenderNode *result;
  GPtrArray *array;
  gboolean changed;
  guint i;

  array = g_ptr_array_new_with_free_func ((GDestroyNotify) sit_render_node_unref);
  changed = FALSE;

  for (i = 0; i < self->n_children; i++)
    {
      SitRenderNode *replayed = sit_render_replay_filter_node (replay, self->children[i]);

      if (replayed != self->children[i])
        changed = TRUE;

      if (replayed != NULL)
        g_ptr_array_add (array, replayed);
    }

  if (!changed)
    result = sit_render_node_ref (node);
  else
    result = sit_container_node_new ((SitRenderNode **) array->pdata, array->len);

  g_ptr_array_unref (array);

  return result;
}

static gboolean
sit_container_node_can_cache_opacity (SitContainerNode *self)
{
  SitRenderNode *node = (SitRenderNode *) self;

  return !sit_render_node_contains_paste_node (node) &&
         !sit_render_node_clears_background (node);
}

static void
sit_container_node_render_opacity (SitRenderNode  *node,
                                   SitOpacityData *data)
{
  SitContainerNode *self = (SitContainerNode *) node;
  guint i;

  if (sit_container_node_can_cache_opacity (self))
    {
      if (!sit_rect_is_empty (&self->opaque))
        {
          if (sit_rect_is_empty (&data->opaque))
            data->opaque = self->opaque;
          else
            sit_rect_coverage (&data->opaque, &self->opaque, &data->opaque);
        }
      return;
    }

  for (i = 0; i < self->n_children; i++)
    {
      sit_render_node_render_opacity (self->children[i], data);
    }
}

static void
sit_container_node_class_init (gpointer g_class,
                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_CONTAINER_NODE;

  node_class->finalize = sit_container_node_finalize;
  node_class->draw = sit_container_node_draw;
  node_class->diff = sit_container_node_diff;
  node_class->get_children = sit_container_node_get_children;
  node_class->replay = sit_container_node_replay;
  node_class->render_opacity = sit_container_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitContainerNode, sit_container_node)

/**
 * sit_container_node_new:
 * @children: (array length=n_children) (transfer none): The children of the node
 * @n_children: Number of children in the @children array
 *
 * Creates a new `SitRenderNode` instance for holding the given @children.
 *
 * The new node will acquire a reference to each of the children.
 *
 * Returns: (transfer full) (type SitContainerNode): the new `SitRenderNode`
 */
SitRenderNode *
sit_container_node_new (SitRenderNode **children,
                        guint           n_children)
{
  SitContainerNode *self;
  SitRenderNode *node;
  guint i;

  self = sit_render_node_alloc (SIT_TYPE_CONTAINER_NODE);
  node = (SitRenderNode *) self;

  self->disjoint = TRUE;
  self->n_children = n_children;

  if (n_children == 0)
    {
      sit_rect_init_from_rect (&node->bounds, graphene_rect_zero ());
      node->preferred_depth = SIT_MEMORY_NONE;
    }
  else
    {
      self->children = g_malloc_n (n_children, sizeof (SitRenderNode *));

      self->children[0] = sit_render_node_ref (children[0]);
      node->preferred_depth = children[0]->preferred_depth;
      sit_rect_init_from_rect (&node->bounds, &(children[0]->bounds));
      node->is_hdr = sit_render_node_is_hdr (children[0]);
      node->clears_background = sit_render_node_clears_background (children[0]);
      node->copy_mode = sit_render_node_get_copy_mode (children[0]);
      node->contains_subsurface_node = sit_render_node_contains_subsurface_node (children[0]);
      node->contains_paste_node = sit_render_node_contains_paste_node (children[0]);
      node->needs_blending = n_children > 1 || sit_render_node_needs_blending (children[0]);

      for (i = 1; i < n_children; i++)
        {
          self->children[i] = sit_render_node_ref (children[i]);
          self->disjoint = self->disjoint && !sit_rect_intersects (&node->bounds, &(children[i]->bounds));
          graphene_rect_union (&node->bounds, &(children[i]->bounds), &node->bounds);
          node->preferred_depth = sit_memory_depth_merge (node->preferred_depth, children[i]->preferred_depth);
          node->clears_background |= sit_render_node_clears_background (children[i]);
          node->is_hdr |= sit_render_node_is_hdr (children[i]);
          node->copy_mode = MAX (node->copy_mode, sit_render_node_get_copy_mode (children[i]));
          node->contains_subsurface_node |= sit_render_node_contains_subsurface_node (children[i]);
          node->contains_paste_node |= sit_render_node_contains_paste_node (children[i]);
        }

      if (sit_container_node_can_cache_opacity (self))
        {
          SitOpacityData data = SIT_OPACITY_DATA_INIT_EMPTY (NULL);

          for (i = 0; i < self->n_children; i++)
            {
              sit_render_node_render_opacity (self->children[i], &data);
            }
          self->opaque = data.opaque;

          node->fully_opaque = sit_rect_contains_rect (&self->opaque, &node->bounds);
        }
   }

  return node;
}

/**
 * sit_container_node_get_n_children:
 * @node: (type SitContainerNode): a container `SitRenderNode`
 *
 * Retrieves the number of direct children of @node.
 *
 * Returns: the number of children of the `SitRenderNode`
 */
guint
sit_container_node_get_n_children (const SitRenderNode *node)
{
  const SitContainerNode *self = (const SitContainerNode *) node;

  return self->n_children;
}

/**
 * sit_container_node_get_child:
 * @node: (type SitContainerNode): a container `SitRenderNode`
 * @idx: the position of the child to get
 *
 * Gets one of the children of @container.
 *
 * Returns: (transfer none): the @idx'th child of @container
 */
SitRenderNode *
sit_container_node_get_child (const SitRenderNode *node,
                              guint                idx)
{
  const SitContainerNode *self = (const SitContainerNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_CONTAINER_NODE), NULL);
  g_return_val_if_fail (idx < self->n_children, NULL);

  return self->children[idx];
}

/*< private>
 * sit_container_node_is_disjoint:
 * @node: a container `SitRenderNode`
 *
 * Returns `TRUE` if it is known that the child nodes are not
 * overlapping. There is no guarantee that they do overlap
 * if this function return FALSE.
 *
 * Returns: `TRUE` if children don't overlap
 */
gboolean
sit_container_node_is_disjoint (const SitRenderNode *node)
{
  const SitContainerNode *self = (const SitContainerNode *) node;

  return self->disjoint;
}

