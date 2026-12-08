#include "config.h"

#include "sitgpudownloadopprivate.h"

#include "sitgpuframeprivate.h"
#include "sitglimageprivate.h"
#include "sitgpuimageprivate.h"
#include "sitgpuprintprivate.h"
#include "sitgpuutilsprivate.h"
#ifdef SIT_RENDERING_VULKAN
#include "sitgpucacheprivate.h"
#include "sitvulkanbufferprivate.h"
#include "sitvulkanframeprivate.h"
#include "sitvulkanimageprivate.h"
#endif

#include <glib/gstdio.h>

#include "sit/display/sitdisplaydisplayprivate.h"
#include "sit/display/sitdmabuftexturebuilderprivate.h"
#include "sit/display/sitdmabuftextureprivate.h"
#include "sit/display/sitglcontextprivate.h"
#include "sit/display/sitmemorytextureprivate.h"

#ifdef HAVE_DMABUF
#include <glib-unix.h>
#include <linux/dma-buf.h>
#endif

typedef struct _SitGpuDownloadOp SitGpuDownloadOp;

typedef void (* SitGpuDownloadOpCreateFunc) (SitGpuDownloadOp *);

struct _SitGpuDownloadOp
{
  SitGpuOp op;

  SitGpuImage *image;
  SitColorState *color_state;
  SitGpuDownloadOpCreateFunc create_func;
  SitTexture **texture;

  SitGpuBuffer *buffer;
  SitMemoryLayout buffer_layout;
#ifdef SIT_RENDERING_VULKAN
  VkSemaphore vk_semaphore;
#endif
};

static void
sit_gpu_download_op_finish (SitGpuOp *op)
{
  SitGpuDownloadOp *self = (SitGpuDownloadOp *) op;

  if (self->create_func)
    self->create_func (self);

  sit_color_state_unref (self->color_state);
  g_object_unref (self->image);
  g_clear_object (&self->buffer);
}

static void
sit_gpu_download_op_print (SitGpuOp    *op,
                           SitGpuFrame *frame,
                           GString     *string,
                           guint        indent)
{
  SitGpuDownloadOp *self = (SitGpuDownloadOp *) op;

  sit_gpu_print_op (string, indent, "download");
  sit_gpu_print_image (string, self->image);
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN

static SitGpuBuffer *
sit_gpu_download_vk_start (SitGpuFrame           *frame,
                           SitVulkanCommandState *state,
                           SitGpuImage           *image,
                           SitMemoryLayout       *layout)
{
  const VkImageAspectFlags aspect_flags[3] = { VK_IMAGE_ASPECT_PLANE_0_BIT, VK_IMAGE_ASPECT_PLANE_1_BIT, VK_IMAGE_ASPECT_PLANE_2_BIT };
  VkBufferImageCopy buffer_image_copy[3];
  SitMemoryFormat format;
  SitGpuBuffer *buffer;
  gsize i, n_planes;

  format = sit_gpu_image_get_format (SIT_GPU_IMAGE (image));
  sit_memory_layout_init (layout,
                          format,
                          sit_gpu_image_get_width (image),
                          sit_gpu_image_get_height (image),
                          sit_memory_format_alignment (format));

  n_planes = sit_memory_format_get_n_planes (layout->format);

  buffer = sit_vulkan_buffer_new_read (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)),
                                       layout->size);

  sit_vulkan_image_transition (SIT_VULKAN_IMAGE (image),
                               state->semaphores,
                               state->vk_command_buffer,
                               VK_PIPELINE_STAGE_TRANSFER_BIT,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                               VK_ACCESS_TRANSFER_READ_BIT);

  for (i = 0; i < n_planes; i++)
    {
      gsize block_width = sit_memory_format_get_plane_block_width (layout->format, i);
      gsize block_height = sit_memory_format_get_plane_block_height (layout->format, i);
      gsize block_bytes = sit_memory_format_get_plane_block_bytes (layout->format, i);

      buffer_image_copy[i] = (VkBufferImageCopy) {
                                 .bufferOffset = layout->planes[i].offset,
                                 .bufferRowLength = layout->planes[i].stride / block_bytes,
                                 .bufferImageHeight = layout->height / block_height,
                                 .imageSubresource = {
                                     .aspectMask = n_planes == 1 ? VK_IMAGE_ASPECT_COLOR_BIT : aspect_flags[i],
                                     .mipLevel = 0,
                                     .baseArrayLayer = 0,
                                     .layerCount = 1
                                 },
                                 .imageOffset = {
                                     .x = 0,
                                     .y = 0,
                                     .z = 0
                                 },
                                 .imageExtent = {
                                     .width = layout->width / block_width,
                                     .height = layout->height / block_height,
                                     .depth = 1
                                 }
                             };
    }

  vkCmdCopyImageToBuffer (state->vk_command_buffer,
                          sit_vulkan_image_get_vk_image (SIT_VULKAN_IMAGE (image)),
                          VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                          sit_vulkan_buffer_get_vk_buffer (SIT_VULKAN_BUFFER (buffer)),
                          n_planes,
                          buffer_image_copy);

  vkCmdPipelineBarrier (state->vk_command_buffer,
                        VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_PIPELINE_STAGE_HOST_BIT,
                        0,
                        0, NULL,
                        1, &(VkBufferMemoryBarrier) {
                            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
                            .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
                            .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
                            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                            .buffer = sit_vulkan_buffer_get_vk_buffer (SIT_VULKAN_BUFFER (buffer)),
                            .offset = 0,
                            .size = VK_WHOLE_SIZE,
                        },
                        0, NULL);

  return buffer;
}

#ifdef HAVE_DMABUF
/* The code needs to run here because vkGetSemaphoreFdKHR() may
 * only be called after the semaphore has been submitted via
 * vkQueueSubmit().
 */
static void
sit_gpu_download_op_vk_sync_semaphore (SitGpuDownloadOp *self)
{
  PFN_vkGetSemaphoreFdKHR func_vkGetSemaphoreFdKHR;
  SitDisplay *display;
  int fd, sync_file_fd;

  /* Don't look at where I store my variables plz */
  display = sit_dmabuf_texture_get_display (SIT_DMABUF_TEXTURE (*self->texture));
  fd = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (*self->texture))->planes[0].fd;
  func_vkGetSemaphoreFdKHR = (PFN_vkGetSemaphoreFdKHR) vkGetDeviceProcAddr (display->vk_device, "vkGetSemaphoreFdKHR");

  /* vkGetSemaphoreFdKHR implicitly resets the semaphore.
   * But who cares, we're about to delete it. */
  if (SIT_RENDER_VK_CHECK (func_vkGetSemaphoreFdKHR, display->vk_device,
                                              &(VkSemaphoreGetFdInfoKHR) {
                                                  .sType = VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR,
                                                  .semaphore = self->vk_semaphore,
                                                  .handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT,
                                             },
                                             &sync_file_fd) == VK_SUCCESS)
    {
      sit_dmabuf_import_sync_file (fd, DMA_BUF_SYNC_WRITE, sync_file_fd);
      
      close (sync_file_fd);
    }

  vkDestroySemaphore (display->vk_device, self->vk_semaphore, NULL);
}
#endif

static void
sit_gpu_download_op_vk_create (SitGpuDownloadOp *self)
{
  GBytes *bytes;
  guchar *data;

  data = sit_gpu_buffer_map (self->buffer);
  bytes = g_bytes_new (data, self->buffer_layout.size);

  *self->texture = sit_memory_texture_new_from_layout (bytes,
                                                       &self->buffer_layout,
                                                       self->color_state,
                                                       NULL, NULL);

  g_bytes_unref (bytes);
  sit_gpu_buffer_unmap (self->buffer, 0);
}

static SitGpuOp *
sit_gpu_download_op_vk_command (SitGpuOp              *op,
                                SitGpuFrame           *frame,
                                SitVulkanCommandState *state)
{
  SitGpuDownloadOp *self = (SitGpuDownloadOp *) op;

#ifdef HAVE_DMABUF
  *self->texture = sit_vulkan_image_to_dmabuf_texture (SIT_VULKAN_IMAGE (self->image),
                                                       self->color_state);
  if (*self->texture)
    {
      SitGpuDevice *device = sit_gpu_frame_get_device (frame);
      SitGpuCache *cache = sit_gpu_device_get_cache (device);
      VkDevice vk_device = sit_vulkan_device_get_vk_device (SIT_VULKAN_DEVICE (device));

      sit_gpu_cache_cache_texture_image (cache, *self->texture, self->image, NULL);

      if (sit_vulkan_device_has_feature (SIT_VULKAN_DEVICE (device), SIT_VULKAN_FEATURE_SEMAPHORE_EXPORT))
        {
          SIT_RENDER_VK_CHECK (vkCreateSemaphore, vk_device,
                                           &(VkSemaphoreCreateInfo) {
                                               .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
  			                       .pNext = &(VkExportSemaphoreCreateInfo) {
                                                   .sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO,
                                                   .handleTypes = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT,
			                       },
                                           },
                                           NULL,
                                           &self->vk_semaphore);
          sit_vulkan_semaphores_add_signal (state->semaphores, self->vk_semaphore);

          self->create_func = sit_gpu_download_op_vk_sync_semaphore;
        }

      return op->next;
    }
#endif

  self->buffer = sit_gpu_download_vk_start (frame, state, self->image, &self->buffer_layout);
  self->create_func = sit_gpu_download_op_vk_create;

  return op->next;
}
#endif

typedef struct _SitGLTextureData SitGLTextureData;

struct _SitGLTextureData
{
  SitGLContext *context;
  GLuint texture_id;
  GLsync sync;
};

static void
sit_gl_texture_data_free (gpointer user_data)
{
  SitGLTextureData *data = user_data;

  sit_gl_context_make_current (data->context);

  /* can't use g_clear_pointer() on glDeleteSync(), see MR !7294 */
  if (data->sync)
    {
      glDeleteSync (data->sync);
      data->sync = NULL;
    }

  glDeleteTextures (1, &data->texture_id);
  g_object_unref (data->context);

  g_free (data);
}

#ifdef HAVE_DMABUF
typedef struct
{
  SitDmabuf dmabuf;
} Texture;

static void
release_dmabuf_texture (gpointer data)
{
  Texture *texture = data;

  sit_dmabuf_close_fds (&texture->dmabuf);
  g_free (texture);
}
#endif

static SitGpuOp *
sit_gpu_download_op_gl_command (SitGpuOp          *op,
                                SitGpuFrame       *frame,
                                SitGLCommandState *state)
{
  SitGpuDownloadOp *self = (SitGpuDownloadOp *) op;
  SitGLTextureBuilder *builder;
  SitGLTextureData *data;
  guint texture_id;
#ifdef HAVE_DMABUF
  SitGLContext *context;
  Texture *texture;
#endif

  texture_id = sit_gl_image_get_texture_id (SIT_GL_IMAGE (self->image), 0);

#ifdef HAVE_DMABUF
  context = SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame));
  texture = g_new0 (Texture, 1);

  if (sit_gl_context_export_dmabuf (context, texture_id, &texture->dmabuf))
    {
      SitDmabufTextureBuilder *db;

      db = sit_dmabuf_texture_builder_new ();
      sit_dmabuf_texture_builder_set_display (db, sit_gl_context_get_display (context));
      sit_dmabuf_texture_builder_set_dmabuf (db, &texture->dmabuf);
      sit_dmabuf_texture_builder_set_premultiplied (db, sit_memory_format_get_premultiplied (sit_gpu_image_get_format (self->image)));
      sit_dmabuf_texture_builder_set_width (db, sit_gpu_image_get_width (self->image));
      sit_dmabuf_texture_builder_set_height (db, sit_gpu_image_get_height (self->image));
      sit_dmabuf_texture_builder_set_color_state (db, self->color_state);

      *self->texture = sit_dmabuf_texture_builder_build (db, release_dmabuf_texture, texture, NULL);

      g_object_unref (db);

      if (*self->texture)
        return op->next;

      sit_dmabuf_close_fds (&texture->dmabuf);
    }

  g_free (texture);
#endif

  data = g_new (SitGLTextureData, 1);
  /* Don't use the renderer context for the texture,
   * the texture might survive the frame and its surface */
  data->context = g_object_ref (sit_display_get_gl_context (sit_gpu_device_get_display (sit_gpu_frame_get_device (frame))));
  data->texture_id = texture_id;
  data->sync = glFenceSync (GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

  builder = sit_gl_texture_builder_new ();
  sit_gl_texture_builder_set_context (builder, data->context);
  sit_gl_texture_builder_set_id (builder, data->texture_id);
  sit_gl_texture_builder_set_format (builder, sit_gpu_image_get_format (self->image));
  sit_gl_texture_builder_set_color_state (builder, self->color_state);
  sit_gl_texture_builder_set_width (builder, sit_gpu_image_get_width (self->image));
  sit_gl_texture_builder_set_height (builder, sit_gpu_image_get_height (self->image));
  sit_gl_texture_builder_set_sync (builder, data->sync);

  *self->texture = sit_gl_texture_builder_build (builder,
                                                 sit_gl_texture_data_free,
                                                 data);

  sit_gpu_image_toggle_ref_texture (self->image, *self->texture);
  sit_gl_image_steal_texture_ownership (SIT_GL_IMAGE (self->image));

  g_object_unref (builder);

  return op->next;
}

static const SitGpuOpClass SIT_GPU_DOWNLOAD_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuDownloadOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_download_op_finish,
  sit_gpu_download_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_download_op_vk_command,
#endif
  sit_gpu_download_op_gl_command
};

void
sit_gpu_download_op (SitGpuFrame        *frame,
                     SitGpuImage        *image,
                     SitColorState      *color_state,
                     SitTexture        **out_texture)
{
  SitGpuDownloadOp *self;

  g_assert (sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_DOWNLOADABLE);
  g_assert (out_texture != NULL && *out_texture == NULL);

  self = (SitGpuDownloadOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_DOWNLOAD_OP_CLASS);

  self->image = g_object_ref (image);
  self->color_state = sit_color_state_ref (color_state);
  self->texture = out_texture;
}

typedef struct _SitGpuDownloadIntoOp SitGpuDownloadIntoOp;

typedef void (* SitGpuDownloadIntoOpCreateFunc) (SitGpuDownloadIntoOp *);

struct _SitGpuDownloadIntoOp
{
  SitGpuOp op;

  SitGpuDownloadIntoOpCreateFunc create_func;
  SitGpuBuffer *buffer;
  SitMemoryLayout buffer_layout;

  SitGpuImage *image;
  SitColorState *image_color_state;

  guchar *data;
  SitMemoryLayout layout;
  SitColorState *color_state;
};

static void
sit_gpu_download_into_op_finish (SitGpuOp *op)
{
  SitGpuDownloadIntoOp *self = (SitGpuDownloadIntoOp *) op;

  if (self->create_func)
    self->create_func (self);

  g_object_unref (self->image);
  sit_color_state_unref (self->image_color_state);
  sit_color_state_unref (self->color_state);
  g_clear_object (&self->buffer);
}

static void
sit_gpu_download_into_op_print (SitGpuOp    *op,
                                SitGpuFrame *frame,
                                GString     *string,
                                guint        indent)
{
  SitGpuDownloadIntoOp *self = (SitGpuDownloadIntoOp *) op;

  sit_gpu_print_op (string, indent, "download-into");
  sit_gpu_print_image (string, self->image);
  g_string_append_printf (string, "%s ", sit_color_state_get_name (self->image_color_state));
  g_string_append_printf (string, "%s ", sit_memory_format_get_name (self->layout.format));
  g_string_append_printf (string, "%s ", sit_color_state_get_name (self->color_state));
  sit_gpu_print_newline (string);
}

#ifdef SIT_RENDERING_VULKAN
static void
sit_gpu_download_into_op_vk_create (SitGpuDownloadIntoOp *self)
{
  guchar *data;

  data = sit_gpu_buffer_map (self->buffer);

  sit_memory_convert (self->data,
                      &self->layout,
                      self->color_state,
                      data,
                      &self->buffer_layout,
                      self->image_color_state);

  sit_gpu_buffer_unmap (self->buffer, 0);
}

static SitGpuOp *
sit_gpu_download_into_op_vk_command (SitGpuOp              *op,
                                     SitGpuFrame           *frame,
                                     SitVulkanCommandState *state)
{
  SitGpuDownloadIntoOp *self = (SitGpuDownloadIntoOp *) op;

  self->buffer = sit_gpu_download_vk_start (frame, state, self->image, &self->buffer_layout);
  self->create_func = sit_gpu_download_into_op_vk_create;

  return op->next;
}
#endif

static SitGpuOp *
sit_gpu_download_into_op_gl_command (SitGpuOp          *op,
                                     SitGpuFrame       *frame,
                                     SitGLCommandState *state)
{
  SitGpuDownloadIntoOp *self = (SitGpuDownloadIntoOp *) op;
  SitColorState *real_cs;

  real_cs = sit_gpu_color_state_apply_conversion (self->image_color_state,
                                                  sit_gpu_image_get_conversion (self->image));

  sit_gl_context_download (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                           sit_gl_image_get_texture_id (SIT_GL_IMAGE (self->image), 0),
                           sit_gpu_image_get_format (self->image),
                           real_cs,
                           self->data,
                           &self->layout,
                           self->color_state);

  sit_color_state_unref (real_cs);

  return op->next;
}

static const SitGpuOpClass SIT_GPU_DOWNLOAD_INTO_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuDownloadIntoOp),
  SIT_GPU_STAGE_COMMAND,
  sit_gpu_download_into_op_finish,
  sit_gpu_download_into_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_download_into_op_vk_command,
#endif
  sit_gpu_download_into_op_gl_command
};

void
sit_gpu_download_into_op (SitGpuFrame           *frame,
                          SitGpuImage           *image,
                          SitColorState         *image_color_state,
                          guchar                *data,
                          const SitMemoryLayout *layout,
                          SitColorState         *color_state)
{
  SitGpuDownloadIntoOp *self;

  g_assert (sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_DOWNLOADABLE);

  self = (SitGpuDownloadIntoOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_DOWNLOAD_INTO_OP_CLASS);

  self->image = g_object_ref (image);
  self->image_color_state = sit_color_state_ref (image_color_state);
  self->data = data;
  self->layout = *layout;
  self->color_state = sit_color_state_ref (color_state);
}

