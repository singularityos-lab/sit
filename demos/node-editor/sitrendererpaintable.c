/*
 * Copyright © 2019 Benjamin Otte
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

#include "sitrendererpaintableprivate.h"

#include <sit/sit.h>

struct _SitRendererPaintable
{
  GObject parent_instance;

  SitRenderer *renderer;
  SitPaintable *paintable;
};

struct _SitRendererPaintableClass
{
  GObjectClass parent_class;
};

enum {
  PROP_0,
  PROP_PAINTABLE,
  PROP_RENDERER,
  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_renderer_paintable_paintable_snapshot (SitPaintable *paintable,
                                           SitSnapshotBase  *snapshot,
                                           double        width,
                                           double        height)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (paintable);
  SitSnapshot *node_snapshot;
  SitRenderNode *node;
  SitTexture *texture;
  gsize node_width, node_height;

  if (self->paintable == NULL)
    return;

  if (self->renderer == NULL ||
      !sit_renderer_is_realized (self->renderer))
    {
      sit_paintable_snapshot (self->paintable, snapshot, width, height);
      return;
    }

  node_width = sit_paintable_get_intrinsic_width (self->paintable);
  node_height = sit_paintable_get_intrinsic_height (self->paintable);

  node_snapshot = sit_snapshot_new ();
  sit_paintable_snapshot (self->paintable, node_snapshot, node_width, node_height);
  node = sit_snapshot_free_to_node (node_snapshot);
  if (node == NULL)
    return;

  texture = sit_renderer_render_texture (self->renderer,
                                         node,
                                         NULL);

  sit_paintable_snapshot (SIT_PAINTABLE (texture), snapshot, width, height);
  g_object_unref (texture);

  sit_render_node_unref (node);
}

static int
sit_renderer_paintable_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (paintable);

  if (self->paintable == NULL)
    return 0;

  return sit_paintable_get_intrinsic_width (self->paintable);
}

static int
sit_renderer_paintable_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (paintable);

  if (self->paintable == NULL)
    return 0;

  return sit_paintable_get_intrinsic_height (self->paintable);
}

static double
sit_renderer_paintable_paintable_get_intrinsic_aspect_ratio (SitPaintable *paintable)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (paintable);

  if (self->paintable == NULL)
    return 0.0;

  return sit_paintable_get_intrinsic_aspect_ratio (self->paintable);
}

static void
sit_renderer_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_renderer_paintable_paintable_snapshot;
  iface->get_intrinsic_width = sit_renderer_paintable_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_renderer_paintable_paintable_get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = sit_renderer_paintable_paintable_get_intrinsic_aspect_ratio;
}

G_DEFINE_TYPE_EXTENDED (SitRendererPaintable, sit_renderer_paintable, G_TYPE_OBJECT, 0,
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                               sit_renderer_paintable_paintable_init))

static void
sit_renderer_paintable_set_property (GObject      *object,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)

{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      sit_renderer_paintable_set_paintable (self, g_value_get_object (value));
      break;

    case PROP_RENDERER:
      sit_renderer_paintable_set_renderer (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_renderer_paintable_get_property (GObject    *object,
                                     guint       prop_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_PAINTABLE:
      g_value_set_object (value, self->paintable);
      break;

    case PROP_RENDERER:
      g_value_set_object (value, self->renderer);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_renderer_paintable_unset_paintable (SitRendererPaintable *self)
{
  guint flags;
  
  if (self->paintable == NULL)
    return;

  flags = sit_paintable_get_flags (self->paintable);

  if ((flags & SIT_PAINTABLE_STATIC_CONTENTS) == 0)
    g_signal_handlers_disconnect_by_func (self->paintable,
                                          sit_paintable_invalidate_contents,
                                          self);

  if ((flags & SIT_PAINTABLE_STATIC_SIZE) == 0)
    g_signal_handlers_disconnect_by_func (self->paintable,
                                          sit_paintable_invalidate_size,
                                          self);

  g_clear_object (&self->paintable);
}

static void
sit_renderer_paintable_dispose (GObject *object)
{
  SitRendererPaintable *self = SIT_RENDERER_PAINTABLE (object);

  g_clear_object (&self->renderer);
  sit_renderer_paintable_unset_paintable (self);

  G_OBJECT_CLASS (sit_renderer_paintable_parent_class)->dispose (object);
}

static void
sit_renderer_paintable_class_init (SitRendererPaintableClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->get_property = sit_renderer_paintable_get_property;
  gobject_class->set_property = sit_renderer_paintable_set_property;
  gobject_class->dispose = sit_renderer_paintable_dispose;

  properties[PROP_PAINTABLE] =
    g_param_spec_object ("paintable",
                         "Paintable",
                         "The paintable to be shown",
                         SIT_TYPE_PAINTABLE,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  properties[PROP_RENDERER] =
    g_param_spec_object ("renderer",
                         "Renderer",
                         "Renderer used to render the paintable",
                         SIT_TYPE_RENDERER,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void
sit_renderer_paintable_init (SitRendererPaintable *self)
{
}

SitPaintable *
sit_renderer_paintable_new (SitRenderer  *renderer,
                            SitPaintable *paintable)
{
  g_return_val_if_fail (renderer == NULL || SIT_IS_RENDERER (renderer), NULL);
  g_return_val_if_fail (paintable == NULL || SIT_IS_PAINTABLE (paintable), NULL);

  return g_object_new (SIT_TYPE_RENDERER_PAINTABLE,
                       "renderer", renderer,
                       "paintable", paintable,
                       NULL);
}

void
sit_renderer_paintable_set_renderer (SitRendererPaintable *self,
                                     SitRenderer          *renderer)
{
  g_return_if_fail (SIT_IS_RENDERER_PAINTABLE (self));
  g_return_if_fail (renderer == NULL || SIT_IS_RENDERER (renderer));

  if (!g_set_object (&self->renderer, renderer))
    return;

  if (self->paintable)
    sit_paintable_invalidate_contents (SIT_PAINTABLE (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_RENDERER]);
}

SitRenderer *
sit_renderer_paintable_get_renderer (SitRendererPaintable *self)
{
  g_return_val_if_fail (SIT_IS_RENDERER_PAINTABLE (self), NULL);

  return self->renderer;
}

void
sit_renderer_paintable_set_paintable (SitRendererPaintable *self,
                                      SitPaintable         *paintable)
{
  g_return_if_fail (SIT_IS_RENDERER_PAINTABLE (self));
  g_return_if_fail (paintable == NULL || SIT_IS_PAINTABLE (paintable));

  if (self->paintable == paintable)
    return;

  sit_renderer_paintable_unset_paintable (self);

  if (paintable)
    {
      const guint flags = sit_paintable_get_flags (paintable);

      self->paintable = g_object_ref (paintable);

      if ((flags & SIT_PAINTABLE_STATIC_CONTENTS) == 0)
        g_signal_connect_swapped (paintable,
                                  "invalidate-contents",
                                  G_CALLBACK (sit_paintable_invalidate_contents),
                                  self);
      if ((flags & SIT_PAINTABLE_STATIC_SIZE) == 0)
        g_signal_connect_swapped (paintable,
                                  "invalidate-size",
                                  G_CALLBACK (sit_paintable_invalidate_size),
                                  self);
    }

  sit_paintable_invalidate_size (SIT_PAINTABLE (self));
  sit_paintable_invalidate_contents (SIT_PAINTABLE (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PAINTABLE]);
}

SitPaintable *
sit_renderer_paintable_get_paintable (SitRendererPaintable *self)
{
  g_return_val_if_fail (SIT_IS_RENDERER_PAINTABLE (self), NULL);

  return self->paintable;
}

