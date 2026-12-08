/*
 * Copyright © 2011 Red Hat Inc.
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

#define SIT_TYPE_CSS_IMAGE_INVALID           (sit_css_image_invalid_get_type ())
#define SIT_CSS_IMAGE_INVALID(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_INVALID, SitCssImageInvalid))
#define SIT_CSS_IMAGE_INVALID_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_INVALID, SitCssImageInvalidClass))
#define SIT_IS_CSS_IMAGE_INVALID(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_INVALID))
#define SIT_IS_CSS_IMAGE_INVALID_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_INVALID))
#define SIT_CSS_IMAGE_INVALID_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_INVALID, SitCssImageInvalidClass))

typedef struct _SitCssImageInvalid           SitCssImageInvalid;
typedef struct _SitCssImageInvalidClass      SitCssImageInvalidClass;

struct _SitCssImageInvalid
{
  SitCssImage parent;

  GFile           *file;                /* the file we're loading from */
  SitCssImage     *loaded_image;        /* the actual image we render */
};

struct _SitCssImageInvalidClass
{
  SitCssImageClass parent_class;
};

GType           sit_css_image_invalid_get_type                  (void) G_GNUC_CONST;

SitCssImage *   sit_css_image_invalid_new                       (void);


G_END_DECLS

