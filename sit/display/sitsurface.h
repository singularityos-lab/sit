/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitevents.h>
#include <sit/display/sitframeclock.h>
#include <sit/display/sitmonitor.h>
#include <sit/display/sitpopuplayout.h>

G_BEGIN_DECLS

typedef struct _SitSurfaceClass SitSurfaceClass;

#define SIT_TYPE_SURFACE              (sit_surface_get_type ())
#define SIT_SURFACE(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_SURFACE, SitSurface))
#define SIT_SURFACE_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SURFACE, SitSurfaceClass))
#define SIT_IS_SURFACE(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_SURFACE))
#define SIT_IS_SURFACE_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SURFACE))
#define SIT_SURFACE_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SURFACE, SitSurfaceClass))


SIT_AVAILABLE_IN_ALL
GType         sit_surface_get_type              (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitSurface *   sit_surface_new_toplevel         (SitDisplay    *display);
SIT_AVAILABLE_IN_ALL
SitSurface *   sit_surface_new_popup            (SitSurface    *parent,
                                                 gboolean       autohide);

SIT_AVAILABLE_IN_ALL
void          sit_surface_destroy               (SitSurface     *surface);
SIT_AVAILABLE_IN_ALL
gboolean      sit_surface_is_destroyed          (SitSurface     *surface);

SIT_AVAILABLE_IN_ALL
SitDisplay *  sit_surface_get_display           (SitSurface     *surface);
SIT_AVAILABLE_IN_ALL
void          sit_surface_hide                  (SitSurface     *surface);

SIT_AVAILABLE_IN_ALL
void          sit_surface_set_input_region      (SitSurface     *surface,
                                                 cairo_region_t *region);

SIT_AVAILABLE_IN_ALL
gboolean      sit_surface_get_mapped   (SitSurface *surface);

SIT_AVAILABLE_IN_ALL
void          sit_surface_set_cursor     (SitSurface      *surface,
                                          SitCursor       *cursor);
SIT_AVAILABLE_IN_ALL
SitCursor    *sit_surface_get_cursor      (SitSurface       *surface);
SIT_AVAILABLE_IN_ALL
void          sit_surface_set_device_cursor (SitSurface   *surface,
                                             SitDevice     *device,
                                             SitCursor     *cursor);
SIT_AVAILABLE_IN_ALL
SitCursor    *sit_surface_get_device_cursor (SitSurface     *surface,
                                             SitDevice     *device);
SIT_AVAILABLE_IN_ALL
int           sit_surface_get_width       (SitSurface       *surface);
SIT_AVAILABLE_IN_ALL
int           sit_surface_get_height      (SitSurface       *surface);
SIT_AVAILABLE_IN_ALL
gboolean sit_surface_translate_coordinates (SitSurface *from,
                                            SitSurface *to,
                                            double     *x,
                                            double     *y);

SIT_AVAILABLE_IN_ALL
int           sit_surface_get_scale_factor  (SitSurface     *surface);

SIT_AVAILABLE_IN_4_12
double        sit_surface_get_scale         (SitSurface     *surface);

SIT_AVAILABLE_IN_ALL
gboolean      sit_surface_get_device_position (SitSurface      *surface,
                                               SitDevice       *device,
                                               double          *x,
                                               double          *y,
                                               SitModifierType *mask);

SIT_DEPRECATED_IN_4_12
cairo_surface_t *
              sit_surface_create_similar_surface (SitSurface *surface,
                                                  cairo_content_t  content,
                                                  int              width,
                                                  int              height);

SIT_AVAILABLE_IN_ALL
void          sit_surface_beep            (SitSurface       *surface);

SIT_AVAILABLE_IN_ALL
void       sit_surface_queue_render       (SitSurface       *surface);

SIT_AVAILABLE_IN_ALL
void       sit_surface_request_layout     (SitSurface       *surface);

SIT_AVAILABLE_IN_ALL
SitFrameClock* sit_surface_get_frame_clock      (SitSurface     *surface);

SIT_DEPRECATED_IN_4_16
void       sit_surface_set_opaque_region        (SitSurface      *surface,
                                                 cairo_region_t *region);

SIT_DEPRECATED_IN_4_18
SitCairoContext *sit_surface_create_cairo_context(SitSurface    *surface);
SIT_AVAILABLE_IN_ALL
SitGLContext * sit_surface_create_gl_context    (SitSurface     *surface,
                                                 GError        **error);
SIT_DEPRECATED_IN_4_14
SitVulkanContext *
               sit_surface_create_vulkan_context(SitSurface     *surface,
                                                 GError        **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (SitSurface, g_object_unref)

G_END_DECLS

