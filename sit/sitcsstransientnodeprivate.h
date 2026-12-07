/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Benjamin Otte <otte@gnome.org>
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

#include "sitcssnodeprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_TRANSIENT_NODE           (sit_css_transient_node_get_type ())
#define SIT_CSS_TRANSIENT_NODE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_TRANSIENT_NODE, SitCssTransientNode))
#define SIT_CSS_TRANSIENT_NODE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_TRANSIENT_NODE, SitCssTransientNodeClass))
#define SIT_IS_CSS_TRANSIENT_NODE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_TRANSIENT_NODE))
#define SIT_IS_CSS_TRANSIENT_NODE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_TRANSIENT_NODE))
#define SIT_CSS_TRANSIENT_NODE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_TRANSIENT_NODE, SitCssTransientNodeClass))

typedef struct _SitCssTransientNode           SitCssTransientNode;
typedef struct _SitCssTransientNodeClass      SitCssTransientNodeClass;

struct _SitCssTransientNode
{
  SitCssNode node;
};

struct _SitCssTransientNodeClass
{
  SitCssNodeClass node_class;
};

GType                   sit_css_transient_node_get_type         (void) G_GNUC_CONST;

SitCssNode *            sit_css_transient_node_new              (SitCssNode     *parent);

G_END_DECLS

