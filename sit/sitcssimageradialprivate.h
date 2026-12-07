/*
 * Copyright © 2015 Red Hat Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#include "sit/sitcssimageprivate.h"
#include "sit/sitcssvalueprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_RADIAL           (_sit_css_image_radial_get_type ())
#define SIT_CSS_IMAGE_RADIAL(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_RADIAL, SitCssImageRadial))
#define SIT_CSS_IMAGE_RADIAL_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_RADIAL, SitCssImageRadialClass))
#define SIT_IS_CSS_IMAGE_RADIAL(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_RADIAL))
#define SIT_IS_CSS_IMAGE_RADIAL_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_RADIAL))
#define SIT_CSS_IMAGE_RADIAL_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_RADIAL, SitCssImageRadialClass))

typedef struct _SitCssImageRadial           SitCssImageRadial;
typedef struct _SitCssImageRadialClass      SitCssImageRadialClass;
typedef struct _SitCssImageRadialColorStop  SitCssImageRadialColorStop;

struct _SitCssImageRadialColorStop {
  SitCssValue        *transition_hint;
  SitCssValue        *color;
  SitCssValue        *offset;
};

typedef enum {
  SIT_CSS_EXPLICIT_SIZE,
  SIT_CSS_CLOSEST_SIDE,
  SIT_CSS_FARTHEST_SIDE,
  SIT_CSS_CLOSEST_CORNER,
  SIT_CSS_FARTHEST_CORNER
} SitCssRadialSize;

struct _SitCssImageRadial
{
  SitCssImage parent;

  SitCssValue *position;
  SitCssValue *sizes[2];

  SitCssColorSpace color_space;
  SitCssHueInterpolation hue_interp;

  guint n_stops;
  SitCssImageRadialColorStop *color_stops;

  SitCssRadialSize size;
  guint circle : 1;
  guint repeating :1;
};

struct _SitCssImageRadialClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_radial_get_type             (void) G_GNUC_CONST;

G_END_DECLS

