/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sit/render/sitrendernodepaintableprivate.h"

#include "sit/render/sitrendersnapshot.h"

struct _SitRenderNodePaintable
{
  GObject parent_instance;

  SitRenderNode *node;
  graphene_rect_t bounds;
};

struct _SitRenderNodePaintableClass
{
  GObjectClass parent_class;
};

static void
sit_render_node_paintable_paintable_snapshot (SitPaintable *paintable,
                                              SitSnapshotBase  *snapshot,
                                              double        width,
                                              double        height)
{
  SitRenderNodePaintable *self = SIT_RENDER_NODE_PAINTABLE (paintable);

  if (self->bounds.size.width <= 0 ||
      self->bounds.size.height <= 0 ||
      self->node == NULL)
    return;

  sit_snapshot_save (snapshot);

  sit_snapshot_scale (snapshot,
                      width / ceilf (self->bounds.size.width),
                      height / ceilf (self->bounds.size.height));
  sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (-self->bounds.origin.x, -self->bounds.origin.y));

  sit_snapshot_push_clip (snapshot, &self->bounds);

  sit_snapshot_append_node (snapshot, self->node);
  //sit_snapshot_append_color (snapshot, &(SitRGBA) { 1, 0, 0, 1 }, &self->bounds);

  sit_snapshot_pop (snapshot);

  sit_snapshot_restore (snapshot);
}

static SitPaintableFlags
sit_render_node_paintable_paintable_get_flags (SitPaintable *paintable)
{
  return SIT_PAINTABLE_STATIC_CONTENTS | SIT_PAINTABLE_STATIC_SIZE;
}

static int
sit_render_node_paintable_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitRenderNodePaintable *self = SIT_RENDER_NODE_PAINTABLE (paintable);

  return ceilf (self->bounds.size.width);
}

static int
sit_render_node_paintable_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitRenderNodePaintable *self = SIT_RENDER_NODE_PAINTABLE (paintable);

  return ceilf (self->bounds.size.height);
}

static void
sit_render_node_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_render_node_paintable_paintable_snapshot;
  iface->get_flags = sit_render_node_paintable_paintable_get_flags;
  iface->get_intrinsic_width = sit_render_node_paintable_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_render_node_paintable_paintable_get_intrinsic_height;
}

G_DEFINE_TYPE_EXTENDED (SitRenderNodePaintable, sit_render_node_paintable, G_TYPE_OBJECT, 0,
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                               sit_render_node_paintable_paintable_init))

static void
sit_render_node_paintable_dispose (GObject *object)
{
  SitRenderNodePaintable *self = SIT_RENDER_NODE_PAINTABLE (object);

  g_clear_pointer (&self->node, sit_render_node_unref);

  G_OBJECT_CLASS (sit_render_node_paintable_parent_class)->dispose (object);
}

static void
sit_render_node_paintable_class_init (SitRenderNodePaintableClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = sit_render_node_paintable_dispose;
}

static void
sit_render_node_paintable_init (SitRenderNodePaintable *self)
{
}

SitPaintable *
sit_render_node_paintable_new (SitRenderNode         *node,
                               const graphene_rect_t *bounds)
{
  SitRenderNodePaintable *self;

  g_return_val_if_fail (node == NULL || SIT_IS_RENDER_NODE (node), NULL);
  g_return_val_if_fail (bounds != NULL, NULL);

  self = g_object_new (SIT_TYPE_RENDER_NODE_PAINTABLE, NULL);

  self->node = node ? sit_render_node_ref (node) : NULL;
  self->bounds = *bounds;

  return SIT_PAINTABLE (self);
}

SitRenderNode *
sit_render_node_paintable_get_render_node (SitRenderNodePaintable *self)
{
  g_return_val_if_fail (SIT_IS_RENDER_NODE_PAINTABLE (self), NULL);

  return self->node;
}
