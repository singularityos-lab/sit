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
#include "sit/siticontheme.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE_ICON_THEME           (_sit_css_image_icon_theme_get_type ())
#define SIT_CSS_IMAGE_ICON_THEME(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE_ICON_THEME, SitCssImageIconTheme))
#define SIT_CSS_IMAGE_ICON_THEME_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE_ICON_THEME, SitCssImageIconThemeClass))
#define SIT_IS_CSS_IMAGE_ICON_THEME(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE_ICON_THEME))
#define SIT_IS_CSS_IMAGE_ICON_THEME_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE_ICON_THEME))
#define SIT_CSS_IMAGE_ICON_THEME_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE_ICON_THEME, SitCssImageIconThemeClass))

typedef struct _SitCssImageIconTheme           SitCssImageIconTheme;
typedef struct _SitCssImageIconThemeClass      SitCssImageIconThemeClass;

struct _SitCssImageIconTheme
{
  SitCssImage parent;

  SitIconTheme *icon_theme;
  SitCssValue *colors[4];
  int serial;
  int scale;
  char *name;

  int cached_size;
  gboolean cached_symbolic;
  SitIconPaintable *cached_icon;
};

struct _SitCssImageIconThemeClass
{
  SitCssImageClass parent_class;
};

GType          _sit_css_image_icon_theme_get_type             (void) G_GNUC_CONST;

G_END_DECLS

