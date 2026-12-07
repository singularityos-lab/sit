/*
 * Copyright © 2012 Red Hat Inc.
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
#include "sit/sitcssvalueprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_LINEAR           (_sit_css_image_linear_get_type ())
#define SIT_CSS_IMAGE_LINEAR(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_LINEAR, SitCssImageLinear))
#define SIT_CSS_IMAGE_LINEAR_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_LINEAR, SitCssImageLinearClass))
#define SIT_IS_CSS_IMAGE_LINEAR(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_LINEAR))
#define SIT_IS_CSS_IMAGE_LINEAR_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_LINEAR))
#define SIT_CSS_IMAGE_LINEAR_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_LINEAR, SitCssImageLinearClass))

typedef struct _SitCssImageLinear           SitCssImageLinear;
typedef struct _SitCssImageLinearClass      SitCssImageLinearClass;
typedef struct _SitCssImageLinearColorStop  SitCssImageLinearColorStop;

struct _SitCssImageLinearColorStop {
  SitCssValue        *transition_hint;
  SitCssValue        *color;
  SitCssValue        *offset;
};

struct _SitCssImageLinear
{
  SitCssImage parent;

  guint side;  /* side the gradient should go to or 0 for angle */
  guint repeating :1;
  SitCssValue *angle;

  SitCssColorSpace color_space;
  SitCssHueInterpolation hue_interp;

  guint n_stops;
  SitCssImageLinearColorStop *color_stops;
};

struct _SitCssImageLinearClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_linear_get_type             (void) G_GNUC_CONST;

G_END_DECLS

