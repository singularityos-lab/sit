/*
 * Copyright © 2024 Red Hat, Inc.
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
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <sit/display.h>
#include <sit/render.h>

G_BEGIN_DECLS

#define SIT_TYPE_GL_RENDERER (sit_gl_renderer_get_type())

#define SIT_GL_RENDERER(obj)                    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GL_RENDERER, SitGLRenderer))
#define SIT_IS_GL_RENDERER(obj)                 (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GL_RENDERER))
#define SIT_GL_RENDERER_CLASS(klass)            (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GL_RENDERER, SitGLRendererClass))
#define SIT_IS_GL_RENDERER_CLASS(klass)         (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GL_RENDERER))
#define SIT_GL_RENDERER_GET_CLASS(obj)          (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GL_RENDERER, SitGLRendererClass))

typedef struct _SitGLRenderer      SitGLRenderer;
typedef struct _SitGLRendererClass SitGLRendererClass;

SIT_AVAILABLE_IN_ALL
SitRenderer *sit_gl_renderer_new      (void);

SIT_AVAILABLE_IN_ALL
GType        sit_gl_renderer_get_type (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_18_FOR (sit_gl_renderer_get_type)
GType        sit_ngl_renderer_get_type (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_18_FOR (sit_gl_renderer_new)
SitRenderer *sit_ngl_renderer_new      (void);

G_END_DECLS
