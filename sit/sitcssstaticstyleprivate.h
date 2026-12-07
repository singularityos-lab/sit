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

#include "sit/sitcountingbloomfilterprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_STATIC_STYLE           (sit_css_static_style_get_type ())
#define SIT_CSS_STATIC_STYLE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_STATIC_STYLE, SitCssStaticStyle))
#define SIT_CSS_STATIC_STYLE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_STATIC_STYLE, SitCssStaticStyleClass))
#define SIT_IS_CSS_STATIC_STYLE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_STATIC_STYLE))
#define SIT_IS_CSS_STATIC_STYLE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_STATIC_STYLE))
#define SIT_CSS_STATIC_STYLE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_STATIC_STYLE, SitCssStaticStyleClass))

typedef struct _SitCssStaticStyleClass      SitCssStaticStyleClass;


struct _SitCssStaticStyle
{
  SitCssStyle parent;

  GPtrArray             *sections;             /* sections the values are defined in */
  GPtrArray             *original_values;

  SitCssChange           change;               /* change as returned by value lookup */
};

struct _SitCssStaticStyleClass
{
  SitCssStyleClass parent_class;
};

GType                   sit_css_static_style_get_type           (void) G_GNUC_CONST;

SitCssStyle *           sit_css_static_style_get_default        (void);
SitCssStyle *           sit_css_static_style_new_compute        (SitStyleProvider               *provider,
                                                                 const SitCountingBloomFilter   *filter,
                                                                 SitCssNode                     *node,
                                                                 SitCssChange                    change);
SitCssChange            sit_css_static_style_get_change         (SitCssStaticStyle              *style);

G_END_DECLS

