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
typedef struct _SitWaylandToplevel SitWaylandToplevel;
#else
typedef SitToplevel SitWaylandToplevel;
#endif

#define SIT_TYPE_WAYLAND_TOPLEVEL             (sit_wayland_toplevel_get_type())
#define SIT_WAYLAND_TOPLEVEL(object)          (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_TOPLEVEL, SitWaylandToplevel))
#define SIT_IS_WAYLAND_TOPLEVEL(object)       (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_TOPLEVEL))

SIT_AVAILABLE_IN_ALL
GType                    sit_wayland_toplevel_get_type            (void);


typedef void (*SitWaylandToplevelExported) (SitToplevel *toplevel,
                                            const char  *handle,
                                            gpointer     user_data);

SIT_AVAILABLE_IN_ALL
gboolean                 sit_wayland_toplevel_export_handle (SitToplevel              *toplevel,
                                                             SitWaylandToplevelExported callback,
                                                             gpointer                 user_data,
                                                             GDestroyNotify           destroy_func);

SIT_DEPRECATED_IN_4_12_FOR(sit_wayland_toplevel_drop_exported_handle)
void                     sit_wayland_toplevel_unexport_handle (SitToplevel *toplevel);

SIT_AVAILABLE_IN_4_12
void                     sit_wayland_toplevel_drop_exported_handle (SitToplevel *toplevel,
                                                                    const char  *handle);

SIT_AVAILABLE_IN_ALL
gboolean                 sit_wayland_toplevel_set_transient_for_exported (SitToplevel *toplevel,
                                                                         const char   *parent_handle_str);

SIT_AVAILABLE_IN_ALL
void                     sit_wayland_toplevel_set_application_id (SitToplevel *toplevel,
                                                                  const char  *application_id);

G_END_DECLS
