#pragma once

#include "sitgpuimageprivate.h"

#include "sitgldeviceprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_GL_IMAGE (sit_gl_image_get_type ())

G_DECLARE_FINAL_TYPE (SitGLImage, sit_gl_image, SIT, GL_IMAGE, SitGpuImage)

SitGpuImage *           sit_gl_image_new_backbuffer                     (SitGLDevice            *device,
                                                                         SitGLContext           *context,
                                                                         SitMemoryFormat         format,
                                                                         gboolean                is_srgb,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_gl_image_new                                (SitGLDevice            *device,
                                                                         SitMemoryFormat         format,
                                                                         gboolean                try_srgb,
                                                                         SitGpuImageFlags        required_flags,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_gl_image_new_for_texture                    (SitGLDevice            *device,
                                                                         SitTexture             *owner,
                                                                         gsize                   n_textures,
                                                                         GLuint                 *tex_id,
                                                                         GLuint                 *mem_id,
                                                                         GLuint                  semaphore_id,
                                                                         gboolean                take_ownership,
                                                                         SitGpuImageFlags        extra_flags,
                                                                         SitGpuConversion        conv);
                                                                         

void                    sit_gl_image_bind_textures                      (SitGLImage             *self,
                                                                         GLenum                  target);
void                    sit_gl_image_bind_framebuffer                   (SitGLImage             *self);
void                    sit_gl_image_bind_framebuffer_target            (SitGLImage             *self,
                                                                         GLenum                  target);

gboolean                sit_gl_image_is_flipped                         (SitGLImage             *self);
GLint                   sit_gl_image_get_gl_internal_format             (SitGLImage             *self,
                                                                         gsize                   nth);
GLenum                  sit_gl_image_get_gl_format                      (SitGLImage             *self,
                                                                         gsize                   nth);
GLenum                  sit_gl_image_get_gl_type                        (SitGLImage             *self,
                                                                         gsize                   nth);

GLuint                  sit_gl_image_get_texture_id                     (SitGLImage             *self,
                                                                         gsize                   nth);
void                    sit_gl_image_steal_texture_ownership            (SitGLImage             *self);

G_END_DECLS
