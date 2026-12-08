#include "config.h"

#include "sitvulkanframeprivate.h"

#include "sitgpuopprivate.h"
#include "sitgpuutilsprivate.h"
#include "sitvulkanbufferprivate.h"
#include "sitvulkandeviceprivate.h"
#include "sitvulkanimageprivate.h"

#include "sit/display/sitdmabuftextureprivate.h"
#include "sit/display/sitglcontextprivate.h"
#include "sit/display/sitgltextureprivate.h"


#define SIT_ARRAY_NAME sit_semaphores
#define SIT_ARRAY_TYPE_NAME SitSemaphores
#define SIT_ARRAY_ELEMENT_TYPE VkSemaphore
#define SIT_ARRAY_PREALLOC 16
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

#define SIT_ARRAY_NAME sit_semaphore_values
#define SIT_ARRAY_TYPE_NAME SitSemaphoreValues
#define SIT_ARRAY_ELEMENT_TYPE uint64_t
#define SIT_ARRAY_PREALLOC 16
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

#define SIT_ARRAY_NAME sit_pipeline_stages
#define SIT_ARRAY_TYPE_NAME SitPipelineStages
#define SIT_ARRAY_ELEMENT_TYPE VkPipelineStageFlags
#define SIT_ARRAY_PREALLOC 16
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

struct _SitVulkanSemaphores
{
  SitSemaphores wait_semaphores;
  SitSemaphoreValues wait_semaphore_values;
  SitPipelineStages wait_stages;
  SitSemaphores signal_semaphores;
};

typedef struct _SitVulkanFramePrivate SitVulkanFramePrivate;

struct _SitVulkanFramePrivate
{
  VkSemaphore vk_acquire_semaphore;
  VkFence vk_fence;
  VkCommandBuffer vk_command_buffer;

  gsize pool_n_sets;
  gsize pool_n_images;
  gsize pool_n_buffers;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitVulkanFrame, sit_vulkan_frame, SIT_TYPE_GPU_FRAME)

static gboolean
sit_vulkan_frame_is_busy (SitGpuFrame *frame)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  VkDevice device;
  VkResult res;

  device = sit_vulkan_device_get_vk_device (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)));

  res = vkGetFenceStatus (device, priv->vk_fence);
  if (res == VK_NOT_READY)
    return TRUE;

  sit_render_vulkan_handle_result (res, "vkGetFenceStatus");
  return res;
}

static void
sit_vulkan_frame_wait (SitGpuFrame *frame)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  VkDevice vk_device;

  vk_device = sit_vulkan_device_get_vk_device (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)));

  SIT_RENDER_VK_CHECK (vkWaitForFences, vk_device,
                                 1,
                                 &priv->vk_fence,
                                 VK_FALSE,
                                 INT64_MAX);
}

static void
sit_vulkan_frame_setup (SitGpuFrame *frame)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  SitVulkanDevice *device;
  VkDevice vk_device;
  VkCommandPool vk_command_pool;

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame));
  vk_device = sit_vulkan_device_get_vk_device (device);
  vk_command_pool = sit_vulkan_device_get_vk_command_pool (device);

  SIT_RENDER_VK_CHECK (vkAllocateCommandBuffers, vk_device,
                                          &(VkCommandBufferAllocateInfo) {
                                              .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                                              .commandPool = vk_command_pool,
                                              .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                                              .commandBufferCount = 1,
                                          },
                                          &priv->vk_command_buffer);

  SIT_DISPLAY_VK_CHECK (vkCreateSemaphore, vk_device,
                                   &(VkSemaphoreCreateInfo) {
                                       .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
                                   },
                                   NULL,
                                   &priv->vk_acquire_semaphore);

  SIT_RENDER_VK_CHECK (vkCreateFence, vk_device,
                               &(VkFenceCreateInfo) {
                                   .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                               },
                               NULL,
                               &priv->vk_fence);
}

static void
sit_vulkan_frame_cleanup (SitGpuFrame *frame)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  SitVulkanDevice *device;
  VkDevice vk_device;

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame));
  vk_device = sit_vulkan_device_get_vk_device (device);

  SIT_RENDER_VK_CHECK (vkWaitForFences, vk_device,
                                 1,
                                 &priv->vk_fence,
                                 VK_TRUE,
                                 INT64_MAX);

  SIT_RENDER_VK_CHECK (vkResetFences, vk_device,
                               1,
                               &priv->vk_fence);

  SIT_RENDER_VK_CHECK (vkResetCommandBuffer, priv->vk_command_buffer,
                                      0);

  SIT_GPU_FRAME_CLASS (sit_vulkan_frame_parent_class)->cleanup (frame);
}

static void
sit_vulkan_frame_begin (SitGpuFrame           *frame,
                        SitDrawContext        *context,
                        SitMemoryDepth         depth,
                        const cairo_region_t  *region,
                        const graphene_rect_t *opaque)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);

  sit_draw_context_begin_frame_full (context,
                                     /* We pass a pointer here for 32bit architectures */
                                     &priv->vk_acquire_semaphore,
                                     depth,
                                     region,
                                     opaque);
}

static SitGpuImage *
sit_vulkan_frame_upload_texture (SitGpuFrame  *frame,
                                 gboolean      with_mipmap,
                                 SitTexture   *texture)
{
#ifdef HAVE_DMABUF
  if (SIT_IS_GL_TEXTURE (texture))
    {
      SitGLTexture *gltexture = SIT_GL_TEXTURE (texture);
      SitDisplay *display;
      SitGLContext *glcontext;
      SitDmabuf dmabuf;

      display = sit_gpu_device_get_display (sit_gpu_frame_get_device (frame));
      glcontext = sit_display_get_gl_context (display);
      if (glcontext && sit_gl_context_is_shared (glcontext, sit_gl_texture_get_context (gltexture)))
        {
          sit_gl_context_make_current (glcontext);

          if (sit_gl_context_export_dmabuf (sit_gl_texture_get_context (gltexture),
                                            sit_gl_texture_get_id (gltexture),
                                            &dmabuf))
            {
              SitGpuImage *image;

              image = sit_vulkan_image_new_for_dmabuf (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)),
                                                       sit_texture_get_width (texture),
                                                       sit_texture_get_height (texture),
                                                       &dmabuf,
                                                       sit_memory_format_alpha (sit_texture_get_format (texture)) == SIT_MEMORY_ALPHA_PREMULTIPLIED,
                                                       SIT_GPU_CONVERSION_NONE);

              /* Vulkan import dups the fds, so we can close these */
              sit_dmabuf_close_fds (&dmabuf);

              if (image)
                {
                  sit_gpu_image_toggle_ref_texture (image, texture);
                  return image;
                }
            }
        }
    }

  if (SIT_IS_DMABUF_TEXTURE (texture))
    {
      SitGpuImage *image;

      image = sit_vulkan_image_new_for_dmabuf (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)),
                                               sit_texture_get_width (texture),
                                               sit_texture_get_height (texture),
                                               sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture)),
                                               sit_memory_format_alpha (sit_texture_get_format (texture)) == SIT_MEMORY_ALPHA_PREMULTIPLIED,
                                               sit_gpu_color_state_get_conversion (sit_texture_get_color_state (texture)));
      if (image)
        {
          sit_gpu_image_toggle_ref_texture (image, texture);
          return image;
        }
    }
#endif

  return SIT_GPU_FRAME_CLASS (sit_vulkan_frame_parent_class)->upload_texture (frame, with_mipmap, texture);
}

static SitGpuBuffer *
sit_vulkan_frame_create_vertex_buffer (SitGpuFrame *frame,
                                       gsize        size)
{
  return sit_vulkan_buffer_new_vertex (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)), size);
}

static SitGpuBuffer *
sit_vulkan_frame_create_globals_buffer (SitGpuFrame *frame,
                                        gsize        size)
{
  return NULL;
}

static SitGpuBuffer *
sit_vulkan_frame_create_storage_buffer (SitGpuFrame *frame,
                                        gsize        size)
{
  return sit_vulkan_buffer_new_storage (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)), size);
}

static void
sit_vulkan_frame_write_texture_vertex_data (SitGpuFrame    *self,
                                            guchar         *data,
                                            SitGpuImage   **images,
                                            SitGpuSampler  *samplers,
                                            gsize           n_images)
{
}

static void
sit_vulkan_frame_submit_ops (SitVulkanFrame        *frame,
                             SitVulkanCommandState *state,
                             SitGpuOp              *op)
{
  while (op)
    {
      op = sit_gpu_op_vk_command (op, SIT_GPU_FRAME (frame), state);
    }
}

static void
sit_vulkan_frame_submit (SitGpuFrame       *frame,
                         SitRenderPassType  pass_type,
                         SitGpuBuffer      *vertex_buffer,
                         SitGpuBuffer      *globals_buffer,
                         SitGpuOp          *op)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (frame);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  SitVulkanDevice *device;
  SitVulkanSemaphores semaphores;
  SitVulkanCommandState state = { 0, };

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame));

  SIT_RENDER_VK_CHECK (vkBeginCommandBuffer, priv->vk_command_buffer,
                                      &(VkCommandBufferBeginInfo) {
                                          .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                                          .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
                                      });

  if (vertex_buffer)
    vkCmdBindVertexBuffers (priv->vk_command_buffer,
                            0,
                            1,
                            (VkBuffer[1]) {
                                sit_vulkan_buffer_get_vk_buffer (SIT_VULKAN_BUFFER (vertex_buffer))
                            },
                            (VkDeviceSize[1]) { 0 });

  sit_semaphores_init (&semaphores.wait_semaphores);
  sit_semaphore_values_init (&semaphores.wait_semaphore_values);
  sit_pipeline_stages_init (&semaphores.wait_stages);
  sit_semaphores_init (&semaphores.signal_semaphores);

  if (pass_type == SIT_RENDER_PASS_PRESENT)
    {
      SitVulkanContext *context = SIT_VULKAN_CONTEXT (sit_gpu_frame_get_context (frame));
      sit_vulkan_semaphores_add_wait (&semaphores,
                                      priv->vk_acquire_semaphore,
                                      0,
                                      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);
      sit_vulkan_semaphores_add_signal (&semaphores,
                                        sit_vulkan_context_get_present_semaphore (context));
    }

  state.vk_command_buffer = priv->vk_command_buffer;
  state.vk_render_pass = VK_NULL_HANDLE;
  state.vk_format = VK_FORMAT_UNDEFINED;
  state.blend = SIT_GPU_BLEND_OVER; /* should we have a BLEND_NONE? */
  state.semaphores = &semaphores;

  SIT_VULKAN_FRAME_GET_CLASS (self)->submit_ops (self, &state, op);

  SIT_RENDER_VK_CHECK (vkEndCommandBuffer, priv->vk_command_buffer);

  SIT_RENDER_VK_CHECK (vkQueueSubmit, sit_vulkan_device_get_vk_queue (device),
                               1,
                               &(VkSubmitInfo) {
                                  .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                                  .commandBufferCount = 1,
                                  .pCommandBuffers = &priv->vk_command_buffer,
                                  .pWaitSemaphores = sit_semaphores_get_data (&semaphores.wait_semaphores),
                                  .pWaitDstStageMask = sit_pipeline_stages_get_data (&semaphores.wait_stages),
                                  .waitSemaphoreCount = sit_semaphores_get_size (&semaphores.wait_semaphores),
                                  .pSignalSemaphores = sit_semaphores_get_data (&semaphores.signal_semaphores),
                                  .signalSemaphoreCount = sit_semaphores_get_size (&semaphores.signal_semaphores),
                                  .pNext = sit_vulkan_device_has_feature (device, SIT_VULKAN_FEATURE_TIMELINE_SEMAPHORE) ? &(VkTimelineSemaphoreSubmitInfo) {
                                       .sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO,
                                       .waitSemaphoreValueCount = sit_semaphore_values_get_size (&semaphores.wait_semaphore_values),
                                       .pWaitSemaphoreValues = sit_semaphore_values_get_data (&semaphores.wait_semaphore_values),
                                  } : NULL,
                               },
                               priv->vk_fence);

  sit_semaphores_clear (&semaphores.wait_semaphores);
  sit_semaphore_values_clear (&semaphores.wait_semaphore_values);
  sit_pipeline_stages_clear (&semaphores.wait_stages);
  sit_semaphores_clear (&semaphores.signal_semaphores);
}

static void
sit_vulkan_frame_finalize (GObject *object)
{
  SitVulkanFrame *self = SIT_VULKAN_FRAME (object);
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);
  SitVulkanDevice *device;
  VkDevice vk_device;
  VkCommandPool vk_command_pool;

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (SIT_GPU_FRAME (self)));
  vk_device = sit_vulkan_device_get_vk_device (device);
  vk_command_pool = sit_vulkan_device_get_vk_command_pool (device);

  vkFreeCommandBuffers (vk_device,
                        vk_command_pool,
                        1, &priv->vk_command_buffer);
  vkDestroySemaphore (vk_device,
                      priv->vk_acquire_semaphore,
                      NULL);
  vkDestroyFence (vk_device,
                  priv->vk_fence,
                  NULL);

  G_OBJECT_CLASS (sit_vulkan_frame_parent_class)->finalize (object);
}

static void
sit_vulkan_frame_class_init (SitVulkanFrameClass *klass)
{
  SitGpuFrameClass *gpu_frame_class = SIT_GPU_FRAME_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  klass->submit_ops = sit_vulkan_frame_submit_ops;

  gpu_frame_class->is_busy = sit_vulkan_frame_is_busy;
  gpu_frame_class->wait = sit_vulkan_frame_wait;
  gpu_frame_class->setup = sit_vulkan_frame_setup;
  gpu_frame_class->cleanup = sit_vulkan_frame_cleanup;
  gpu_frame_class->begin = sit_vulkan_frame_begin;
  gpu_frame_class->upload_texture = sit_vulkan_frame_upload_texture;
  gpu_frame_class->create_vertex_buffer = sit_vulkan_frame_create_vertex_buffer;
  gpu_frame_class->create_globals_buffer = sit_vulkan_frame_create_globals_buffer;
  gpu_frame_class->create_storage_buffer = sit_vulkan_frame_create_storage_buffer;
  gpu_frame_class->write_texture_vertex_data = sit_vulkan_frame_write_texture_vertex_data;
  gpu_frame_class->submit = sit_vulkan_frame_submit;

  object_class->finalize = sit_vulkan_frame_finalize;
}

static void
sit_vulkan_frame_init (SitVulkanFrame *self)
{
  SitVulkanFramePrivate *priv = sit_vulkan_frame_get_instance_private (self);

  priv->pool_n_sets = 4;
  priv->pool_n_images = 8;
  priv->pool_n_buffers = 8;
}

void
sit_vulkan_semaphores_add_wait (SitVulkanSemaphores  *self,
                                VkSemaphore           semaphore,
                                guint64               semaphore_wait,
                                VkPipelineStageFlags  stage)
{
  sit_semaphores_append (&self->wait_semaphores, semaphore);
  sit_semaphore_values_append (&self->wait_semaphore_values, semaphore_wait);
  sit_pipeline_stages_append (&self->wait_stages, stage);
}

void
sit_vulkan_semaphores_add_signal (SitVulkanSemaphores  *self,
                                  VkSemaphore           semaphore)
{
  sit_semaphores_append (&self->signal_semaphores, semaphore);
}

