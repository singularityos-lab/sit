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

#pragma once

#include "sit/sitcssimageprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_PAINTABLE           (sit_css_image_paintable_get_type ())
#define SIT_CSS_IMAGE_PAINTABLE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_PAINTABLE, SitCssImagePaintable))
#define SIT_CSS_IMAGE_PAINTABLE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_PAINTABLE, SitCssImagePaintableClass))
#define SIT_IS_CSS_IMAGE_PAINTABLE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_PAINTABLE))
#define SIT_IS_CSS_IMAGE_PAINTABLE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_PAINTABLE))
#define SIT_CSS_IMAGE_PAINTABLE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_PAINTABLE, SitCssImagePaintableClass))

typedef struct _SitCssImagePaintable           SitCssImagePaintable;
typedef struct _SitCssImagePaintableClass      SitCssImagePaintableClass;

struct _SitCssImagePaintable
{
  SitCssImage parent;

  GdkPaintable *paintable; /* the paintable we observe */
  GdkPaintable *static_paintable; /* the paintable we render (only set for computed values) */
};

struct _SitCssImagePaintableClass
{
  SitCssImageClass parent_class;
};

GType           sit_css_image_paintable_get_type              (void) G_GNUC_CONST;

SitCssImage *   sit_css_image_paintable_new                   (GdkPaintable     *paintable,
                                                               GdkPaintable     *static_paintable);

G_END_DECLS

