/* SIT - The GIMP Drawing Kit
 *
 * sitglcontext.h: GL context abstraction
 *
 * Copyright © 2014  Emmanuele Bassi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_GL_CONTEXT             (sit_gl_context_get_type ())
#define SIT_GL_CONTEXT(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GL_CONTEXT, SitGLContext))
#define SIT_IS_GL_CONTEXT(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GL_CONTEXT))

#define SIT_GL_ERROR       (sit_gl_error_quark ())

SIT_AVAILABLE_IN_ALL
GQuark sit_gl_error_quark (void);

SIT_AVAILABLE_IN_ALL
GType sit_gl_context_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *            sit_gl_context_get_display              (SitGLContext  *context);
SIT_AVAILABLE_IN_ALL
SitSurface *            sit_gl_context_get_surface               (SitGLContext  *context);
SIT_DEPRECATED_IN_4_4_FOR(sit_gl_context_is_shared)
SitGLContext *          sit_gl_context_get_shared_context       (SitGLContext  *context);
SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_get_version              (SitGLContext  *context,
                                                                 int           *major,
                                                                 int           *minor);
SIT_AVAILABLE_IN_ALL
gboolean                sit_gl_context_is_legacy                (SitGLContext  *context);
SIT_AVAILABLE_IN_4_4
gboolean                sit_gl_context_is_shared                (SitGLContext  *self,
                                                                 SitGLContext  *other);

SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_set_required_version     (SitGLContext  *context,
                                                                 int            major,
                                                                 int            minor);
SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_get_required_version     (SitGLContext  *context,
                                                                 int           *major,
                                                                 int           *minor);
SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_set_debug_enabled        (SitGLContext  *context,
                                                                 gboolean       enabled);
SIT_AVAILABLE_IN_ALL
gboolean                sit_gl_context_get_debug_enabled        (SitGLContext  *context);
SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_set_forward_compatible   (SitGLContext  *context,
                                                                 gboolean       compatible);
SIT_AVAILABLE_IN_ALL
gboolean                sit_gl_context_get_forward_compatible   (SitGLContext  *context);
SIT_AVAILABLE_IN_4_6
void                    sit_gl_context_set_allowed_apis         (SitGLContext  *self,
                                                                 SitGLAPI       apis);
SIT_AVAILABLE_IN_4_6
SitGLAPI                sit_gl_context_get_allowed_apis         (SitGLContext  *self);
SIT_AVAILABLE_IN_4_6
SitGLAPI                sit_gl_context_get_api                  (SitGLContext  *self);
SIT_DEPRECATED_IN_4_6_FOR(sit_gl_context_set_allowed_apis)
void                    sit_gl_context_set_use_es               (SitGLContext  *context,
                                                                 int            use_es);
SIT_AVAILABLE_IN_ALL
gboolean                sit_gl_context_get_use_es               (SitGLContext  *context);

SIT_AVAILABLE_IN_ALL
gboolean                sit_gl_context_realize                  (SitGLContext  *context,
                                                                 GError       **error);

SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_make_current             (SitGLContext  *context);
SIT_AVAILABLE_IN_ALL
SitGLContext *          sit_gl_context_get_current              (void);
SIT_AVAILABLE_IN_ALL
void                    sit_gl_context_clear_current            (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGLContext, g_object_unref)

G_END_DECLS

