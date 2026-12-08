/*
 * Copyright © 2013 Red Hat Inc.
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
 * Authors: Alexander Larsson <alexl@gnome.org>
 */

#pragma once

#include "sit/sitcssimageprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_SCALED           (_sit_css_image_scaled_get_type ())
#define SIT_CSS_IMAGE_SCALED(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_SCALED, SitCssImageScaled))
#define SIT_CSS_IMAGE_SCALED_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_SCALED, SitCssImageScaledClass))
#define SIT_IS_CSS_IMAGE_SCALED(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_SCALED))
#define SIT_IS_CSS_IMAGE_SCALED_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_SCALED))
#define SIT_CSS_IMAGE_SCALED_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_SCALED, SitCssImageScaledClass))

typedef struct _SitCssImageScaled           SitCssImageScaled;
typedef struct _SitCssImageScaledClass      SitCssImageScaledClass;

struct _SitCssImageScaled
{
  SitCssImage parent;

  SitCssImage **images;
  int           n_images;
  int          *scales;
};

struct _SitCssImageScaledClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_scaled_get_type             (void) G_GNUC_CONST;

G_END_DECLS

