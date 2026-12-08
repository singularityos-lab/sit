#include "config.h"

#include "sitgpuopprivate.h"

#include "sitgpuframeprivate.h"

void
sit_gpu_op_finish (SitGpuOp *op)
{
  op->op_class->finish (op);
}

void
sit_gpu_op_print (SitGpuOp    *op,
                  SitGpuFrame *frame,
                  GString     *string,
                  guint        indent)
{
  op->op_class->print (op, frame, string, indent);
}

#ifdef SIT_RENDERING_VULKAN
SitGpuOp *
sit_gpu_op_vk_command (SitGpuOp              *op,
                       SitGpuFrame           *frame,
                       SitVulkanCommandState *state)
{
  return op->op_class->vk_command (op, frame, state);
}
#endif

SitGpuOp *
sit_gpu_op_gl_command (SitGpuOp          *op,
                       SitGpuFrame       *frame,
                       SitGLCommandState *state)
{
  return op->op_class->gl_command (op, frame, state);
}

