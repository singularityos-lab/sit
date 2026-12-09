#pragma once

#include "sitgpuopprivate.h"

#include "sitgputypesprivate.h"
#include "sitgpucolorstatesprivate.h"
#include "sitcolorprivate.h"

#include <graphene.h>

G_BEGIN_DECLS

struct _SitGpuShaderOp
{
  SitGpuOp parent_op;

  SitGpuImage *images[2];
  SitGpuSampler samplers[2];
  SitGpuShaderFlags flags;
  SitGpuColorStates color_states;
  guint32 variation;
  gsize vertex_offset;
  gsize n_ops;
};

struct _SitGpuShaderOpClass
{
  SitGpuOpClass         parent_class;

  const char *          shader_name;
  gsize                 n_textures;
  gsize                 n_instances;
  gsize                 vertex_size;
#ifdef SIT_RENDERING_VULKAN
  const VkPipelineVertexInputStateCreateInfo *vertex_input_state;
#endif
  void                  (* print_instance)                              (SitGpuShaderOp         *shader,
                                                                         gpointer                instance,
                                                                         GString                *string);
  void                  (* setup_attrib_locations)                      (GLuint                  program);
  void                  (* setup_vao)                                   (gsize                   offset);
};

void                    sit_gpu_shader_op_alloc                         (SitGpuFrame            *frame,
                                                                         const SitGpuShaderOpClass *op_class,
                                                                         SitGpuColorStates       color_states,
                                                                         guint32                 variation,
                                                                         SitGpuShaderClip        clip,
                                                                         SitGpuImage           **images,
                                                                         SitGpuSampler          *samplers,
                                                                         gpointer                out_vertex_data);

void                    sit_gpu_shader_op_finish                        (SitGpuOp               *op);

void                    sit_gpu_shader_op_print                         (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         GString                *string,
                                                                         guint                   indent);
#ifdef SIT_RENDERING_VULKAN
SitGpuOp *              sit_gpu_shader_op_vk_command                    (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitVulkanCommandState  *state);
#endif
SitGpuOp *              sit_gpu_shader_op_gl_command                    (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitGLCommandState      *state);

#define SIT_RGBA_TO_VEC4(_color) (float[4]) { (_color)->red, (_color)->green, (_color)->blue, (_color)->alpha }
#define SIT_RGBA_TO_VEC4_ALPHA(_color, _alpha) (float[4]) { (_color)->red, (_color)->green, (_color)->blue, (_color)->alpha * (_alpha) }
#define SIT_VEC4_TRANSPARENT (float[4]) { 0.0f, 0.0f, 0.0f, 0.0f }

G_END_DECLS
