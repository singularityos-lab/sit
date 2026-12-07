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

#define SIT_TYPE_CSS_IMAGE_CONIC           (sit_css_image_conic_get_type ())
#define SIT_CSS_IMAGE_CONIC(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_CONIC, SitCssImageConic))
#define SIT_CSS_IMAGE_CONIC_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_CONIC, SitCssImageConicClass))
#define SIT_IS_CSS_IMAGE_CONIC(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_CONIC))
#define SIT_IS_CSS_IMAGE_CONIC_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_CONIC))
#define SIT_CSS_IMAGE_CONIC_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_CONIC, SitCssImageConicClass))

typedef struct _SitCssImageConic           SitCssImageConic;
typedef struct _SitCssImageConicClass      SitCssImageConicClass;
typedef struct _SitCssImageConicColorStop  SitCssImageConicColorStop;

struct _SitCssImageConicColorStop {
  SitCssValue        *offset;
  SitCssValue        *transition_hint;
  SitCssValue        *color;
};

struct _SitCssImageConic
{
  SitCssImage parent;

  SitCssValue *center;
  SitCssValue *rotation;

  SitCssColorSpace color_space;
  SitCssHueInterpolation hue_interp;

  guint n_stops;
  SitCssImageConicColorStop *color_stops;
};

struct _SitCssImageConicClass
{
  SitCssImageClass parent_class;
};

GType           sit_css_image_conic_get_type                    (void) G_GNUC_CONST;

G_END_DECLS

