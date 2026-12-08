/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2017 Red Hat, Inc.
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

#include "sit/display/sitclipboard.h"

#include "sitseat-wayland.h"
#include <wayland-client.h>

G_BEGIN_DECLS

#define SIT_TYPE_WAYLAND_PRIMARY    (sit_wayland_primary_get_type ())
#define SIT_WAYLAND_PRIMARY(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_WAYLAND_PRIMARY, SitWaylandPrimary))
#define SIT_IS_WAYLAND_PRIMARY(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_WAYLAND_PRIMARY))

typedef struct _SitWaylandPrimary SitWaylandPrimary;

GType                   sit_wayland_primary_get_type            (void) G_GNUC_CONST;

SitClipboard *          sit_wayland_primary_new                 (SitWaylandSeat         *seat);

G_END_DECLS

