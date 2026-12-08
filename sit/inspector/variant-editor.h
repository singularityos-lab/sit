/*
 * Copyright (c) 2014 Red Hat, Inc.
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


#include <sit/sitwidget.h>
#include <sit/sitsizegroup.h>


#define SIT_TYPE_INSPECTOR_VARIANT_EDITOR            (sit_inspector_variant_editor_get_type())
#define SIT_INSPECTOR_VARIANT_EDITOR(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_VARIANT_EDITOR, SitInspectorVariantEditor))
#define SIT_INSPECTOR_IS_VARIANT_EDITOR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_VARIANT_EDITOR))


typedef struct _SitInspectorVariantEditor SitInspectorVariantEditor;

G_BEGIN_DECLS

typedef void (* SitInspectorVariantEditorChanged) (SitWidget *editor,
                                                   gpointer   data);

GType      sit_inspector_variant_editor_get_type (void);
SitWidget *sit_inspector_variant_editor_new      (const GVariantType               *type,
                                                  SitInspectorVariantEditorChanged  callback,
                                                  gpointer                          data);
void       sit_inspector_variant_editor_set_type (SitWidget                        *editor,
                                                  const GVariantType               *type);
void       sit_inspector_variant_editor_set_value (SitWidget                       *editor,
                                                   GVariant                        *value);
GVariant * sit_inspector_variant_editor_get_value (SitWidget                       *editor);


G_END_DECLS



// vim: set et:
