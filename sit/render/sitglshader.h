/* SIT - The SIT Scene Kit
 *
 * Copyright 2020  Red Hat Inc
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

#include <stdarg.h>

#include <sit/render/sitrendertypes.h>
#include <sit/render/sitrenderenums.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

G_BEGIN_DECLS

#define SIT_TYPE_SHADER_ARGS_BUILDER    (sit_shader_args_builder_get_type ())

/**
 * SitShaderArgsBuilder:
 *
 * Builds the uniforms data for a `SitGLShader`.
 *
 * Deprecated: 4.16
 */
typedef struct _SitGLShader SitGLShader SIT_DEPRECATED_TYPE_IN_4_16_FOR(SitGLArea);
typedef struct _SitShaderArgsBuilder SitShaderArgsBuilder SIT_DEPRECATED_TYPE_IN_4_16_FOR(SitGLArea);

#define SIT_TYPE_GL_SHADER (sit_gl_shader_get_type ())

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
G_DECLARE_FINAL_TYPE (SitGLShader, sit_gl_shader, SIT, GL_SHADER, GObject)

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitGLShader *    sit_gl_shader_new_from_bytes          (GBytes           *sourcecode);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitGLShader *    sit_gl_shader_new_from_resource       (const char       *resource_path);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
gboolean         sit_gl_shader_compile                 (SitGLShader      *shader,
                                                        SitRenderer      *renderer,
                                                        GError          **error);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes *         sit_gl_shader_get_source              (SitGLShader      *shader);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
const char *     sit_gl_shader_get_resource            (SitGLShader      *shader);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
int              sit_gl_shader_get_n_textures          (SitGLShader      *shader);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
int              sit_gl_shader_get_n_uniforms          (SitGLShader      *shader);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
const char *     sit_gl_shader_get_uniform_name        (SitGLShader      *shader,
                                                        int               idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
int              sit_gl_shader_find_uniform_by_name    (SitGLShader      *shader,
                                                        const char       *name);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitGLUniformType sit_gl_shader_get_uniform_type        (SitGLShader      *shader,
                                                        int               idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
int              sit_gl_shader_get_uniform_offset      (SitGLShader      *shader,
                                                        int               idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
gsize            sit_gl_shader_get_args_size           (SitGLShader      *shader);


/* Helpers for managing shader args */

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes * sit_gl_shader_format_args_va (SitGLShader     *shader,
                                       va_list          uniforms);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes * sit_gl_shader_format_args    (SitGLShader     *shader,
                                       ...) G_GNUC_NULL_TERMINATED;

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
float    sit_gl_shader_get_arg_float (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
gint32   sit_gl_shader_get_arg_int   (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
guint32  sit_gl_shader_get_arg_uint  (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
gboolean sit_gl_shader_get_arg_bool  (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void     sit_gl_shader_get_arg_vec2  (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx,
                                      graphene_vec2_t *out_value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void     sit_gl_shader_get_arg_vec3  (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx,
                                      graphene_vec3_t *out_value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void     sit_gl_shader_get_arg_vec4  (SitGLShader     *shader,
                                      GBytes          *args,
                                      int              idx,
                                      graphene_vec4_t *out_value);

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GType   sit_shader_args_builder_get_type  (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitShaderArgsBuilder *sit_shader_args_builder_new           (SitGLShader *shader,
                                                             GBytes      *initial_values);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes *               sit_shader_args_builder_to_args      (SitShaderArgsBuilder *builder);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
GBytes *               sit_shader_args_builder_free_to_args (SitShaderArgsBuilder *builder);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
SitShaderArgsBuilder  *sit_shader_args_builder_ref          (SitShaderArgsBuilder *builder);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void                   sit_shader_args_builder_unref        (SitShaderArgsBuilder *builder);

SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_float (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           float                  value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_int   (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           gint32                 value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_uint  (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           guint32                value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_bool  (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           gboolean               value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_vec2  (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           const graphene_vec2_t *value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_vec3  (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           const graphene_vec3_t *value);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void    sit_shader_args_builder_set_vec4  (SitShaderArgsBuilder *builder,
                                           int                    idx,
                                           const graphene_vec4_t *value);


G_END_DECLS

G_GNUC_END_IGNORE_DEPRECATIONS
