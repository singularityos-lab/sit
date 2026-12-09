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

#include "sitsubsurfacenode.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"

#include "sit/display/sitsubsurfaceprivate.h"

/* }}} */
/* {{{ SIT_SUBSURFACE_NODE */

/**
 * SitSubsurfaceNode:
 *
 * A render node that potentially diverts a part of the scene graph to a subsurface.
 *
 * Since: 4.14
 */
struct _SitSubsurfaceNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitSubsurface *subsurface;
};

static void
sit_subsurface_node_finalize (SitRenderNode *node)
{
  SitSubsurfaceNode *self = (SitSubsurfaceNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_SUBSURFACE_NODE));

  sit_render_node_unref (self->child);
  g_clear_object (&self->subsurface);

  parent_class->finalize (node);
}

static void
sit_subsurface_node_draw (SitRenderNode *node,
                          cairo_t       *cr,
                          SitCairoData  *data)
{
  SitSubsurfaceNode *self = (SitSubsurfaceNode *) node;

  sit_render_node_draw_full (self->child, cr, data);
}

static gboolean
sit_subsurface_node_can_diff (const SitRenderNode *node1,
                              const SitRenderNode *node2)
{
  SitSubsurfaceNode *self1 = (SitSubsurfaceNode *) node1;
  SitSubsurfaceNode *self2 = (SitSubsurfaceNode *) node2;

  return self1->subsurface == self2->subsurface;
}

static void
sit_subsurface_node_diff (SitRenderNode *node1,
                          SitRenderNode *node2,
                          SitDiffData   *data)
{
  SitSubsurfaceNode *self1 = (SitSubsurfaceNode *) node1;
  SitSubsurfaceNode *self2 = (SitSubsurfaceNode *) node2;

  if (self1->subsurface != self2->subsurface)
    {
      /* Shouldn't happen, can_diff() avoids this, but to be sure */
      sit_render_node_diff_impossible (node1, node2, data);
    }
  else if (self1->subsurface && self1->subsurface->parent != data->surface)
    {
      /* The inspector case */
      sit_render_node_diff (self1->child, self2->child, data);
    }
  else if (self1->subsurface && sit_subsurface_get_texture (self1->subsurface) != NULL)
    {
      /* offloaded, no contents to compare */
    }
  else
    {
      /* not offloaded, diff the children */
      sit_render_node_diff (self1->child, self2->child, data);
    }
}

static SitRenderNode **
sit_subsurface_node_get_children (SitRenderNode *node,
                                  gsize         *n_children)
{
  SitSubsurfaceNode *self = (SitSubsurfaceNode *) node;

  *n_children = 1;
  
  return &self->child;
}

static void
sit_subsurface_node_render_opacity (SitRenderNode  *node,
                                    SitOpacityData *data)
{
  SitSubsurfaceNode *self = (SitSubsurfaceNode *) node;

  sit_render_node_render_opacity (self->child, data);
}

static SitRenderNode *
sit_subsurface_node_replay (SitRenderNode   *node,
                            SitRenderReplay *replay)
{
  SitSubsurfaceNode *self = (SitSubsurfaceNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_subsurface_node_new (child, self->subsurface);

  sit_render_node_unref (child);

  return result;
}

static void
sit_subsurface_node_class_init (gpointer g_class,
                                gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_SUBSURFACE_NODE;

  node_class->finalize = sit_subsurface_node_finalize;
  node_class->draw = sit_subsurface_node_draw;
  node_class->can_diff = sit_subsurface_node_can_diff;
  node_class->diff = sit_subsurface_node_diff;
  node_class->get_children = sit_subsurface_node_get_children;
  node_class->replay = sit_subsurface_node_replay;
  node_class->render_opacity = sit_subsurface_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitSubsurfaceNode, sit_subsurface_node)

/**
 * sit_subsurface_node_new: (skip)
 * @child: The child to divert to a subsurface
 * @subsurface: (nullable): the subsurface to use
 *
 * Creates a `SitRenderNode` that will possibly divert the child
 * node to a subsurface.
 *
 * Note: Since subsurfaces are currently private, these nodes cannot
 * currently be created outside of SIT. See
 * [SitGraphicsOffload](../sit/class.GraphicsOffload.html).
 *
 * Returns: (transfer full) (type SitSubsurfaceNode): A new `SitRenderNode`
 *
 * Since: 4.14
 */
SitRenderNode *
sit_subsurface_node_new (SitRenderNode *child,
                         gpointer       subsurface)
{
  SitSubsurfaceNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);

  self = sit_render_node_alloc (SIT_TYPE_SUBSURFACE_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = child->fully_opaque;

  self->child = sit_render_node_ref (child);
  if (subsurface)
    self->subsurface = g_object_ref (subsurface);
  else
    self->subsurface = NULL;

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->clears_background = sit_render_node_clears_background (child);
  node->copy_mode = sit_render_node_get_copy_mode (child);
  node->contains_subsurface_node = TRUE;
  node->contains_paste_node = sit_render_node_contains_paste_node (child);
  node->needs_blending = sit_render_node_needs_blending (child);

  return node;
}

/**
 * sit_subsurface_node_get_child:
 * @node: (type SitSubsurfaceNode): a subsurface `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.14
 */
SitRenderNode *
sit_subsurface_node_get_child (const SitRenderNode *node)
{
  const SitSubsurfaceNode *self = (const SitSubsurfaceNode *) node;

  return self->child;
}

/**
 * sit_subsurface_node_get_subsurface: (skip)
 * @node: (type SitDebugNode): a subsurface `SitRenderNode`
 *
 * Gets the subsurface that was set on this node
 *
 * Returns: (transfer none) (nullable): the subsurface
 *
 * Since: 4.14
 */
gpointer
sit_subsurface_node_get_subsurface (const SitRenderNode *node)
{
  const SitSubsurfaceNode *self = (const SitSubsurfaceNode *) node;

  return self->subsurface;
}

