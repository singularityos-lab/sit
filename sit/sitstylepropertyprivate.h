/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcssvalueprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_STYLE_PROPERTY           (_sit_style_property_get_type ())
#define SIT_STYLE_PROPERTY(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_STYLE_PROPERTY, SitStyleProperty))
#define SIT_STYLE_PROPERTY_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_STYLE_PROPERTY, SitStylePropertyClass))
#define SIT_IS_STYLE_PROPERTY(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_STYLE_PROPERTY))
#define SIT_IS_STYLE_PROPERTY_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_STYLE_PROPERTY))
#define SIT_STYLE_PROPERTY_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_STYLE_PROPERTY, SitStylePropertyClass))

typedef struct _SitStyleProperty           SitStyleProperty;
typedef struct _SitStylePropertyClass      SitStylePropertyClass;

typedef SitCssValue *   (* SitStyleQueryFunc)        (guint                   id,
						      gpointer                data);

struct _SitStyleProperty
{
  GObject parent;

  char *name;
};

struct _SitStylePropertyClass
{
  GObjectClass  parent_class;
  
  SitCssValue *     (* parse_value)                        (SitStyleProperty *      property,
                                                            SitCssParser           *parser);

  GHashTable   *properties;
};

GType               _sit_style_property_get_type             (void) G_GNUC_CONST;

void                _sit_style_property_init_properties      (void);

SitStyleProperty *       _sit_style_property_lookup        (const char             *name);

const char *             _sit_style_property_get_name      (SitStyleProperty       *property);

SitCssValue *            _sit_style_property_parse_value   (SitStyleProperty *      property,
                                                            SitCssParser           *parser);

G_END_DECLS

