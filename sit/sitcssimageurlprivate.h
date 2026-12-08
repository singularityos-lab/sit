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

#define SIT_TYPE_CSS_IMAGE_URL           (_sit_css_image_url_get_type ())
#define SIT_CSS_IMAGE_URL(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_URL, SitCssImageUrl))
#define SIT_CSS_IMAGE_URL_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_URL, SitCssImageUrlClass))
#define SIT_IS_CSS_IMAGE_URL(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_URL))
#define SIT_IS_CSS_IMAGE_URL_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_URL))
#define SIT_CSS_IMAGE_URL_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_URL, SitCssImageUrlClass))

typedef struct _SitCssImageUrl           SitCssImageUrl;
typedef struct _SitCssImageUrlClass      SitCssImageUrlClass;

struct _SitCssImageUrl
{
  SitCssImage parent;

  GFile           *file;                /* the file we're loading from */
  SitCssImage     *loaded_image;        /* the actual image we render */
};

struct _SitCssImageUrlClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_url_get_type             (void) G_GNUC_CONST;

G_END_DECLS

