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

#include "sit/sitcssstyleprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_ANIMATED_STYLE           (sit_css_animated_style_get_type ())
#define SIT_CSS_ANIMATED_STYLE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_ANIMATED_STYLE, SitCssAnimatedStyle))
#define SIT_CSS_ANIMATED_STYLE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_ANIMATED_STYLE, SitCssAnimatedStyleClass))
#define SIT_IS_CSS_ANIMATED_STYLE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_ANIMATED_STYLE))
#define SIT_IS_CSS_ANIMATED_STYLE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_ANIMATED_STYLE))
#define SIT_CSS_ANIMATED_STYLE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_ANIMATED_STYLE, SitCssAnimatedStyleClass))

typedef struct _SitCssAnimatedStyle           SitCssAnimatedStyle;
typedef struct _SitCssAnimatedStyleClass      SitCssAnimatedStyleClass;

struct _SitCssAnimatedStyle
{
  SitCssStyle parent;

  SitCssStyle           *style;                /* the style if we weren't animating */
  SitCssStyle           *parent_style;
  SitStyleProvider      *provider;

  gint64                 current_time;         /* the current time in our world */
  gpointer              *animations;           /* SitStyleAnimation**, least important one first */
  guint                  n_animations;
};

struct _SitCssAnimatedStyleClass
{
  SitCssStyleClass parent_class;
};

GType                   sit_css_animated_style_get_type         (void) G_GNUC_CONST;

SitCssStyle *           sit_css_animated_style_new              (SitCssStyle            *base_style,
                                                                 SitCssStyle            *parent_style,
                                                                 gint64                  timestamp,
                                                                 SitStyleProvider       *provider,
                                                                 SitCssStyle            *previous_style);
SitCssStyle *           sit_css_animated_style_new_advance      (SitCssAnimatedStyle    *source,
                                                                 SitCssStyle            *base_style,
                                                                 SitCssStyle            *parent_style,
                                                                 gint64                  timestamp,
                                                                 SitStyleProvider       *provider);

void                    sit_css_animated_style_set_animated_value(SitCssAnimatedStyle   *style,
                                                                 guint                   id,
                                                                 SitCssValue            *value);
SitCssValue *           sit_css_animated_style_get_intrinsic_value (SitCssAnimatedStyle *style,
                                                                 guint                   id);

gboolean                sit_css_animated_style_set_animated_custom_value (SitCssAnimatedStyle *animated,
                                                                 int                     id,
                                                                 SitCssVariableValue    *value);

void                    sit_css_animated_style_recompute        (SitCssAnimatedStyle    *style);
SitCssVariableValue *   sit_css_animated_style_get_intrinsic_custom_value (SitCssAnimatedStyle *style,
                                                                 int                     id);

SitCssStyle *           sit_css_animated_style_get_base_style   (SitCssAnimatedStyle    *style);
SitCssStyle *           sit_css_animated_style_get_parent_style (SitCssAnimatedStyle    *style);
SitStyleProvider *      sit_css_animated_style_get_provider     (SitCssAnimatedStyle    *style);

G_END_DECLS

