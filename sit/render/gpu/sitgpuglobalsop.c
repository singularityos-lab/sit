#include "config.h"

#include "sitgpuglobalsopprivate.h"

#include "sitglbufferprivate.h"
#include "sitgpuframeprivate.h"
#include "sitgpuprintprivate.h"
#include "sitroundedrectprivate.h"
#ifdef SIT_RENDERING_VULKAN
#include "sitvulkandeviceprivate.h"
#include "sitvulkanframeprivate.h"
#endif

typedef struct _SitGpuGlobalsOp SitGpuGlobalsOp;

struct _SitGpuGlobalsOp
{
  SitGpuOp op;

  gsize id;
  SitGpuGlobalsInstance instance;
};

static void
sit_gpu_globals_op_finish (SitGpuOp *op)
{
}

static void
sit_gpu_globals_op_print (SitGpuOp    *op,
                          SitGpuFrame *frame,
                          GString     *string,
                          guint        indent)
{
  SitGpuGlobalsOp *globals = (SitGpuGlobalsOp *) op;
  SitGpuGlobalsInstance *instance = &globals->instance;

  sit_gpu_print_op (string, indent, "globals");
  g_string_append_printf (string, "scale %g %g ", instance->scale[0], instance->scale[1]);
  g_string_append (string, "clip ");
  sit_gpu_print_rounded_rect (string, instance->clip);
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_globals_op_vk_command (SitGpuOp              *op,
                               SitGpuFrame           *frame,
                               SitVulkanCommandState *state)
{
  SitGpuGlobalsOp *self = (SitGpuGlobalsOp *) op;

  vkCmdPushConstants (state->vk_command_buffer,
                      sit_vulkan_device_get_default_vk_pipeline_layout (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame))),
                      VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                      0,
                      sizeof (self->instance),
                      &self->instance);

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_globals_op_gl_command (SitGpuOp          *op,
                               SitGpuFrame       *frame,
                               SitGLCommandState *state)
{
  SitGpuGlobalsOp *self = (SitGpuGlobalsOp *) op;
  gsize globals_size;

  globals_size = sit_gpu_device_get_globals_aligned_size (sit_gpu_frame_get_device (frame));

  sit_gl_buffer_bind_range (SIT_GL_BUFFER (state->globals),
                            0,
                            self->id * globals_size,
                            sizeof (SitGpuGlobalsInstance));

  return op->next;
}

static const SitGpuOpClass SIT_GPU_GLOBALS_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuGlobalsOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_globals_op_finish,
  sit_gpu_globals_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_globals_op_vk_command,
#endif
  sit_gpu_globals_op_gl_command
};

void
sit_gpu_globals_op (SitGpuFrame             *frame,
                    const graphene_vec2_t   *scale,
                    const graphene_matrix_t *mvp,
                    const SitRoundedRect    *clip)
{
  SitGpuGlobalsOp *self;

  self = (SitGpuGlobalsOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_GLOBALS_OP_CLASS);

  graphene_matrix_to_float (mvp, self->instance.mvp);
  sit_rounded_rect_to_float (clip, graphene_point_zero (), self->instance.clip);
  graphene_vec2_to_float (scale, self->instance.scale);
  self->id = sit_gpu_frame_add_globals (frame, &self->instance);
}
