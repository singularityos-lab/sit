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

#include "config.h"

#include "sitcsstransientnodeprivate.h"
#include "sitprivate.h"

G_DEFINE_TYPE (SitCssTransientNode, sit_css_transient_node, SIT_TYPE_CSS_NODE)

static SitCssStyle *
sit_css_transient_node_update_style (SitCssNode                   *cssnode,
                                     const SitCountingBloomFilter *filter,
                                     SitCssChange                  change,
                                     gint64                        timestamp,
                                     SitCssStyle                  *style)
{
  /* This should get rid of animations */
  return SIT_CSS_NODE_CLASS (sit_css_transient_node_parent_class)->update_style (cssnode, filter, change, 0, style);
}

static void
sit_css_transient_node_class_init (SitCssTransientNodeClass *klass)
{
  SitCssNodeClass *node_class = SIT_CSS_NODE_CLASS (klass);

  node_class->update_style = sit_css_transient_node_update_style;
}

static void
sit_css_transient_node_init (SitCssTransientNode *cssnode)
{
  sit_css_node_set_visible (SIT_CSS_NODE (cssnode), FALSE);
}

SitCssNode *
sit_css_transient_node_new (SitCssNode *parent)
{
  SitCssNode *result;

  sit_internal_return_val_if_fail (SIT_IS_CSS_NODE (parent), NULL);

  result = g_object_new (SIT_TYPE_CSS_TRANSIENT_NODE, NULL);
  sit_css_node_declaration_unref (result->decl);
  result->decl = sit_css_node_declaration_ref (parent->decl);

  return result;
}

