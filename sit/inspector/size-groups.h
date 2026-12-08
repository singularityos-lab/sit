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

#define SIT_TYPE_INSPECTOR_SIZE_GROUPS            (sit_inspector_size_groups_get_type())
#define SIT_INSPECTOR_SIZE_GROUPS(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_SIZE_GROUPS, SitInspectorSizeGroups))
#define SIT_INSPECTOR_SIZE_GROUPS_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_SIZE_GROUPS, SitInspectorSizeGroupsClass))
#define SIT_INSPECTOR_IS_SIZE_GROUPS(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_SIZE_GROUPS))
#define SIT_INSPECTOR_IS_SIZE_GROUPS_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_SIZE_GROUPS))
#define SIT_INSPECTOR_SIZE_GROUPS_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_SIZE_GROUPS, SitInspectorSizeGroupsClass))


typedef struct _SitInspectorSizeGroups
{
  SitWidget parent;

  SitWidget *sw;
  SitWidget *groups;
} SitInspectorSizeGroups;

typedef struct _SitInspectorSizeGroupsClass
{
  SitWidgetClass parent;
} SitInspectorSizeGroupsClass;

G_BEGIN_DECLS

GType sit_inspector_size_groups_get_type   (void);
void  sit_inspector_size_groups_set_object (SitInspectorSizeGroups *sl,
                                            GObject                *object);

G_END_DECLS


// vim: set et sw=2 ts=2:
