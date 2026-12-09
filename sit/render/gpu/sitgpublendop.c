#include "config.h"

#include "sitgpublendopprivate.h"

#include "sitgpuframeprivate.h"
#include "sitgpuopprivate.h"
#include "sitgpuprintprivate.h"

typedef struct _SitGpuBlendOp SitGpuBlendOp;

struct _SitGpuBlendOp
{
  SitGpuOp op;

  SitGpuBlend blend;
};

static void
sit_gpu_blend_op_finish (SitGpuOp *op)
{
}

static void
sit_gpu_blend_op_print (SitGpuOp    *op,
                        SitGpuFrame *frame,
                        GString     *string,
                        guint        indent)
{
  SitGpuBlendOp *self = (SitGpuBlendOp *) op;

  sit_gpu_print_op (string, indent, "blend");
  switch (self->blend)
    {
      case SIT_GPU_BLEND_NONE:
        sit_gpu_print_string (string, "none");
        break;
      case SIT_GPU_BLEND_OVER:
        sit_gpu_print_string (string, "over");
        break;
      case SIT_GPU_BLEND_ADD:
        sit_gpu_print_string (string, "add");
        break;
      case SIT_GPU_BLEND_CLEAR:
        sit_gpu_print_string (string, "clear");
        break;
      case SIT_GPU_BLEND_MASK_ONE:
        sit_gpu_print_string (string, "mask-one");
        break;
      case SIT_GPU_BLEND_MASK_ALPHA:
        sit_gpu_print_string (string, "mask-alpha");
        break;
      case SIT_GPU_BLEND_MASK_INV_ALPHA:
        sit_gpu_print_string (string, "mask-inv-alpha");
        break;
      default:
        g_assert_not_reached ();
        break;
    }
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_blend_op_vk_command (SitGpuOp              *op,
                             SitGpuFrame           *frame,
                             SitVulkanCommandState *state)
{
  SitGpuBlendOp *self = (SitGpuBlendOp *) op;

  state->blend = self->blend;

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_blend_op_gl_command (SitGpuOp          *op,
                             SitGpuFrame       *frame,
                             SitGLCommandState *state)
{
  SitGpuBlendOp *self = (SitGpuBlendOp *) op;

  switch (self->blend)
    {
      case SIT_GPU_BLEND_NONE:
        glDisable (GL_BLEND);
        break;

      case SIT_GPU_BLEND_OVER:
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        break;

      case SIT_GPU_BLEND_ADD:
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE, GL_ONE);
        break;

      case SIT_GPU_BLEND_CLEAR:
        glEnable (GL_BLEND);
        glBlendFunc (GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
        break;

      case SIT_GPU_BLEND_MASK_ONE:
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE, GL_SRC1_ALPHA);
        break;
      
      case SIT_GPU_BLEND_MASK_ALPHA:
        glEnable (GL_BLEND);
        glBlendFunc (GL_DST_ALPHA, GL_SRC1_ALPHA);
        break;
      
      case SIT_GPU_BLEND_MASK_INV_ALPHA:
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE_MINUS_DST_ALPHA, GL_SRC1_ALPHA);
        break;
      
      default:
        g_assert_not_reached ();
        break;
    }

  return op->next;
}

static const SitGpuOpClass SIT_GPU_BLEND_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuBlendOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_blend_op_finish,
  sit_gpu_blend_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_blend_op_vk_command,
#endif
  sit_gpu_blend_op_gl_command
};

void
sit_gpu_blend_op (SitGpuFrame *frame,
                  SitGpuBlend  blend)
{
  SitGpuBlendOp *self;

  self = (SitGpuBlendOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_BLEND_OP_CLASS);

  self->blend = blend;
}
