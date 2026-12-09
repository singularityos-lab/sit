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
#include <sit/display/wayland/sitdisplaywaylandsurface.h>

#include <wayland-client.h>

G_BEGIN_DECLS

#ifdef SIT_COMPILATION
typedef struct _SitWaylandPopup SitWaylandPopup;
#else
typedef SitPopup SitWaylandPopup;
#endif

#define SIT_TYPE_WAYLAND_POPUP                (sit_wayland_popup_get_type())
#define SIT_WAYLAND_POPUP(object)             (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_POPUP, SitWaylandPopup))
#define SIT_IS_WAYLAND_POPUP(object)          (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_POPUP))

SIT_AVAILABLE_IN_ALL
GType                    sit_wayland_popup_get_type               (void);

G_END_DECLS
