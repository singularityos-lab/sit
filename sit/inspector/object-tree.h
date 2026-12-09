/*
 * Copyright (c) 2008-2009  Christian Hammond
 * Copyright (c) 2008-2009  David Trowbridge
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
#include <sit/deprecated/sittreemodel.h>

#define SIT_TYPE_INSPECTOR_OBJECT_TREE            (sit_inspector_object_tree_get_type())
#define SIT_INSPECTOR_OBJECT_TREE(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_OBJECT_TREE, SitInspectorObjectTree))
#define SIT_INSPECTOR_OBJECT_TREE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_OBJECT_TREE, SitInspectorObjectTreeClass))
#define SIT_INSPECTOR_IS_OBJECT_TREE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_OBJECT_TREE))
#define SIT_INSPECTOR_IS_OBJECT_TREE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_OBJECT_TREE))
#define SIT_INSPECTOR_OBJECT_TREE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_OBJECT_TREE, SitInspectorObjectTreeClass))


typedef struct _SitInspectorObjectTreePrivate SitInspectorObjectTreePrivate;

typedef struct _SitInspectorObjectTree
{
  SitBox parent;
  SitInspectorObjectTreePrivate *priv;
} SitInspectorObjectTree;

typedef struct _SitInspectorObjectTreeClass
{
  SitBoxClass parent;

  void (*object_selected)  (SitInspectorObjectTree *wt,
                            GObject                *object);
  void (*object_activated) (SitInspectorObjectTree *wt,
                            GObject                *object);
} SitInspectorObjectTreeClass;


G_BEGIN_DECLS


GType      sit_inspector_object_tree_get_type            (void);

char *     sit_inspector_get_object_title                (GObject                *object);

void       sit_inspector_object_tree_select_object       (SitInspectorObjectTree *wt,
                                                          GObject                *object);
void       sit_inspector_object_tree_activate_object     (SitInspectorObjectTree *wt,
                                                          GObject                *object);

GObject   *sit_inspector_object_tree_get_selected        (SitInspectorObjectTree *wt);

void       sit_inspector_object_tree_set_display         (SitInspectorObjectTree *wt,
                                                          SitDisplay             *display);

G_END_DECLS



// vim: set et sw=2 ts=2:
