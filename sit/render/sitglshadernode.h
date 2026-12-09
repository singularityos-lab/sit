/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

#include <sit/render/sitrendertypes.h>

#include <sit/render/sitglshader.h>

G_BEGIN_DECLS

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _SitGLShaderNode                 SitGLShaderNode SIT_DEPRECATED_TYPE_IN_4_16_FOR(SitGLArea);

#define SIT_TYPE_GL_SHADER_NODE (sit_gl_shader_node_get_type())

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GType                   sit_gl_shader_node_get_type             (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitRenderNode *         sit_gl_shader_node_new                  (SitGLShader              *shader,
                                                                 const graphene_rect_t    *bounds,
                                                                 GBytes                   *args,
                                                                 SitRenderNode           **children,
                                                                 guint                     n_children);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
guint                   sit_gl_shader_node_get_n_children       (const SitRenderNode      *node) G_GNUC_PURE;
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitRenderNode *         sit_gl_shader_node_get_child            (const SitRenderNode      *node,
                                                                 guint                     idx) G_GNUC_PURE;
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes *                sit_gl_shader_node_get_args             (const SitRenderNode      *node) G_GNUC_PURE;
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitGLShader *           sit_gl_shader_node_get_shader           (const SitRenderNode      *node) G_GNUC_PURE;

G_GNUC_END_IGNORE_DEPRECATIONS


G_END_DECLS

