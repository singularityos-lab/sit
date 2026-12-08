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

#include "sit/sitstylepropertyprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_STYLE_PROPERTY           (_sit_css_style_property_get_type ())
#define SIT_CSS_STYLE_PROPERTY(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_STYLE_PROPERTY, SitCssStyleProperty))
#define SIT_CSS_STYLE_PROPERTY_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_STYLE_PROPERTY, SitCssStylePropertyClass))
#define SIT_IS_CSS_STYLE_PROPERTY(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_STYLE_PROPERTY))
#define SIT_IS_CSS_STYLE_PROPERTY_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_STYLE_PROPERTY))
#define SIT_CSS_STYLE_PROPERTY_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_STYLE_PROPERTY, SitCssStylePropertyClass))

typedef struct _SitCssStyleProperty           SitCssStyleProperty;
typedef struct _SitCssStylePropertyClass      SitCssStylePropertyClass;

typedef SitCssValue *    (* SitCssStylePropertyParseFunc)  (SitCssStyleProperty    *property,
                                                            SitCssParser           *parser);
typedef void             (* SitCssStylePropertyQueryFunc)  (SitCssStyleProperty    *property,
                                                            SitCssValue            *cssvalue,
                                                            GValue                 *value);
struct _SitCssStyleProperty
{
  SitStyleProperty parent;

  SitCssValue *initial_value;
  guint id;
  SitCssAffects affects;
  guint inherit :1;
  guint animated :1;

  SitCssStylePropertyParseFunc parse_value;
  SitCssStylePropertyQueryFunc query_value;
};

struct _SitCssStylePropertyClass
{
  SitStylePropertyClass parent_class;

  GPtrArray *style_properties;
};

GType                   _sit_css_style_property_get_type        (void) G_GNUC_CONST;

void                    _sit_css_style_property_init_properties (void);

guint                   _sit_css_style_property_get_n_properties(void) G_GNUC_CONST;
SitCssStyleProperty *   _sit_css_style_property_lookup_by_id    (guint                   id);

gboolean                _sit_css_style_property_is_inherit      (SitCssStyleProperty    *property);
gboolean                _sit_css_style_property_is_animated     (SitCssStyleProperty    *property);
SitCssAffects           _sit_css_style_property_get_affects     (SitCssStyleProperty    *property);
gboolean                _sit_css_style_property_affects_size    (SitCssStyleProperty    *property);
gboolean                _sit_css_style_property_affects_font    (SitCssStyleProperty    *property);
guint                   _sit_css_style_property_get_id          (SitCssStyleProperty    *property);
SitCssValue  *          _sit_css_style_property_get_initial_value
                                                                (SitCssStyleProperty    *property);

void                    _sit_css_style_property_print_value     (SitCssStyleProperty    *property,
                                                                 SitCssValue            *value,
                                                                 GString                *string);

/* XXX - find a better place for these */
SitCssValue * sit_css_font_family_value_parse (SitCssParser *parser);
SitCssValue * sit_css_font_size_value_parse   (SitCssParser *parser);

G_END_DECLS

