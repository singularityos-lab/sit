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

#include "sitcopynode.h"

#include "sitpastenode.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

/**
 * SitCopyNode:
 *
 * A render node that copies the current state of the rendering canvas
 * so a [class@Sit.PasteNode] can draw it.
 *
 * Since: 4.22
 */
struct _SitCopyNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  graphene_rect_t paste_area;
};

static void
sit_copy_node_finalize (SitRenderNode *node)
{
  SitCopyNode *self = (SitCopyNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_COPY_NODE));

  sit_render_node_unref (self->child);

  parent_class->finalize (node);
}

static void
sit_copy_node_draw (SitRenderNode *node,
                    cairo_t       *cr,
                    SitCairoData  *data)
{
  SitCopyNode *self = (SitCopyNode *) node;

  sit_render_node_draw_full (self->child, cr, data);
}

static void
sit_copy_node_diff (SitRenderNode *node1,
                    SitRenderNode *node2,
                    SitDiffData   *data)
{
  SitCopyNode *self1 = (SitCopyNode *) node1;
  SitCopyNode *self2 = (SitCopyNode *) node2;
  GSList copy = { cairo_region_copy (data->region), data->copies };

  data->copies = &copy;

  sit_render_node_diff (self1->child, self2->child, data);

  cairo_region_destroy (copy.data);
  data->copies = copy.next;
}

static SitRenderNode **
sit_copy_node_get_children (SitRenderNode *node,
                            gsize         *n_children)
{
  SitCopyNode *self = (SitCopyNode *) node;

  *n_children = 1;

  return &self->child;
}

static void
sit_copy_node_render_opacity (SitRenderNode  *node,
                              SitOpacityData *data)
{
  SitCopyNode *self = (SitCopyNode *) node;
  graphene_rect_t saved = data->opaque;
  GSList copy = { &saved, (GSList *) data->copies };

  data->copies = &copy;

  sit_render_node_render_opacity (self->child, data);

  data->copies = data->copies->next;
}

static SitRenderNode *
sit_copy_node_replay (SitRenderNode   *node,
                      SitRenderReplay *replay)
{
  SitCopyNode *self = (SitCopyNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_copy_node_new (child);

  sit_render_node_unref (child);

  return result;
}

static void
sit_copy_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_COPY_NODE;

  node_class->finalize = sit_copy_node_finalize;
  node_class->draw = sit_copy_node_draw;
  node_class->diff = sit_copy_node_diff;
  node_class->get_children = sit_copy_node_get_children;
  node_class->replay = sit_copy_node_replay;
  node_class->render_opacity = sit_copy_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitCopyNode, sit_copy_node)

static void
sit_copy_node_analyze_child (SitCopyNode   *self,
                             SitRenderNode *node,
                             guint          depth)
{
  SitRenderNode **children;
  gsize i, n_children;

  if (!sit_render_node_contains_paste_node (node))
    return;

  children = sit_render_node_get_children (node, &n_children);

  switch (sit_render_node_get_node_type (node))
    {
    case SIT_COPY_NODE:
      sit_copy_node_analyze_child (self, children[0], depth + 1);
      break;

    case SIT_PASTE_NODE:
      if (sit_paste_node_get_depth (node) == depth)
        {
          if (sit_rect_is_empty (&self->paste_area))
            self->paste_area = node->bounds;
          else
            graphene_rect_union (&self->paste_area, &node->bounds, &self->paste_area);
        }
      else
        {
          self->render_node.contains_paste_node = TRUE;
        }
      break;

    case SIT_CONTAINER_NODE:
    case SIT_CAIRO_NODE:
    case SIT_COLOR_NODE:
    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
    case SIT_CONIC_GRADIENT_NODE:
    case SIT_BORDER_NODE:
    case SIT_TEXTURE_NODE:
    case SIT_INSET_SHADOW_NODE:
    case SIT_OUTSET_SHADOW_NODE:
    case SIT_TRANSFORM_NODE:
    case SIT_OPACITY_NODE:
    case SIT_COLOR_MATRIX_NODE:
    case SIT_REPEAT_NODE:
    case SIT_CLIP_NODE:
    case SIT_ROUNDED_CLIP_NODE:
    case SIT_SHADOW_NODE:
    case SIT_BLEND_NODE:
    case SIT_CROSS_FADE_NODE:
    case SIT_TEXT_NODE:
    case SIT_BLUR_NODE:
    case SIT_RENDER_DEBUG_NODE:
    case SIT_GL_SHADER_NODE:
    case SIT_TEXTURE_SCALE_NODE:
    case SIT_MASK_NODE:
    case SIT_FILL_NODE:
    case SIT_STROKE_NODE:
    case SIT_SUBSURFACE_NODE:
    case SIT_COMPONENT_TRANSFER_NODE:
    case SIT_COMPOSITE_NODE:
    case SIT_ISOLATION_NODE:
    case SIT_DISPLACEMENT_NODE:
    case SIT_ARITHMETIC_NODE:
      for (i = 0; i < n_children; i++)
        {
          sit_copy_node_analyze_child (self, children[i], depth);
        }
      break;

    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
      return;
    }
}

/**
 * sit_copy_node_new:
 * @child: The child
 *
 * Creates a `SitRenderNode` that copies the current rendering
 * canvas for playback by paste nodes that are part of the child.
 *
 * Returns: (transfer full) (type SitCopyNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_copy_node_new (SitRenderNode *child)
{
  SitCopyNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  self = sit_render_node_alloc (SIT_TYPE_COPY_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = child->fully_opaque;

  self->child = sit_render_node_ref (child);

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  sit_copy_node_analyze_child (self, child, 0);

  if (!sit_rect_is_empty (&self->paste_area))
    node->copy_mode = SIT_COPY_ANY;

  return node;
}

/**
 * sit_copy_node_get_child:
 * @node: (type SitCopyNode): a copy `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_copy_node_get_child (const SitRenderNode *node)
{
  const SitCopyNode *self = (const SitCopyNode *) node;

  return self->child;
}

