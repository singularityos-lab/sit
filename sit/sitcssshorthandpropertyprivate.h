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

#include <glib-object.h>

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sit/sitcssstylepropertyprivate.h"
#include "sit/sitstylepropertyprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_SHORTHAND_PROPERTY           (_sit_css_shorthand_property_get_type ())
#define SIT_CSS_SHORTHAND_PROPERTY(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_SHORTHAND_PROPERTY, SitCssShorthandProperty))
#define SIT_CSS_SHORTHAND_PROPERTY_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_SHORTHAND_PROPERTY, SitCssShorthandPropertyClass))
#define SIT_IS_CSS_SHORTHAND_PROPERTY(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_SHORTHAND_PROPERTY))
#define SIT_IS_CSS_SHORTHAND_PROPERTY_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_SHORTHAND_PROPERTY))
#define SIT_CSS_SHORTHAND_PROPERTY_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_SHORTHAND_PROPERTY, SitCssShorthandPropertyClass))

typedef struct _SitCssShorthandProperty           SitCssShorthandProperty;
typedef struct _SitCssShorthandPropertyClass      SitCssShorthandPropertyClass;

typedef gboolean              (* SitCssShorthandPropertyParseFunc)      (SitCssShorthandProperty *shorthand,
                                                                         SitCssValue            **values,
                                                                         SitCssParser            *parser);

struct _SitCssShorthandProperty
{
  SitStyleProperty parent;

  GPtrArray *subproperties;

  guint id;

  SitCssShorthandPropertyParseFunc parse;
};

struct _SitCssShorthandPropertyClass
{
  SitStylePropertyClass parent_class;
};

void                    _sit_css_shorthand_property_init_properties     (void);

GType                   _sit_css_shorthand_property_get_type            (void) G_GNUC_CONST;

SitCssStyleProperty *   _sit_css_shorthand_property_get_subproperty     (SitCssShorthandProperty *shorthand,
                                                                         guint                    property);
guint                   _sit_css_shorthand_property_get_n_subproperties (SitCssShorthandProperty *shorthand) G_GNUC_CONST;

guint                   _sit_css_shorthand_property_get_id              (SitCssShorthandProperty *shorthand) G_GNUC_CONST;


G_END_DECLS

