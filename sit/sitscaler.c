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

#include "sitscalerprivate.h"

#include "sit/render/sitrendersnapshot.h"

struct _SitScaler
{
  GObject parent_instance;

  SitPaintable *paintable;
  double scale;
};

struct _SitScalerClass
{
  GObjectClass parent_class;
};

static void
sit_scaler_paintable_snapshot (SitPaintable *paintable,
                               SitSnapshotBase  *snapshot,
                               double        width,
                               double        height)
{
  SitScaler *self = SIT_SCALER (paintable);

  sit_snapshot_save (snapshot);

  sit_snapshot_scale (snapshot, 1.0 / self->scale, 1.0 / self->scale);

  sit_paintable_snapshot (self->paintable,
                          snapshot,
                          width * self->scale,
                          height * self->scale);

  sit_snapshot_restore (snapshot);
}

static SitPaintable *
sit_scaler_paintable_get_current_image (SitPaintable *paintable)
{
  SitScaler *self = SIT_SCALER (paintable);
  SitPaintable *current_paintable, *current_self;

  current_paintable = sit_paintable_get_current_image (self->paintable);
  current_self = sit_scaler_new (current_paintable, self->scale);
  g_object_unref (current_paintable);

  return current_self;
}

static SitPaintableFlags
sit_scaler_paintable_get_flags (SitPaintable *paintable)
{
  SitScaler *self = SIT_SCALER (paintable);

  return sit_paintable_get_flags (self->paintable);
}

static int
sit_scaler_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitScaler *self = SIT_SCALER (paintable);

  return sit_paintable_get_intrinsic_width (self->paintable) / self->scale;
}

static int
sit_scaler_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitScaler *self = SIT_SCALER (paintable);

  return sit_paintable_get_intrinsic_height (self->paintable) / self->scale;
}

static double sit_scaler_paintable_get_intrinsic_aspect_ratio (SitPaintable *paintable)
{
  SitScaler *self = SIT_SCALER (paintable);

  return sit_paintable_get_intrinsic_aspect_ratio (self->paintable);
};

static void
sit_scaler_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_scaler_paintable_snapshot;
  iface->get_current_image = sit_scaler_paintable_get_current_image;
  iface->get_flags = sit_scaler_paintable_get_flags;
  iface->get_intrinsic_width = sit_scaler_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_scaler_paintable_get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = sit_scaler_paintable_get_intrinsic_aspect_ratio;
}

G_DEFINE_TYPE_EXTENDED (SitScaler, sit_scaler, G_TYPE_OBJECT, 0,
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                               sit_scaler_paintable_init))

static void
sit_scaler_dispose (GObject *object)
{
  SitScaler *self = SIT_SCALER (object);

  if (self->paintable)
    {
      const guint flags = sit_paintable_get_flags (self->paintable);

      if ((flags & SIT_PAINTABLE_STATIC_CONTENTS) == 0)
        g_signal_handlers_disconnect_by_func (self->paintable, sit_paintable_invalidate_contents, self);

      if ((flags & SIT_PAINTABLE_STATIC_SIZE) == 0)
        g_signal_handlers_disconnect_by_func (self->paintable, sit_paintable_invalidate_size, self);

      g_clear_object (&self->paintable);
    }

  G_OBJECT_CLASS (sit_scaler_parent_class)->dispose (object);
}

static void
sit_scaler_class_init (SitScalerClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = sit_scaler_dispose;
}

static void
sit_scaler_init (SitScaler *self)
{
  self->scale = 1.0;
}

SitPaintable *
sit_scaler_new (SitPaintable *paintable,
                double        scale)
{
  SitScaler *self;
  guint flags;

  g_return_val_if_fail (SIT_IS_PAINTABLE (paintable), NULL);
  g_return_val_if_fail (scale > 0.0, NULL);

  self = g_object_new (SIT_TYPE_SCALER, NULL);

  self->paintable = g_object_ref (paintable);
  flags = sit_paintable_get_flags (paintable);

  if ((flags & SIT_PAINTABLE_STATIC_CONTENTS) == 0)
    g_signal_connect_swapped (paintable, "invalidate-contents", G_CALLBACK (sit_paintable_invalidate_contents), self);

  if ((flags & SIT_PAINTABLE_STATIC_SIZE) == 0)
    g_signal_connect_swapped (paintable, "invalidate-size", G_CALLBACK (sit_paintable_invalidate_size), self);

  self->scale = scale;

  return SIT_PAINTABLE (self);
}
