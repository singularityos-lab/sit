/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2013 Jan Arne Petersen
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

#if !defined (__SITWAYLAND_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/wayland/sitwayland.h> can be included directly."
#endif

#include <sit/display.h>

#include <wayland-client.h>

G_BEGIN_DECLS

#ifdef SIT_COMPILATION
typedef struct _SitWaylandSurface SitWaylandSurface;
#else
typedef SitSurface SitWaylandSurface;
#endif

#define SIT_TYPE_WAYLAND_SURFACE              (sit_wayland_surface_get_type())
#define SIT_WAYLAND_SURFACE(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_SURFACE, SitWaylandSurface))
#define SIT_IS_WAYLAND_SURFACE(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_SURFACE))

SIT_AVAILABLE_IN_ALL
GType                    sit_wayland_surface_get_type             (void);

SIT_AVAILABLE_IN_ALL
struct wl_surface       *sit_wayland_surface_get_wl_surface       (SitSurface *surface);

SIT_AVAILABLE_IN_4_18
void                     sit_wayland_surface_force_next_commit    (SitSurface *surface);

G_END_DECLS

