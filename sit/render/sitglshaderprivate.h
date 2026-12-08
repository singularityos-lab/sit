#pragma once

#include <sit/render/sitglshader.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

G_BEGIN_DECLS

typedef struct {
  char *name;
  SitGLUniformType type;
  gsize offset;
} SitGLUniform;

const SitGLUniform *sit_gl_shader_get_uniforms (SitGLShader *shader,
                                                int         *n_uniforms);

G_END_DECLS

G_GNUC_END_IGNORE_DEPRECATIONS

