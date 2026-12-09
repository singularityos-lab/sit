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
typedef struct _SitWaylandDevice SitWaylandDevice;
#else
typedef SitDevice SitWaylandDevice;
#endif

typedef struct _SitWaylandDeviceClass SitWaylandDeviceClass;

#define SIT_TYPE_WAYLAND_DEVICE         (sit_wayland_device_get_type ())
#define SIT_WAYLAND_DEVICE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_WAYLAND_DEVICE, SitWaylandDevice))
#define SIT_WAYLAND_DEVICE_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_WAYLAND_DEVICE, SitWaylandDeviceClass))
#define SIT_IS_WAYLAND_DEVICE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_WAYLAND_DEVICE))
#define SIT_IS_WAYLAND_DEVICE_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_WAYLAND_DEVICE))
#define SIT_WAYLAND_DEVICE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_WAYLAND_DEVICE, SitWaylandDeviceClass))

SIT_AVAILABLE_IN_ALL
GType                sit_wayland_device_get_type            (void);

SIT_AVAILABLE_IN_ALL
struct wl_seat      *sit_wayland_device_get_wl_seat         (SitDevice *device);
SIT_AVAILABLE_IN_ALL
struct wl_pointer   *sit_wayland_device_get_wl_pointer      (SitDevice *device);
SIT_AVAILABLE_IN_ALL
struct wl_keyboard  *sit_wayland_device_get_wl_keyboard     (SitDevice *device);
SIT_AVAILABLE_IN_4_4
struct xkb_keymap   *sit_wayland_device_get_xkb_keymap      (SitDevice *device);

SIT_AVAILABLE_IN_ALL
const char          *sit_wayland_device_get_node_path       (SitDevice *device);

G_END_DECLS

