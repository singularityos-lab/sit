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

G_BEGIN_DECLS

#define SIT_TYPE_INSPECTOR_CONTROLLERS sit_inspector_controllers_get_type()

G_DECLARE_FINAL_TYPE (SitInspectorControllers, sit_inspector_controllers, SIT, INSPECTOR_CONTROLLERS, SitWidget)

void            sit_inspector_controllers_set_object            (SitInspectorControllers        *sl,
                                                                 GObject                        *object);

G_END_DECLS


// vim: set et sw=2 ts=2:
