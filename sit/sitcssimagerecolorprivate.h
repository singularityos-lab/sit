/*
 * Copyright © 2016 Red Hat Inc.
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

#include "sit/sitcssimageurlprivate.h"
#include "sit/sitcssvalueprivate.h"
#include "sit/render/sitrendertypes.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_RECOLOR           (_sit_css_image_recolor_get_type ())
#define SIT_CSS_IMAGE_RECOLOR(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_RECOLOR, SitCssImageRecolor))
#define SIT_CSS_IMAGE_RECOLOR_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_RECOLOR, SitCssImageRecolorClass))
#define SIT_IS_CSS_IMAGE_RECOLOR(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_RECOLOR))
#define SIT_IS_CSS_IMAGE_RECOLOR_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_RECOLOR))
#define SIT_CSS_IMAGE_RECOLOR_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_RECOLOR, SitCssImageRecolorClass))

typedef struct _SitCssImageRecolor           SitCssImageRecolor;
typedef struct _SitCssImageRecolorClass      SitCssImageRecolorClass;

struct _SitCssImageRecolor
{
  SitCssImage parent;

  GFile *file;
  SitCssValue *color;
  SitCssValue *palette;
  SitRenderNode *node;
  double width;
  double height;
  gboolean single_path;
  gboolean has_strokes;
  gboolean only_fg;
};

struct _SitCssImageRecolorClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_recolor_get_type             (void) G_GNUC_CONST;

G_END_DECLS

