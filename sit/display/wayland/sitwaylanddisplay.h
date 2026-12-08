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
typedef struct _SitWaylandDisplay SitWaylandDisplay;
#else
typedef SitDisplay SitWaylandDisplay;
#endif
typedef struct _SitWaylandDisplayClass SitWaylandDisplayClass;

#define SIT_TYPE_WAYLAND_DISPLAY              (sit_wayland_display_get_type())
#define SIT_WAYLAND_DISPLAY(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_DISPLAY, SitWaylandDisplay))
#define SIT_WAYLAND_DISPLAY_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WAYLAND_DISPLAY, SitWaylandDisplayClass))
#define SIT_IS_WAYLAND_DISPLAY(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_DISPLAY))
#define SIT_IS_WAYLAND_DISPLAY_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WAYLAND_DISPLAY))
#define SIT_WAYLAND_DISPLAY_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WAYLAND_DISPLAY, SitWaylandDisplayClass))

SIT_AVAILABLE_IN_ALL
GType                   sit_wayland_display_get_type            (void);

SIT_AVAILABLE_IN_ALL
struct wl_display      *sit_wayland_display_get_wl_display      (SitDisplay *display);
SIT_AVAILABLE_IN_ALL
struct wl_compositor   *sit_wayland_display_get_wl_compositor   (SitDisplay *display);
SIT_DEPRECATED_IN_4_16
void                    sit_wayland_display_set_cursor_theme    (SitDisplay  *display,
                                                                 const char *name,
                                                                 int          size);
SIT_DEPRECATED_IN_4_10
const char *            sit_wayland_display_get_startup_notification_id (SitDisplay *display);
SIT_DEPRECATED_IN_4_10_FOR(sit_toplevel_set_startup_id)
void                    sit_wayland_display_set_startup_notification_id (SitDisplay *display,
                                                                         const char *startup_id);

SIT_AVAILABLE_IN_ALL
gboolean                sit_wayland_display_query_registry      (SitDisplay  *display,
                                                                 const char *global);

SIT_AVAILABLE_IN_4_4
gpointer                sit_wayland_display_get_egl_display     (SitDisplay  *display);

G_END_DECLS

