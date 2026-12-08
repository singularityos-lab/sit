/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2015 Red Hat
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
 * Author: Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

#include "config.h"

#include "sitwaylandseat.h"
#include "sit/display/sitseatprivate.h"
#include "sitdisplay-wayland.h"

#define SIT_WAYLAND_SEAT_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_WAYLAND_SEAT, SitWaylandSeatClass))
#define SIT_IS_WAYLAND_SEAT_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_WAYLAND_SEAT))
#define SIT_WAYLAND_SEAT_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_WAYLAND_SEAT, SitWaylandSeatClass))

struct _SitWaylandSeatClass
{
  SitSeatClass parent_class;
};

void sit_wayland_seat_clear_touchpoints (SitWaylandSeat *seat,
                                         SitSurface     *surface);

uint32_t _sit_wayland_seat_get_implicit_grab_serial (SitSeat          *seat,
                                                     SitDevice        *event,
                                                     SitEventSequence *sequence);
uint32_t _sit_wayland_seat_get_last_implicit_grab_serial (SitWaylandSeat     *seat,
                                                          SitEventSequence **sequence);
void sit_wayland_seat_set_global_cursor (SitSeat   *seat,
                                         SitCursor *cursor);
void sit_wayland_seat_set_drag (SitSeat        *seat,
                                SitDragOperation *drag);

void       sit_wayland_display_create_seat    (SitWaylandDisplay     *display,
                                               uint32_t               id,
                                               struct wl_seat        *seat);
void       sit_wayland_display_remove_seat    (SitWaylandDisplay     *display,
                                               uint32_t               id);

