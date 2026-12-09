/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2023 Red Hat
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
 *
 */

#pragma once

#if !defined(__SIT_DISPLAY_H_INSIDE__) && !defined(SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

typedef struct _SitDragSurfaceSize SitDragSurfaceSize;

#define SIT_TYPE_DRAG_SURFACE_SIZE (sit_drag_surface_size_get_type ())

SIT_AVAILABLE_IN_4_12
GType                   sit_drag_surface_size_get_type  (void);

SIT_AVAILABLE_IN_4_12
void                    sit_drag_surface_size_set_size  (SitDragSurfaceSize *size,
                                                         int                 width,
                                                         int                 height);

G_END_DECLS
