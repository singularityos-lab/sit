/*
 * Copyright (c) 2015 Red Hat, Inc.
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


#include <sit/sitbox.h>


#define SIT_TYPE_INSPECTOR_STRV_EDITOR            (sit_inspector_strv_editor_get_type())
#define SIT_INSPECTOR_STRV_EDITOR(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_STRV_EDITOR, SitInspectorStrvEditor))
#define SIT_INSPECTOR_STRV_EDITOR_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_STRV_EDITOR, SitInspectorStrvEditorClass))
#define SIT_INSPECTOR_IS_STRV_EDITOR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_STRV_EDITOR))
#define SIT_INSPECTOR_IS_STRV_EDITOR_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_STRV_EDITOR))
#define SIT_INSPECTOR_STRV_EDITOR_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_STRV_EDITOR, SitInspectorStrvEditorClass))


typedef struct
{
  SitBox parent;

  SitWidget *box;
  SitWidget *button;

  gboolean blocked;
} SitInspectorStrvEditor;

typedef struct
{
  SitBoxClass parent;

  void (* changed) (SitInspectorStrvEditor *editor);

} SitInspectorStrvEditorClass;


G_BEGIN_DECLS


GType sit_inspector_strv_editor_get_type (void);

void    sit_inspector_strv_editor_set_strv (SitInspectorStrvEditor  *editor,
                                            char                   **strv);

char **sit_inspector_strv_editor_get_strv (SitInspectorStrvEditor  *editor);

G_END_DECLS



// vim: set et:
