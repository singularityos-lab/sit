#pragma once

#include "sitgpudeviceprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_GL_DEVICE (sit_gl_device_get_type ())

G_DECLARE_FINAL_TYPE (SitGLDevice, sit_gl_device, SIT, GL_DEVICE, SitGpuDevice)

SitGpuDevice *          sit_gl_device_get_for_display                   (SitDisplay             *display,
                                                                         GError                **error);

void                    sit_gl_device_use_program                       (SitGLDevice            *self,
                                                                         const SitGpuShaderOpClass *op_class,
                                                                         SitGpuShaderFlags       flags,
                                                                         SitGpuColorStates       color_states,
                                                                         guint32                 variation);

GLuint                  sit_gl_device_get_sampler_id                    (SitGLDevice            *self,
                                                                         SitGpuSampler           sampler);

void                    sit_gl_device_find_gl_format                    (SitGLDevice            *self,
                                                                         SitMemoryFormat         format,
                                                                         SitGpuImageFlags        required_flags,
                                                                         SitMemoryFormat        *out_format,
                                                                         SitGpuImageFlags       *out_flags,
                                                                         GLint                  *out_gl_internal_format,
                                                                         GLint                  *out_gl_internal_srgb_format,
                                                                         GLenum                 *out_gl_format,
                                                                         GLenum                 *out_gl_type,
                                                                         SitSwizzle             *out_swizzle);

G_END_DECLS
