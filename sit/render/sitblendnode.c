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

#include "sitblendnodeprivate.h"

#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"
#include "sitcontainernode.h"
#include "sitrectprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitBlendNode:
 *
 * A render node applying a blending function between its two child nodes.
 */
struct _SitBlendNode
{
  SitRenderNode render_node;

  union {
    SitRenderNode *children[2];
    struct {
      SitRenderNode *bottom;
      SitRenderNode *top;
    };
  };
  SitColorState *color_state;
  SitBlendMode blend_mode;
};

static cairo_operator_t
sit_blend_mode_to_cairo_operator (SitBlendMode blend_mode)
{
  switch (blend_mode)
    {
    default:
      g_assert_not_reached ();
    case SIT_BLEND_MODE_DEFAULT:
      return CAIRO_OPERATOR_OVER;
    case SIT_BLEND_MODE_MULTIPLY:
      return CAIRO_OPERATOR_MULTIPLY;
    case SIT_BLEND_MODE_SCREEN:
      return CAIRO_OPERATOR_SCREEN;
    case SIT_BLEND_MODE_OVERLAY:
      return CAIRO_OPERATOR_OVERLAY;
    case SIT_BLEND_MODE_DARKEN:
      return CAIRO_OPERATOR_DARKEN;
    case SIT_BLEND_MODE_LIGHTEN:
      return CAIRO_OPERATOR_LIGHTEN;
    case SIT_BLEND_MODE_COLOR_DODGE:
      return CAIRO_OPERATOR_COLOR_DODGE;
    case SIT_BLEND_MODE_COLOR_BURN:
      return CAIRO_OPERATOR_COLOR_BURN;
    case SIT_BLEND_MODE_HARD_LIGHT:
      return CAIRO_OPERATOR_HARD_LIGHT;
    case SIT_BLEND_MODE_SOFT_LIGHT:
      return CAIRO_OPERATOR_SOFT_LIGHT;
    case SIT_BLEND_MODE_DIFFERENCE:
      return CAIRO_OPERATOR_DIFFERENCE;
    case SIT_BLEND_MODE_EXCLUSION:
      return CAIRO_OPERATOR_EXCLUSION;
    case SIT_BLEND_MODE_COLOR:
      return CAIRO_OPERATOR_HSL_COLOR;
    case SIT_BLEND_MODE_HUE:
      return CAIRO_OPERATOR_HSL_HUE;
    case SIT_BLEND_MODE_SATURATION:
      return CAIRO_OPERATOR_HSL_SATURATION;
    case SIT_BLEND_MODE_LUMINOSITY:
      return CAIRO_OPERATOR_HSL_LUMINOSITY;
    }
}

static void
sit_blend_node_finalize (SitRenderNode *node)
{
  SitBlendNode *self = (SitBlendNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_BLEND_NODE));

  sit_color_state_unref (self->color_state);
  sit_render_node_unref (self->bottom);
  sit_render_node_unref (self->top);

  parent_class->finalize (node);
}

static void
sit_blend_node_draw (SitRenderNode *node,
                     cairo_t       *cr,
                     SitCairoData  *data)
{
  SitBlendNode *self = (SitBlendNode *) node;

  if (sit_cairo_is_all_clipped (cr))
    return;

  if (!sit_color_state_equal (data->ccs, SIT_COLOR_STATE_SRGB))
    g_warning ("blend node in non-srgb colorstate isn't implemented yet.");

  cairo_push_group (cr);
  sit_render_node_draw_full (self->bottom, cr, data);

  cairo_push_group (cr);
  sit_render_node_draw_full (self->top, cr, data);

  cairo_pop_group_to_source (cr);
  cairo_set_operator (cr, sit_blend_mode_to_cairo_operator (self->blend_mode));
  cairo_paint (cr);

  cairo_pop_group_to_source (cr); /* resets operator */
  cairo_paint (cr);
}

static void
sit_blend_node_diff (SitRenderNode *node1,
                     SitRenderNode *node2,
                     SitDiffData   *data)
{
  SitBlendNode *self1 = (SitBlendNode *) node1;
  SitBlendNode *self2 = (SitBlendNode *) node2;

  if (self1->blend_mode == self2->blend_mode &&
      sit_color_state_equal (self1->color_state, self2->color_state))
    {
      sit_render_node_diff (self1->top, self2->top, data);
      sit_render_node_diff (self1->bottom, self2->bottom, data);
    }
  else
    {
      sit_render_node_diff_impossible (node1, node2, data);
    }
}

static SitRenderNode **
sit_blend_node_get_children (SitRenderNode *node,
                             gsize         *n_children)
{
  SitBlendNode *self = (SitBlendNode *) node;

  *n_children = G_N_ELEMENTS (self->children);

  return self->children;
}

static SitRenderNode *
sit_blend_node_replay (SitRenderNode   *node,
                       SitRenderReplay *replay)
{
  SitBlendNode *self = (SitBlendNode *) node;
  SitRenderNode *result, *top, *bottom;

  top = sit_render_replay_filter_node (replay, self->top);
  bottom = sit_render_replay_filter_node (replay, self->bottom);

  if (top == NULL)
    {
      if (bottom == NULL)
        return NULL;

      top = sit_container_node_new (NULL, 0);
    }
  else if (bottom == NULL)
    {
      bottom = sit_container_node_new (NULL, 0);
    }

  if (top == self->top && bottom == self->bottom)
    result = sit_render_node_ref (node);
  else
    result = sit_blend_node_new2 (bottom, top,
                                  self->color_state,
                                  self->blend_mode);

  sit_render_node_unref (top);
  sit_render_node_unref (bottom);

  return result;
}

static void
sit_blend_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_BLEND_NODE;

  node_class->finalize = sit_blend_node_finalize;
  node_class->draw = sit_blend_node_draw;
  node_class->diff = sit_blend_node_diff;
  node_class->get_children = sit_blend_node_get_children;
  node_class->replay = sit_blend_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitBlendNode, sit_blend_node)

/**
 * sit_blend_node_new:
 * @bottom: The bottom node to be drawn
 * @top: The node to be blended onto the @bottom node
 * @blend_mode: The blend mode to use
 *
 * Creates a `SitRenderNode` that will use @blend_mode to blend the @top
 * node onto the @bottom node.
 *
 * Returns: (transfer full) (type SitBlendNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_blend_node_new (SitRenderNode *bottom,
                    SitRenderNode *top,
                    SitBlendMode   blend_mode)
{
  return sit_blend_node_new2 (bottom, top, SIT_COLOR_STATE_SRGB, blend_mode);
}

/*< private >
 * sit_blend_node_new2:
 * @bottom: The bottom node to be drawn
 * @top: The node to be blended onto the @bottom node
 * @color_state: The color state to blend in
 * @blend_mode: The blend mode to use
 *
 * Creates a `SitRenderNode` that will use @blend_mode to blend the @top
 * node onto the @bottom node.
 *
 * Returns: (transfer full) (type SitBlendNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_blend_node_new2 (SitRenderNode *bottom,
                     SitRenderNode *top,
                     SitColorState *color_state,
                     SitBlendMode   blend_mode)
{
  SitBlendNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (bottom), NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (top), NULL);
  g_return_val_if_fail (SIT_IS_DEFAULT_COLOR_STATE (color_state), NULL);

  self = sit_render_node_alloc (SIT_TYPE_BLEND_NODE);
  node = (SitRenderNode *) self;

  self->bottom = sit_render_node_ref (bottom);
  self->top = sit_render_node_ref (top);
  self->color_state = sit_color_state_ref (color_state);
  self->blend_mode = blend_mode;

  graphene_rect_union (&bottom->bounds, &top->bounds, &node->bounds);

  node->preferred_depth = sit_memory_depth_merge (sit_render_node_get_preferred_depth (bottom),
                                                  sit_render_node_get_preferred_depth (top));
  node->is_hdr = sit_render_node_is_hdr (bottom) ||
                 sit_render_node_is_hdr (top);
  node->fully_opaque = sit_render_node_is_fully_opaque (bottom) &&
                       sit_render_node_is_fully_opaque (top) &&
                       sit_rect_equal (&bottom->bounds, &top->bounds);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (bottom) ||
                                   sit_render_node_contains_subsurface_node (top);
  node->contains_paste_node = sit_render_node_contains_paste_node (bottom) ||
                              sit_render_node_contains_paste_node (top);


  return node;
}

/**
 * sit_blend_node_get_bottom_child:
 * @node: (type SitBlendNode): a blending `SitRenderNode`
 *
 * Retrieves the bottom `SitRenderNode` child of the @node.
 *
 * Returns: (transfer none): the bottom child node
 */
SitRenderNode *
sit_blend_node_get_bottom_child (const SitRenderNode *node)
{
  const SitBlendNode *self = (const SitBlendNode *) node;

  return self->bottom;
}

/**
 * sit_blend_node_get_top_child:
 * @node: (type SitBlendNode): a blending `SitRenderNode`
 *
 * Retrieves the top `SitRenderNode` child of the @node.
 *
 * Returns: (transfer none): the top child node
 */
SitRenderNode *
sit_blend_node_get_top_child (const SitRenderNode *node)
{
  const SitBlendNode *self = (const SitBlendNode *) node;

  return self->top;
}

/**
 * sit_blend_node_get_blend_mode:
 * @node: (type SitBlendNode): a blending `SitRenderNode`
 *
 * Retrieves the blend mode used by @node.
 *
 * Returns: the blend mode
 */
SitBlendMode
sit_blend_node_get_blend_mode (const SitRenderNode *node)
{
  const SitBlendNode *self = (const SitBlendNode *) node;

  return self->blend_mode;
}


/*< private >
 * sit_blend_node_get_color_state:
 * @node: (type SitBlendNode): a `SitRenderNode`
 *
 * Retrieves the color state of the @node.
 *
 * Returns: (transfer none): the color state
 */
SitColorState *
sit_blend_node_get_color_state (const SitRenderNode *node)
{
  const SitBlendNode *self = (const SitBlendNode *) node;

  return self->color_state;
}
