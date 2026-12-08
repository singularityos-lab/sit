#pragma once

#include <sit/display.h>

#include "sitgputypesprivate.h"

G_BEGIN_DECLS

typedef enum
{
  SIT_GPU_STAGE_UPLOAD,
  SIT_GPU_STAGE_PASS,
  SIT_GPU_STAGE_COMMAND,
  SIT_GPU_STAGE_SHADER,
  /* magic ones */
  SIT_GPU_STAGE_BEGIN_PASS,
  SIT_GPU_STAGE_END_PASS
} SitGpuStage;

typedef struct _SitGLCommandState SitGLCommandState;
typedef struct _SitVulkanCommandState SitVulkanCommandState;

struct _SitGLCommandState
{
  gsize flip_y;
  struct {
    const SitGpuOpClass *op_class;
    SitGpuShaderFlags flags;
    SitGpuColorStates color_states;
    guint32 variation;
  } current_program;
  SitGpuBuffer *globals;
  SitGpuImage *current_images[2];
  SitGpuSampler current_samplers[2];
};

#ifdef SIT_RENDERING_VULKAN
struct _SitVulkanCommandState
{
  VkRenderPass vk_render_pass;
  VkFormat vk_format;
  VkCommandBuffer vk_command_buffer;
  SitGpuBlend blend;

  SitVulkanSemaphores *semaphores;
  SitGpuImage *current_images[2];
  SitGpuSampler current_samplers[2];
};
#endif

struct _SitGpuOp
{
  const SitGpuOpClass *op_class;

  gsize node_id; /* debug info maintained by frame, usually 0 */
  SitGpuOp *next;
};

struct _SitGpuOpClass
{
  gsize                 size;
  SitGpuStage           stage;

  void                  (* finish)                                      (SitGpuOp               *op);

  void                  (* print)                                       (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         GString                *string,
                                                                         guint                   indent);

#ifdef SIT_RENDERING_VULKAN
  SitGpuOp *            (* vk_command)                                  (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitVulkanCommandState  *state);
#endif
  SitGpuOp *            (* gl_command)                                  (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitGLCommandState      *state);
};

/* ensures alignment of ops to multiples of 16 bytes - and that makes graphene happy */
#define SIT_GPU_OP_SIZE(struct_name) ((sizeof(struct_name) + 15) & ~15)

void                    sit_gpu_op_finish                               (SitGpuOp               *op);

void                    sit_gpu_op_print                                (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         GString                *string,
                                                                         guint                   indent);

#ifdef SIT_RENDERING_VULKAN
SitGpuOp *              sit_gpu_op_vk_command                           (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitVulkanCommandState  *state);
#endif
SitGpuOp *              sit_gpu_op_gl_command                           (SitGpuOp               *op,
                                                                         SitGpuFrame            *frame,
                                                                         SitGLCommandState      *state);

G_END_DECLS

