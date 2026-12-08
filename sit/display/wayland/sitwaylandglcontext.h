/* SIT - The GIMP Drawing Kit
 *
 * sitglcontext-wayland.c: Wayland specific OpenGL wrappers
 *
 * Copyright © 2014  Emmanuele Bassi
 * Copyright © 2014  Red Hat, Inc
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

#if !defined (__SITWAYLAND_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/wayland/sitwayland.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_WAYLAND_GL_CONTEXT		(sit_wayland_gl_context_get_type ())
#define SIT_WAYLAND_GL_CONTEXT(obj)		(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_WAYLAND_GL_CONTEXT, SitWaylandGLContext))
#define SIT_WAYLAND_IS_GL_CONTEXT(obj)	(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_WAYLAND_GL_CONTEXT))

typedef struct _SitWaylandGLContext		SitWaylandGLContext;
typedef struct _SitWaylandGLContextClass	SitWaylandGLContextClass;

SIT_AVAILABLE_IN_ALL
GType sit_wayland_gl_context_get_type (void) G_GNUC_CONST;

G_END_DECLS

