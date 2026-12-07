/*
 * Copyright © 2018 Red Hat Inc.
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

#include "sitcssimagepaintableprivate.h"
#include "sitcssvalueprivate.h"

#include "sitprivate.h"

G_DEFINE_TYPE (SitCssImagePaintable, sit_css_image_paintable, SIT_TYPE_CSS_IMAGE)

static inline GdkPaintable *
get_paintable (SitCssImagePaintable *paintable)
{
  if (paintable->static_paintable)
    return paintable->static_paintable;

  return paintable->paintable;
}

static int
sit_css_image_paintable_get_width (SitCssImage *image)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);

  return gdk_paintable_get_intrinsic_width (get_paintable (paintable));
}

static int
sit_css_image_paintable_get_height (SitCssImage *image)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);

  return gdk_paintable_get_intrinsic_height (get_paintable (paintable));
}

static double
sit_css_image_paintable_get_aspect_ratio (SitCssImage *image)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);

  return gdk_paintable_get_intrinsic_aspect_ratio (get_paintable (paintable));
}

static void
sit_css_image_paintable_snapshot (SitCssImage *image,
                                  SitSnapshot *snapshot,
                                  double       width,
                                  double       height)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);

  gdk_paintable_snapshot (get_paintable (paintable),
                          snapshot,
                          width, height);
}

static SitCssImage *
sit_css_image_paintable_get_static_image (SitCssImage *image)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);
  GdkPaintable *static_image;
  SitCssImage *result;

  static_image = gdk_paintable_get_current_image (paintable->paintable);

  if (paintable->static_paintable == static_image)
    {
      result = g_object_ref (image);
    }
  else
    {
      result = sit_css_image_paintable_new (paintable->paintable,
                                            static_image);
    }

  g_object_unref (static_image);

  return result;
}

static SitCssImage *
sit_css_image_paintable_compute (SitCssImage          *image,
                                 guint                 property_id,
                                 SitCssComputeContext *context)
{
  return sit_css_image_paintable_get_static_image (image);
}

static gboolean
sit_css_image_paintable_equal (SitCssImage *image1,
                               SitCssImage *image2)
{
  SitCssImagePaintable *paintable1 = SIT_CSS_IMAGE_PAINTABLE (image1);
  SitCssImagePaintable *paintable2 = SIT_CSS_IMAGE_PAINTABLE (image2);

  return paintable1->paintable == paintable2->paintable
      && paintable1->static_paintable == paintable2->static_paintable;
}

#define GDK_PAINTABLE_IMMUTABLE (GDK_PAINTABLE_STATIC_SIZE | GDK_PAINTABLE_STATIC_CONTENTS)
static gboolean
sit_css_image_paintable_is_dynamic (SitCssImage *image)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (image);

  return (gdk_paintable_get_flags (paintable->paintable) & GDK_PAINTABLE_IMMUTABLE) == GDK_PAINTABLE_IMMUTABLE;
}

static SitCssImage *
sit_css_image_paintable_get_dynamic_image (SitCssImage *image,
                                           gint64       monotonic_time)
{
  return sit_css_image_paintable_get_static_image (image);
}

static void
sit_css_image_paintable_print (SitCssImage *image,
                               GString     *string)
{
  g_string_append (string, "none /* FIXME */");
}

static void
sit_css_image_paintable_dispose (GObject *object)
{
  SitCssImagePaintable *paintable = SIT_CSS_IMAGE_PAINTABLE (object);

  g_clear_object (&paintable->paintable);
  g_clear_object (&paintable->static_paintable);

  G_OBJECT_CLASS (sit_css_image_paintable_parent_class)->dispose (object);
}

static gboolean
sit_css_image_paintable_is_computed (SitCssImage *image)
{
  SitCssImagePaintable *self = SIT_CSS_IMAGE_PAINTABLE (image);

  return (gdk_paintable_get_flags (self->paintable) & GDK_PAINTABLE_IMMUTABLE) == GDK_PAINTABLE_IMMUTABLE;
}

static gboolean
sit_css_image_paintable_contains_current_color (SitCssImage *image)
{
  return FALSE;
}

static SitCssImage *
sit_css_image_paintable_resolve (SitCssImage          *image,
                                 SitCssComputeContext *context,
                                 SitCssValue          *value)
{
  return g_object_ref (image);
}

static void
sit_css_image_paintable_class_init (SitCssImagePaintableClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  image_class->get_width = sit_css_image_paintable_get_width;
  image_class->get_height = sit_css_image_paintable_get_height;
  image_class->get_aspect_ratio = sit_css_image_paintable_get_aspect_ratio;
  image_class->snapshot = sit_css_image_paintable_snapshot;
  image_class->print = sit_css_image_paintable_print;
  image_class->compute = sit_css_image_paintable_compute;
  image_class->equal = sit_css_image_paintable_equal;
  image_class->is_dynamic = sit_css_image_paintable_is_dynamic;
  image_class->is_computed = sit_css_image_paintable_is_computed;
  image_class->get_dynamic_image = sit_css_image_paintable_get_dynamic_image;
  image_class->contains_current_color = sit_css_image_paintable_contains_current_color;
  image_class->resolve = sit_css_image_paintable_resolve;

  object_class->dispose = sit_css_image_paintable_dispose;
}

static void
sit_css_image_paintable_init (SitCssImagePaintable *image_paintable)
{
}

SitCssImage *
sit_css_image_paintable_new (GdkPaintable *paintable,
                             GdkPaintable *static_paintable)
{
  SitCssImage *image;

  sit_internal_return_val_if_fail (GDK_IS_PAINTABLE (paintable), NULL);
  sit_internal_return_val_if_fail (static_paintable == NULL || GDK_IS_PAINTABLE (static_paintable), NULL);

  image = g_object_new (SIT_TYPE_CSS_IMAGE_PAINTABLE, NULL);
  
  SIT_CSS_IMAGE_PAINTABLE (image)->paintable = g_object_ref (paintable);
  if (static_paintable)
    SIT_CSS_IMAGE_PAINTABLE (image)->static_paintable = g_object_ref (static_paintable);

  return image;
}
