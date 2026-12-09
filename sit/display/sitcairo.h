/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2005 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <pango/pangocairo.h>

G_BEGIN_DECLS

SIT_AVAILABLE_IN_ALL
void       sit_cairo_set_source_rgba    (cairo_t              *cr,
                                         const SitRGBA        *rgba);
SIT_AVAILABLE_IN_ALL
void       sit_cairo_rectangle          (cairo_t              *cr,
                                         const SitRectangle   *rectangle);
SIT_AVAILABLE_IN_ALL
void       sit_cairo_region             (cairo_t              *cr,
                                         const cairo_region_t *region);

SIT_AVAILABLE_IN_ALL
cairo_region_t *
           sit_cairo_region_create_from_surface
                                        (cairo_surface_t      *surface);

SIT_DEPRECATED_IN_4_6_FOR(sit_gl_texture_new)
void       sit_cairo_draw_from_gl (cairo_t              *cr,
                                   SitSurface            *surface,
                                   int                   source,
                                   int                   source_type,
                                   int                   buffer_scale,
                                   int                   x,
                                   int                   y,
                                   int                   width,
                                   int                   height);

G_END_DECLS

