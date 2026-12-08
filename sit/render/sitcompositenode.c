/* SIT - The SIT Scene Kit
 *
 * Copyright 2025  Benjamin Otte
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

#include "sitcompositenode.h"

#include "sitcontainernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitCompositeNode:
 *
 * A render node that uses Porter/Duff compositing operators to combine
 * its child with the background.
 *
 * Since: 4.22
 */
struct _SitCompositeNode
{
  SitRenderNode render_node;

  union {
    SitRenderNode *children[2];
    struct {
      SitRenderNode *child;
      SitRenderNode *mask;
    };
  };
  SitPorterDuff op;
};

static gboolean
sit_porter_duff_is_bound_by_source (SitPorterDuff porter_duff)
{
  switch (porter_duff)
    {
      case SIT_PORTER_DUFF_DEST: /* this is a no-op */
      case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
      case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
      case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
      case SIT_PORTER_DUFF_XOR:
        return TRUE;

      case SIT_PORTER_DUFF_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_IN_DEST:
      case SIT_PORTER_DUFF_DEST_IN_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
      case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
      case SIT_PORTER_DUFF_CLEAR:
        return FALSE;

      default:
        g_return_val_if_reached (TRUE);
    }
}

static cairo_operator_t
sit_porter_duff_to_cairo_operator (SitPorterDuff porter_duff)
{
  switch (porter_duff)
    {
      case SIT_PORTER_DUFF_SOURCE:
        return CAIRO_OPERATOR_SOURCE;
      case SIT_PORTER_DUFF_DEST:
        return CAIRO_OPERATOR_DEST;
      case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
        return CAIRO_OPERATOR_OVER;
      case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
        return CAIRO_OPERATOR_DEST_OVER;
      case SIT_PORTER_DUFF_SOURCE_IN_DEST:
        return CAIRO_OPERATOR_IN;
      case SIT_PORTER_DUFF_DEST_IN_SOURCE:
        return CAIRO_OPERATOR_DEST_IN;
      case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
        return CAIRO_OPERATOR_OUT;
      case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
        return CAIRO_OPERATOR_DEST_OUT;
      case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
        return CAIRO_OPERATOR_ATOP;
      case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
        return CAIRO_OPERATOR_DEST_ATOP;
      case SIT_PORTER_DUFF_XOR:
        return CAIRO_OPERATOR_XOR;
      case SIT_PORTER_DUFF_CLEAR:
        return CAIRO_OPERATOR_CLEAR;
      default:
        g_return_val_if_reached (CAIRO_OPERATOR_OVER);
    }
}

static cairo_operator_t
sit_porter_duff_clears_background (SitPorterDuff porter_duff)
{
  switch (porter_duff)
    {
      case SIT_PORTER_DUFF_SOURCE:
      case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_IN_DEST:
      case SIT_PORTER_DUFF_DEST_IN_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
      case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
      case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
      case SIT_PORTER_DUFF_XOR:
      case SIT_PORTER_DUFF_CLEAR:
        return TRUE;

      case SIT_PORTER_DUFF_DEST:
      case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
        return FALSE;

      default:
        g_return_val_if_reached (TRUE);
    }
}

static cairo_operator_t
sit_porter_duff_clears_foreground (SitPorterDuff porter_duff)
{
  switch (porter_duff)
    {
      case SIT_PORTER_DUFF_DEST:
      case SIT_PORTER_DUFF_SOURCE_IN_DEST:
      case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
      case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
      case SIT_PORTER_DUFF_XOR:
      case SIT_PORTER_DUFF_CLEAR:
        return TRUE;

      case SIT_PORTER_DUFF_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
      case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
      case SIT_PORTER_DUFF_DEST_IN_SOURCE:
      case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
        return FALSE;

      default:
        g_return_val_if_reached (TRUE);
    }
}

static void
sit_composite_node_finalize (SitRenderNode *node)
{
  SitCompositeNode *self = (SitCompositeNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_COMPOSITE_NODE));

  sit_render_node_unref (self->child);
  sit_render_node_unref (self->mask);

  parent_class->finalize (node);
}

static void
sit_composite_node_draw (SitRenderNode *node,
                         cairo_t       *cr,
                         SitCairoData  *data)
{
  SitCompositeNode *self = (SitCompositeNode *) node;

  /* clip so the push_group() creates a smaller surface */
  sit_cairo_rectangle_snap_to_grid (cr, &node->bounds);
  cairo_clip (cr);
  if (sit_cairo_is_all_clipped (cr))
    return;

  if (sit_render_node_is_fully_opaque (self->mask))
    {
      sit_cairo_rect (cr, &self->mask->bounds);
      cairo_clip (cr);
      cairo_push_group (cr);
      sit_render_node_draw_full (self->child, cr, data);
      cairo_pop_group_to_source (cr);
      cairo_set_operator (cr, sit_porter_duff_to_cairo_operator (self->op));
      cairo_paint (cr);
    }
  else
    {
      cairo_surface_t *bg = cairo_get_group_target (cr);
      cairo_pattern_t *mask_pattern;

      /* First, copy the current target contents into a new offscreen */
      cairo_push_group (cr);
      cairo_save (cr);
      cairo_identity_matrix (cr);
      cairo_set_source_surface (cr, bg, 0, 0);
      cairo_paint (cr);
      cairo_restore (cr);

      /* Then, draw the child into the offscreen as if no mask existed */
      cairo_push_group (cr);
      sit_render_node_draw_full (self->child, cr, data);
      cairo_pop_group_to_source (cr);
      cairo_set_operator (cr, sit_porter_duff_to_cairo_operator (self->op));
      cairo_paint (cr);

      /* Next, clear according to the mask */
      cairo_pop_group_to_source (cr);
      cairo_push_group (cr);
      sit_render_node_draw_full (self->mask, cr, data);
      mask_pattern = cairo_pop_group (cr);
      cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
      cairo_mask (cr, mask_pattern);

      /* Finally, add the offscreen using the mask */
      cairo_set_operator (cr, CAIRO_OPERATOR_ADD);
      cairo_mask (cr, mask_pattern);
    }
}

static void
sit_composite_node_diff (SitRenderNode *node1,
                         SitRenderNode *node2,
                         SitDiffData   *data)
{
  SitCompositeNode *self1 = (SitCompositeNode *) node1;
  SitCompositeNode *self2 = (SitCompositeNode *) node2;

  if (self1->op != self2->op)
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  sit_render_node_diff (self1->child, self2->child, data);
  sit_render_node_diff (self1->mask, self2->mask, data);
}

static SitRenderNode **
sit_composite_node_get_children (SitRenderNode *node,
                                 gsize         *n_children)
{
  SitCompositeNode *self = (SitCompositeNode *) node;

  *n_children = G_N_ELEMENTS (self->children);

  return self->children;
}

static SitRenderNode *
sit_composite_node_replay (SitRenderNode   *node,
                           SitRenderReplay *replay)
{
  SitCompositeNode *self = (SitCompositeNode *) node;
  SitRenderNode *result, *child, *mask;

  child = sit_render_replay_filter_node (replay, self->child);
  mask = sit_render_replay_filter_node (replay, self->mask);

  if (mask == NULL)
    return NULL;
  if (child == NULL)
    child = sit_container_node_new (NULL, 0);

  if (child == self->child && mask == self->mask)
    result = sit_render_node_ref (node);
  else
    result = sit_composite_node_new (child, mask, self->op);

  sit_render_node_unref (child);
  sit_render_node_unref (mask);

  return result;
}

static void
sit_composite_node_render_opacity (SitRenderNode  *node,
                                   SitOpacityData *data)
{
  SitCompositeNode *self = (SitCompositeNode *) node;

  switch (self->op)
    {
      case SIT_PORTER_DUFF_SOURCE:
      case SIT_PORTER_DUFF_DEST_ATOP_SOURCE:

      case SIT_PORTER_DUFF_SOURCE_OVER_DEST:
      case SIT_PORTER_DUFF_DEST_OVER_SOURCE:
        {
          SitOpacityData child_data = SIT_OPACITY_DATA_INIT_EMPTY (data->copies);

          sit_render_node_render_opacity (self->child, &child_data);

          if (!sit_rect_contains_rect (&child_data.opaque, &self->mask->bounds))
            {
              SitOpacityData mask_data = SIT_OPACITY_DATA_INIT_EMPTY (data->copies);
              gboolean empty;

              sit_render_node_render_opacity (self->mask, &mask_data);
              empty = !sit_rect_intersection (&child_data.opaque, &mask_data.opaque, &child_data.opaque);

              if (!empty &&
                  self->op != SIT_PORTER_DUFF_SOURCE_OVER_DEST &&
                  self->op != SIT_PORTER_DUFF_DEST_OVER_SOURCE)
                {
                  if (!sit_rect_subtract (&data->opaque, &self->mask->bounds, &data->opaque))
                    data->opaque = GRAPHENE_RECT_INIT (0, 0, 0, 0);
                }
            }
          else
            {
              if (!sit_rect_intersection (&child_data.opaque, &self->mask->bounds, &child_data.opaque))
                data->opaque = GRAPHENE_RECT_INIT (0, 0, 0, 0);
            }

          if (sit_rect_is_empty (&data->opaque))
            data->opaque = child_data.opaque;
          else
            sit_rect_coverage (&data->opaque, &child_data.opaque, &data->opaque);
        }
        break;

      case SIT_PORTER_DUFF_DEST:
      case SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
        /* no changes */
        break;

      case SIT_PORTER_DUFF_SOURCE_IN_DEST:
      case SIT_PORTER_DUFF_DEST_IN_SOURCE:
      case SIT_PORTER_DUFF_SOURCE_OUT_DEST:
      case SIT_PORTER_DUFF_DEST_OUT_SOURCE:
      case SIT_PORTER_DUFF_XOR:
        /* feel free to implement these. For now: */
      case SIT_PORTER_DUFF_CLEAR:
        if (!sit_rect_subtract (&data->opaque, &self->mask->bounds, &data->opaque))
          data->opaque = GRAPHENE_RECT_INIT (0, 0, 0, 0);
        break;

      default:
        g_assert_not_reached ();
        break;
    }
}

static void
sit_composite_node_class_init (gpointer g_class,
                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_COMPOSITE_NODE;

  node_class->finalize = sit_composite_node_finalize;
  node_class->draw = sit_composite_node_draw;
  node_class->diff = sit_composite_node_diff;
  node_class->get_children = sit_composite_node_get_children;
  node_class->replay = sit_composite_node_replay;
  node_class->render_opacity = sit_composite_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitCompositeNode, sit_composite_node)

/**
 * sit_composite_node_new:
 * @child: The child to composite
 * @mask: The mask where the compositing will apply
 * @op: The compositing operator
 *
 * Creates a `SitRenderNode` that will composite the child onto the
 * background with the given operator wherever the mask is set.
 *
 * Note that various operations can modify the background outside of
 * the child's bounds, so the mask may cause visual changes outside
 * of the child.
 *
 * Returns: (transfer full) (type SitCompositeNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_composite_node_new (SitRenderNode *child,
                        SitRenderNode *mask,
                        SitPorterDuff  op)
{
  SitCompositeNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (mask), NULL);

  self = sit_render_node_alloc (SIT_TYPE_COMPOSITE_NODE);
  node = (SitRenderNode *) self;
  self->child = sit_render_node_ref (child);
  self->mask = sit_render_node_ref (mask);
  self->op = op;

  if (sit_porter_duff_is_bound_by_source (op))
    {
      if (!sit_rect_intersection (&child->bounds, &mask->bounds, &node->bounds))
        node->bounds = *graphene_rect_zero ();
    }
  else
    {
      node->bounds = mask->bounds;
    }

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_porter_duff_clears_background (op);
  if (sit_porter_duff_clears_foreground (op) ||
      !sit_render_node_is_fully_opaque (mask))
    node->fully_opaque = FALSE;
  else
    node->fully_opaque = sit_render_node_is_fully_opaque (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child) ||
                                   sit_render_node_contains_subsurface_node (mask);
  node->contains_paste_node = sit_render_node_contains_paste_node (child) ||
                              sit_render_node_contains_paste_node (mask);
  node->needs_blending = TRUE;

  return node;
}

/**
 * sit_composite_node_get_child:
 * @node: (type SitCompositeNode): a composite `SitRenderNode`
 *
 * Gets the child node that is getting composited by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_composite_node_get_child (const SitRenderNode *node)
{
  const SitCompositeNode *self = (const SitCompositeNode *) node;

  return self->child;
}

/**
 * sit_composite_node_get_mask:
 * @node: (type SitCompositeNode): a composite `SitRenderNode`
 *
 * Gets the mask node that describes the region where the compositing
 * applies.
 *
 * Returns: (transfer none): the mask `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_composite_node_get_mask (const SitRenderNode *node)
{
  const SitCompositeNode *self = (const SitCompositeNode *) node;

  return self->mask;
}

/**
 * sit_composite_node_get_operator:
 * @node: (type SitCompositeNode): a composite `SitRenderNode`
 *
 * Gets the compositing operator used by this node.
 *
 * Returns: (transfer none): The compositing operator
 *
 * Since: 4.22
 **/
SitPorterDuff
sit_composite_node_get_operator (const SitRenderNode *node)
{
  const SitCompositeNode *self = (const SitCompositeNode *) node;

  return self->op;
}

