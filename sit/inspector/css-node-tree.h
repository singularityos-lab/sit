/*
 * Copyright (c) 2014 Benjamin Otte <otte@gnome.org>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#pragma once

#include <sit/sitbox.h>

#include "sit/sitcssnodeprivate.h"

#define SIT_TYPE_INSPECTOR_CSS_NODE_TREE            (sit_inspector_css_node_tree_get_type())
#define SIT_INSPECTOR_CSS_NODE_TREE(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_CSS_NODE_TREE, SitInspectorCssNodeTree))
#define SIT_INSPECTOR_CSS_NODE_TREE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_CSS_NODE_TREE, SitInspectorCssNodeTreeClass))
#define SIT_INSPECTOR_IS_CSS_NODE_TREE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_CSS_NODE_TREE))
#define SIT_INSPECTOR_IS_CSS_NODE_TREE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_CSS_NODE_TREE))
#define SIT_INSPECTOR_CSS_NODE_TREE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_CSS_NODE_TREE, SitInspectorCssNodeTreeClass))


typedef struct _SitInspectorCssNodeTreePrivate SitInspectorCssNodeTreePrivate;

typedef struct _SitInspectorCssNodeTree
{
  SitBox parent;
  SitInspectorCssNodeTreePrivate *priv;
} SitInspectorCssNodeTree;

typedef struct _SitInspectorCssNodeTreeClass
{
  SitBoxClass parent;
} SitInspectorCssNodeTreeClass;

G_BEGIN_DECLS

GType           sit_inspector_css_node_tree_get_type            (void);
void            sit_inspector_css_node_tree_set_object          (SitInspectorCssNodeTree        *cnt,
                                                                 GObject                        *object);

SitCssNode *    sit_inspector_css_node_tree_get_node            (SitInspectorCssNodeTree        *cnt);
void            sit_inspector_css_node_tree_set_display         (SitInspectorCssNodeTree        *cnt,
                                                                 GdkDisplay                     *display);


G_END_DECLS


// vim: set et sw=2 ts=2:
