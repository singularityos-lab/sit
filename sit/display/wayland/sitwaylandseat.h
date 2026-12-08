/* sitwaylandseat.h: Wayland SitSeat
 *
 * Copyright 2020  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#if !defined (__SITWAYLAND_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/wayland/sitwayland.h> can be included directly."
#endif

#include <sit/display.h>
#include <wayland-client.h>

G_BEGIN_DECLS

#ifdef SIT_COMPILATION
typedef struct _SitWaylandSeat SitWaylandSeat;
#else
typedef SitSeat SitWaylandSeat;
#endif

typedef struct _SitWaylandSeatClass SitWaylandSeatClass;

#define SIT_TYPE_WAYLAND_SEAT         (sit_wayland_seat_get_type ())
#define SIT_WAYLAND_SEAT(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_WAYLAND_SEAT, SitWaylandSeat))
#define SIT_IS_WAYLAND_SEAT(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_WAYLAND_SEAT))

SIT_AVAILABLE_IN_ALL
GType sit_wayland_seat_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
struct wl_seat *        sit_wayland_seat_get_wl_seat    (SitSeat *seat);

G_END_DECLS
