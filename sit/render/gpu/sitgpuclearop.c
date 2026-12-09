#include "config.h"

#include "sitgpuclearopprivate.h"

#include "sitgpuframeprivate.h"
#include "sitgpuopprivate.h"
#include "sitgpuprintprivate.h"

#include "sit/display/sitcolorstateprivate.h"

typedef struct _SitGpuClearOp SitGpuClearOp;

struct _SitGpuClearOp
{
  SitGpuOp op;

  cairo_rectangle_int_t rect;
  float color[4];
};

static void
sit_gpu_clear_op_finish (SitGpuOp *op)
{
}

static void
sit_gpu_clear_op_print (SitGpuOp    *op,
                        SitGpuFrame *frame,
                        GString     *string,
                        guint        indent)
{
  SitGpuClearOp *self = (SitGpuClearOp *) op;

  sit_gpu_print_op (string, indent, "clear");
  sit_gpu_print_int_rect (string, &self->rect);
  sit_gpu_print_rgba (string, self->color);
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_clear_op_vk_command (SitGpuOp              *op,
                             SitGpuFrame           *frame,
                             SitVulkanCommandState *state)
{
  SitGpuClearOp *self = (SitGpuClearOp *) op;
  VkClearValue clear_value;

  memcpy (clear_value.color.float32, self->color, sizeof (float) * 4);

  vkCmdClearAttachments (state->vk_command_buffer,
                         1,
                         &(VkClearAttachment) {
                           VK_IMAGE_ASPECT_COLOR_BIT,
                           0,
                           clear_value,
                         },
                         1,
                         &(VkClearRect) {
                           {
                             { self->rect.x, self->rect.y },
                             { self->rect.width, self->rect.height },
                           },
                           0,
                           1
                         });

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_clear_op_gl_command (SitGpuOp          *op,
                             SitGpuFrame       *frame,
                             SitGLCommandState *state)
{
  SitGpuClearOp *self = (SitGpuClearOp *) op;
  int scissor[4];

  glGetIntegerv (GL_SCISSOR_BOX, scissor);

  if (state->flip_y)
    glScissor (self->rect.x, state->flip_y - self->rect.y - self->rect.height, self->rect.width, self->rect.height);
  else
    glScissor (self->rect.x, self->rect.y, self->rect.width, self->rect.height);

  glClearColor (self->color[0], self->color[1], self->color[2], self->color[3]);
  glClear (GL_COLOR_BUFFER_BIT);

  glScissor (scissor[0], scissor[1], scissor[2], scissor[3]);

  return op->next;
}

static const SitGpuOpClass SIT_GPU_CLEAR_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuClearOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_clear_op_finish,
  sit_gpu_clear_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_clear_op_vk_command,
#endif
  sit_gpu_clear_op_gl_command
};

void
sit_gpu_clear_op (SitGpuFrame                 *frame,
                  const cairo_rectangle_int_t *rect,
                  const float                  color[4])
{
  SitGpuClearOp *self;

  self = (SitGpuClearOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_CLEAR_OP_CLASS);

  self->rect = *rect;
  memcpy (self->color, color, sizeof (float) * 4);
}
