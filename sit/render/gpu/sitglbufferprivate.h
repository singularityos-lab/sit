#pragma once

#include "sitgpubufferprivate.h"

#include "sitgldeviceprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_GL_BUFFER (sit_gl_buffer_get_type ())
#define SIT_TYPE_GL_MAPPED_BUFFER (sit_gl_mapped_buffer_get_type ())
#define SIT_TYPE_GL_COPIED_BUFFER (sit_gl_copied_buffer_get_type ())

G_DECLARE_FINAL_TYPE (SitGLBuffer, sit_gl_buffer, SIT, GL_BUFFER, SitGpuBuffer)
G_DECLARE_FINAL_TYPE (SitGLMappedBuffer, sit_gl_mapped_buffer, SIT, GL_MAPPED_BUFFER, SitGLBuffer)
G_DECLARE_FINAL_TYPE (SitGLCopiedBuffer, sit_gl_copied_buffer, SIT, GL_COPIED_BUFFER, SitGLBuffer)

SitGpuBuffer *          sit_gl_mapped_buffer_new                        (GLenum                  target,
                                                                         gsize                   size);
SitGpuBuffer *          sit_gl_copied_buffer_new                        (GLenum                  target,
                                                                         gsize                   size);

void                    sit_gl_buffer_bind                              (SitGLBuffer            *self);
void                    sit_gl_buffer_bind_range                        (SitGLBuffer            *self,
                                                                         GLuint                  index,
                                                                         GLintptr                offset,
                                                                         GLsizeiptr              size);

G_END_DECLS

