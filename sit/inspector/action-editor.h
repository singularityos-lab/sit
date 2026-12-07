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


#define SIT_TYPE_INSPECTOR_ACTION_EDITOR            (sit_inspector_action_editor_get_type())
#define SIT_INSPECTOR_ACTION_EDITOR(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_ACTION_EDITOR, SitInspectorActionEditor))
#define SIT_INSPECTOR_IS_ACTION_EDITOR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_ACTION_EDITOR))


typedef struct _SitInspectorActionEditor SitInspectorActionEditor;

G_BEGIN_DECLS

GType      sit_inspector_action_editor_get_type (void);
SitWidget *sit_inspector_action_editor_new      (void);
void       sit_inspector_action_editor_set      (SitInspectorActionEditor *self,
                                                 GObject                  *owner,
                                                 const char               *name);
void       sit_inspector_action_editor_update   (SitInspectorActionEditor *self);

G_END_DECLS



// vim: set et:
