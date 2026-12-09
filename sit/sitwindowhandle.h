/*
 * Copyright (c) 2020 Alexander Mikhaylenko <alexm@gnome.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_WINDOW_HANDLE (sit_window_handle_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitWindowHandle, sit_window_handle, SIT, WINDOW_HANDLE, SitWidget)

SIT_AVAILABLE_IN_ALL
SitWidget * sit_window_handle_new       (void);

SIT_AVAILABLE_IN_ALL
SitWidget * sit_window_handle_get_child (SitWindowHandle *self);

SIT_AVAILABLE_IN_ALL
void        sit_window_handle_set_child (SitWindowHandle *self,
                                         SitWidget       *child);

G_END_DECLS
