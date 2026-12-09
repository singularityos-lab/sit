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

#include "sitdebugnodeprivate.h"

#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

/**
 * SitDebugNode:
 *
 * A render node that emits a debugging message when drawing its
 * child node.
 */
struct _SitDebugNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitDebugProfile *profile;
  char *message;
};

static void
sit_debug_node_finalize (SitRenderNode *node)
{
  SitDebugNode *self = (SitDebugNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_DEBUG_NODE));

  sit_render_node_unref (self->child);
  g_free (self->message);
  g_free (self->profile);

  parent_class->finalize (node);
}

static void
sit_debug_node_draw (SitRenderNode *node,
                     cairo_t       *cr,
                     SitCairoData  *data)
{
  SitDebugNode *self = (SitDebugNode *) node;

  sit_render_node_draw_full (self->child, cr, data);
}

static gboolean
sit_debug_node_can_diff (const SitRenderNode *node1,
                         const SitRenderNode *node2)
{
  SitDebugNode *self1 = (SitDebugNode *) node1;
  SitDebugNode *self2 = (SitDebugNode *) node2;

  return sit_render_node_can_diff (self1->child, self2->child);
}

static void
sit_debug_node_diff (SitRenderNode *node1,
                     SitRenderNode *node2,
                     SitDiffData   *data)
{
  SitDebugNode *self1 = (SitDebugNode *) node1;
  SitDebugNode *self2 = (SitDebugNode *) node2;

  sit_render_node_diff (self1->child, self2->child, data);
}

static SitRenderNode **
sit_debug_node_get_children (SitRenderNode *node,
                             gsize         *n_children)
{
  SitDebugNode *self = (SitDebugNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static void
sit_debug_node_render_opacity (SitRenderNode  *node,
                               SitOpacityData *data)
{
  SitDebugNode *self = (SitDebugNode *) node;

  sit_render_node_render_opacity (self->child, data);
}

static SitRenderNode *
sit_debug_node_replay (SitRenderNode   *node,
                       SitRenderReplay *replay)
{
  SitDebugNode *self = (SitDebugNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_debug_node_new_profile (child, self->profile, g_strdup (self->message));

  sit_render_node_unref (child);

  return result;
}

static void
sit_debug_node_class_init (gpointer g_class,
                           gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_RENDER_DEBUG_NODE;

  node_class->finalize = sit_debug_node_finalize;
  node_class->draw = sit_debug_node_draw;
  node_class->can_diff = sit_debug_node_can_diff;
  node_class->diff = sit_debug_node_diff;
  node_class->get_children = sit_debug_node_get_children;
  node_class->replay = sit_debug_node_replay;
  node_class->render_opacity = sit_debug_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitDebugNode, sit_debug_node)

SitRenderNode *
sit_debug_node_new_profile (SitRenderNode             *child,
                                const SitDebugProfile *perf,
                                char *                     message)
{
  SitDebugNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  self = sit_render_node_alloc (SIT_TYPE_DEBUG_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = child->fully_opaque;

  self->child = sit_render_node_ref (child);
  self->message = message;
  if (perf)
    self->profile = g_memdup2 (perf, sizeof (SitDebugProfile));

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  return node;
}

/**
 * sit_debug_node_new:
 * @child: The child to add debug info for
 * @message: (transfer full): The debug message
 *
 * Creates a `SitRenderNode` that will add debug information about
 * the given @child.
 *
 * Adding this node has no visual effect.
 *
 * Returns: (transfer full) (type SitDebugNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_debug_node_new (SitRenderNode *child,
                    char          *message)
{
  return sit_debug_node_new_profile (child, NULL, message);
}

/**
 * sit_debug_node_get_child:
 * @node: (type SitDebugNode): a debug `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 **/
SitRenderNode *
sit_debug_node_get_child (const SitRenderNode *node)
{
  const SitDebugNode *self = (const SitDebugNode *) node;

  return self->child;
}

/**
 * sit_debug_node_get_message:
 * @node: (type SitDebugNode): a debug `SitRenderNode`
 *
 * Gets the debug message that was set on this node
 *
 * Returns: (transfer none): The debug message
 **/
const char *
sit_debug_node_get_message (const SitRenderNode *node)
{
  const SitDebugNode *self = (const SitDebugNode *) node;

  return self->message;
}

/*<private>
 * sit_debug_node_get_profile:
 * @node: the node
 *
 * Gets the profile information carried by this debug node if available.
 *
 * Returns: (nullable) (transfer none): the profile information
 **/
const SitDebugProfile *
sit_debug_node_get_profile (SitRenderNode *node)
{
  const SitDebugNode *self = (const SitDebugNode *) node;

  return self->profile;
}
