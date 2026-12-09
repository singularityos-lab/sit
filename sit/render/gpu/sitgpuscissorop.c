#include "config.h"

#include "sitgpuscissoropprivate.h"

#include "sitgpuframeprivate.h"
#include "sitgpuopprivate.h"
#include "sitgpuprintprivate.h"

typedef struct _SitGpuScissorOp SitGpuScissorOp;

struct _SitGpuScissorOp
{
  SitGpuOp op;

  cairo_rectangle_int_t rect;
};

static void
sit_gpu_scissor_op_finish (SitGpuOp *op)
{
}

static void
sit_gpu_scissor_op_print (SitGpuOp    *op,
                          SitGpuFrame *frame,
                          GString     *string,
                          guint        indent)
{
  SitGpuScissorOp *self = (SitGpuScissorOp *) op;

  sit_gpu_print_op (string, indent, "scissor");
  sit_gpu_print_int_rect (string, &self->rect);
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_scissor_op_vk_command (SitGpuOp              *op,
                               SitGpuFrame           *frame,
                               SitVulkanCommandState *state)
{
  SitGpuScissorOp *self = (SitGpuScissorOp *) op;

  vkCmdSetScissor (state->vk_command_buffer,
                   0,
                   1,
                   &(VkRect2D) {
                     { self->rect.x, self->rect.y },
                     { self->rect.width, self->rect.height },
                   });

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_scissor_op_gl_command (SitGpuOp          *op,
                               SitGpuFrame       *frame,
                               SitGLCommandState *state)
{
  SitGpuScissorOp *self = (SitGpuScissorOp *) op;

  if (state->flip_y)
    glScissor (self->rect.x, state->flip_y - self->rect.y - self->rect.height, self->rect.width, self->rect.height);
  else
    glScissor (self->rect.x, self->rect.y, self->rect.width, self->rect.height);

  return op->next;
}

static const SitGpuOpClass SIT_GPU_SCISSOR_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuScissorOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_scissor_op_finish,
  sit_gpu_scissor_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_scissor_op_vk_command,
#endif
  sit_gpu_scissor_op_gl_command
};

void
sit_gpu_scissor_op (SitGpuFrame                 *frame,
                    const cairo_rectangle_int_t *rect)
{
  SitGpuScissorOp *self;

  self = (SitGpuScissorOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_SCISSOR_OP_CLASS);

  self->rect = *rect;
}
