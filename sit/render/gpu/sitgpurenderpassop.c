#include "config.h"

#include "sitgpurenderpassopprivate.h"

#include "sitglimageprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpuframeprivate.h"
#include "sitgpunodeprocessorprivate.h"
#include "sitgpuprintprivate.h"
#include "sitgpushaderopprivate.h"
#include "sitrendernodeprivate.h"
#ifdef SIT_RENDERING_VULKAN
#include "sitvulkanimageprivate.h"
#endif

typedef struct _SitGpuRenderPassOp SitGpuRenderPassOp;

struct _SitGpuRenderPassOp
{
  SitGpuOp op;

  SitGpuImage *target;
  cairo_rectangle_int_t area;
  SitGpuLoadOp load_op;
  float clear_color[4];
  SitRenderPassType pass_type;
};

static void
sit_gpu_render_pass_op_finish (SitGpuOp *op)
{
  SitGpuRenderPassOp *self = (SitGpuRenderPassOp *) op;

  g_object_unref (self->target);
}

static void
sit_gpu_render_pass_op_print (SitGpuOp    *op,
                              SitGpuFrame *frame,
                              GString     *string,
                              guint        indent)
{
  SitGpuRenderPassOp *self = (SitGpuRenderPassOp *) op;

  sit_gpu_print_op (string, indent, "begin-render-pass");
  sit_gpu_print_image (string, self->target);
  sit_gpu_print_int_rect (string, &self->area);
  switch (self->load_op)
    {
      case SIT_GPU_LOAD_OP_LOAD:
        sit_gpu_print_string (string, "load");
        break;
      case SIT_GPU_LOAD_OP_CLEAR:
        sit_gpu_print_rgba (string, self->clear_color);
        break;
      case SIT_GPU_LOAD_OP_DONT_CARE:
        sit_gpu_print_string (string, "dont-care");
        break;
      default:
        g_assert_not_reached ();
        break;
    }
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static VkImageLayout
sit_gpu_render_pass_type_to_vk_image_layout (SitRenderPassType type)
{
  switch (type)
  {
    default:
      g_assert_not_reached ();
    case SIT_RENDER_PASS_PRESENT:
      return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    case SIT_RENDER_PASS_OFFSCREEN:
      return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    case SIT_RENDER_PASS_EXPORT:
      return VK_IMAGE_LAYOUT_GENERAL;
  }
}

static void
sit_gpu_render_pass_op_do_barriers (SitGpuRenderPassOp     *self,
                                    SitVulkanCommandState  *state)
{
  SitGpuShaderOp *shader;
  SitGpuOp *op;

  for (op = ((SitGpuOp *) self)->next;
       op->op_class->stage != SIT_GPU_STAGE_END_PASS;
       op = op->next)
    {
      if (op->op_class->stage != SIT_GPU_STAGE_SHADER)
        continue;

      shader = (SitGpuShaderOp *) op;

      if (shader->images[0])
        sit_vulkan_image_transition (SIT_VULKAN_IMAGE (shader->images[0]),
                                     state->semaphores,
                                     state->vk_command_buffer,
                                     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                     VK_ACCESS_SHADER_READ_BIT);
      if (shader->images[1])
        sit_vulkan_image_transition (SIT_VULKAN_IMAGE (shader->images[1]),
                                     state->semaphores,
                                     state->vk_command_buffer,
                                     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                     VK_ACCESS_SHADER_READ_BIT);
    }
}

static VkAttachmentLoadOp
sit_gpu_load_op_to_vk_load_op (SitGpuLoadOp op)
{
  switch (op)
    {
      case SIT_GPU_LOAD_OP_LOAD:
        return VK_ATTACHMENT_LOAD_OP_LOAD;
      case SIT_GPU_LOAD_OP_CLEAR:
        return VK_ATTACHMENT_LOAD_OP_CLEAR;
      case SIT_GPU_LOAD_OP_DONT_CARE:
        return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
      default:
        g_return_val_if_reached (VK_ATTACHMENT_LOAD_OP_DONT_CARE);
    }
}
static SitGpuOp *
sit_gpu_render_pass_op_vk_command (SitGpuOp              *op,
                                   SitGpuFrame           *frame,
                                   SitVulkanCommandState *state)
{
  SitGpuRenderPassOp *self = (SitGpuRenderPassOp *) op;

  /* nesting frame passes not allowed */
  g_assert (state->vk_render_pass == VK_NULL_HANDLE);

  sit_gpu_render_pass_op_do_barriers (self, state);

  state->vk_format = sit_vulkan_image_get_vk_format (SIT_VULKAN_IMAGE (self->target));
  state->vk_render_pass = sit_vulkan_device_get_vk_render_pass (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)),
                                                                state->vk_format,
                                                                sit_gpu_load_op_to_vk_load_op (self->load_op),
                                                                sit_vulkan_image_get_vk_image_layout (SIT_VULKAN_IMAGE (self->target)),
                                                                sit_gpu_render_pass_type_to_vk_image_layout (self->pass_type));


  vkCmdSetViewport (state->vk_command_buffer,
                    0,
                    1,
                    &(VkViewport) {
                        .x = 0,
                        .y = 0,
                        .width = sit_gpu_image_get_width (self->target),
                        .height = sit_gpu_image_get_height (self->target),
                        .minDepth = 0,
                        .maxDepth = 1
                    });

  vkCmdBeginRenderPass (state->vk_command_buffer,
                        &(VkRenderPassBeginInfo) {
                            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                            .renderPass = state->vk_render_pass,
                            .framebuffer = sit_vulkan_image_get_vk_framebuffer (SIT_VULKAN_IMAGE(self->target),
                                                                                state->vk_render_pass),
                            .renderArea = { 
                                { self->area.x, self->area.y },
                                { self->area.width, self->area.height }
                            },
                            .clearValueCount = self->load_op == SIT_GPU_LOAD_OP_CLEAR ? 1 : 0,
                            .pClearValues = self->load_op == SIT_GPU_LOAD_OP_CLEAR ? (VkClearValue [1]) {
                                {
                                    .color = {
                                        .float32 = {
                                            self->clear_color[0],
                                            self->clear_color[1],
                                            self->clear_color[2],
                                            self->clear_color[3]
                                        }
                                    }
                                } 
                            } : NULL,
                        },
                        VK_SUBPASS_CONTENTS_INLINE);

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_render_pass_op_gl_command (SitGpuOp          *op,
                                   SitGpuFrame       *frame,
                                   SitGLCommandState *state)
{
  SitGpuRenderPassOp *self = (SitGpuRenderPassOp *) op;

  /* nesting frame passes not allowed */
  g_assert (state->flip_y == 0);

  sit_gl_image_bind_framebuffer (SIT_GL_IMAGE (self->target));

  if (sit_gl_image_is_flipped (SIT_GL_IMAGE (self->target)))
    state->flip_y = sit_gpu_image_get_height (self->target);
  else
    state->flip_y = 0;

  glViewport (0, 0,
              sit_gpu_image_get_width (self->target),
              sit_gpu_image_get_height (self->target));

  if (state->flip_y)
    glScissor (self->area.x, state->flip_y - self->area.y - self->area.height, self->area.width, self->area.height);
  else
    glScissor (self->area.x, self->area.y, self->area.width, self->area.height);
  if (self->load_op == SIT_GPU_LOAD_OP_CLEAR)
    {
      glClearColor (self->clear_color[0], self->clear_color[1], self->clear_color[2], self->clear_color[3]);
      glClear (GL_COLOR_BUFFER_BIT);
    }

  return op->next;
}

static const SitGpuOpClass SIT_GPU_RENDER_PASS_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuRenderPassOp),
  SIT_GPU_STAGE_BEGIN_PASS,
  sit_gpu_render_pass_op_finish,
  sit_gpu_render_pass_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_render_pass_op_vk_command,
#endif
  sit_gpu_render_pass_op_gl_command
};

typedef struct _SitGpuFramePassEndOp SitGpuFramePassEndOp;

struct _SitGpuFramePassEndOp
{
  SitGpuOp op;

  SitGpuImage *target;
  SitRenderPassType pass_type;
};

static void
sit_gpu_render_pass_end_op_finish (SitGpuOp *op)
{
  SitGpuFramePassEndOp *self = (SitGpuFramePassEndOp *) op;

  g_object_unref (self->target);
}

static void
sit_gpu_render_pass_end_op_print (SitGpuOp    *op,
                                  SitGpuFrame *frame,
                                  GString     *string,
                                  guint        indent)
{
  SitGpuFramePassEndOp *self = (SitGpuFramePassEndOp *) op;

  sit_gpu_print_op (string, indent, "end-render-pass");
  sit_gpu_print_image (string, self->target);
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_render_pass_end_op_vk_command (SitGpuOp              *op,
                                       SitGpuFrame           *frame,
                                       SitVulkanCommandState *state)
{
  SitGpuFramePassEndOp *self = (SitGpuFramePassEndOp *) op;

  vkCmdEndRenderPass (state->vk_command_buffer);

  if ((sit_gpu_image_get_flags (self->target) & SIT_GPU_IMAGE_CAN_MIPMAP) &&
      (sit_gpu_image_get_width (self->target) > 1 ||
       sit_gpu_image_get_height (self->target) > 1))
    {
      vkCmdPipelineBarrier (state->vk_command_buffer,
                            sit_vulkan_image_get_vk_pipeline_stage (SIT_VULKAN_IMAGE (self->target)),
                            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                            0,
                            0, NULL,
                            0, NULL,
                            1, &(VkImageMemoryBarrier) {
                                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                                .srcAccessMask = sit_vulkan_image_get_vk_access (SIT_VULKAN_IMAGE (self->target)),
                                .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                                .oldLayout = sit_vulkan_image_get_vk_image_layout (SIT_VULKAN_IMAGE (self->target)),
                                .newLayout = sit_gpu_render_pass_type_to_vk_image_layout (self->pass_type),
                                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                .image = sit_vulkan_image_get_vk_image (SIT_VULKAN_IMAGE (self->target)),
                                .subresourceRange = {
                                  .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                  .baseMipLevel = 1,
                                  .levelCount = VK_REMAINING_MIP_LEVELS,
                                  .baseArrayLayer = 0,
                                  .layerCount = 1
                                },
                            });
        }

  sit_vulkan_image_set_vk_image_layout (SIT_VULKAN_IMAGE (self->target),
                                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                                        sit_gpu_render_pass_type_to_vk_image_layout (self->pass_type),
                                        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);

  state->vk_render_pass = VK_NULL_HANDLE;
  state->vk_format = VK_FORMAT_UNDEFINED;

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_render_pass_end_op_gl_command (SitGpuOp          *op,
                                       SitGpuFrame       *frame,
                                       SitGLCommandState *state)
{
  state->flip_y = 0;

  return op->next;
}

static const SitGpuOpClass SIT_GPU_RENDER_PASS_END_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuFramePassEndOp),
  SIT_GPU_STAGE_END_PASS,
  sit_gpu_render_pass_end_op_finish,
  sit_gpu_render_pass_end_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_render_pass_end_op_vk_command,
#endif
  sit_gpu_render_pass_end_op_gl_command
};

void
sit_gpu_render_pass_begin_op (SitGpuFrame                 *frame,
                              SitGpuImage                 *image,
                              const cairo_rectangle_int_t *area,
                              SitGpuLoadOp                 load_op,
                              float                        clear_color[4],
                              SitRenderPassType            pass_type)
{
  SitGpuRenderPassOp *self;

  g_assert (load_op != SIT_GPU_LOAD_OP_CLEAR || clear_color != NULL);

  self = (SitGpuRenderPassOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_RENDER_PASS_OP_CLASS);

  self->target = g_object_ref (image);
  self->area = *area;
  self->load_op = load_op;
  if (self->load_op == SIT_GPU_LOAD_OP_CLEAR)
    {
      self->clear_color[0] = clear_color[0];
      self->clear_color[1] = clear_color[1];
      self->clear_color[2] = clear_color[2];
      self->clear_color[3] = clear_color[3];
    }
  self->pass_type = pass_type;
}

void
sit_gpu_render_pass_end_op (SitGpuFrame       *frame,
                            SitGpuImage       *image,
                            SitRenderPassType  pass_type)
{
  SitGpuFramePassEndOp *self;

  self = (SitGpuFramePassEndOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_RENDER_PASS_END_OP_CLASS);

  self->target = g_object_ref (image);
  self->pass_type = pass_type;
}
