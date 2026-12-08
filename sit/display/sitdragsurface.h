/*
 * Copyright © 2020 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined(__SIT_DISPLAY_H_INSIDE__) && !defined(SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitsurface.h>

G_BEGIN_DECLS

#define SIT_TYPE_DRAG_SURFACE (sit_drag_surface_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitDragSurface, sit_drag_surface, SIT, DRAG_SURFACE, GObject)

SIT_AVAILABLE_IN_ALL
gboolean sit_drag_surface_present (SitDragSurface *drag_surface,
                                   int             width,
                                   int             height);

G_END_DECLS

