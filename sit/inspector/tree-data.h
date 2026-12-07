/*
 * Copyright (c) 2014, 2020 Red Hat, Inc.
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

#define SIT_TYPE_INSPECTOR_TREE_DATA    (sit_inspector_tree_data_get_type ())
#define SIT_INSPECTOR_TREE_DATA(obj)    (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_TREE_DATA, SitInspectorTreeData))
#define SIT_INSPECTOR_IS_TREE_DATA(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_TREE_DATA))

typedef struct _SitInspectorTreeData SitInspectorTreeData;

G_BEGIN_DECLS

GType      sit_inspector_tree_data_get_type   (void) G_GNUC_CONST;
void       sit_inspector_tree_data_set_object (SitInspectorTreeData *sl,
                                               GObject              *object);

G_END_DECLS


// vim: set et sw=2 ts=2:
