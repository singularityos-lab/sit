#include "config.h"

#include "sitgpuuploadopprivate.h"

#include "sitgpuframeprivate.h"
#include "sitgpuimageprivate.h"
#include "sitgpuprintprivate.h"
#include "sitgpuutilsprivate.h"
#include "sitgldeviceprivate.h"
#include "sitglimageprivate.h"
#ifdef SIT_RENDERING_VULKAN
#include "sitvulkanbufferprivate.h"
#include "sitvulkanimageprivate.h"
#endif

#include "sit/display/sitcolorstateprivate.h"
#include "sit/display/sitdmabuftextureprivate.h"
#include "sit/display/sitglcontextprivate.h"
#include "sit/display/sittextureprivate.h"
#include "sit/render/sitrenderdebugprivate.h"

static SitGpuOp *
sit_gpu_upload_op_gl_command_with_area (SitGpuOp                    *op,
                                        SitGpuFrame                 *frame,
                                        SitGpuImage                 *image,
                                        const cairo_rectangle_int_t *area,
                                        void           (* draw_func) (SitGpuOp *, guchar *, const SitMemoryLayout *))
{
  SitGLImage *gl_image = SIT_GL_IMAGE (image);
  SitMemoryLayout layout;
  guchar *data, *pdata;
  guint i, p, gl_format, gl_type, stride, tex_id;
  gsize width_subsample, height_subsample, bpp;

  sit_memory_layout_init (&layout,
                          sit_gpu_image_get_format (SIT_GPU_IMAGE (image)),
                          area->width,
                          area->height,
                          4);
  data = g_malloc (layout.size);

  draw_func (op, data, &layout);

  glActiveTexture (GL_TEXTURE0);
  
  glPixelStorei (GL_UNPACK_ALIGNMENT, sit_memory_format_alignment (layout.format));

  for (i = 0; i < 3; i++)
    {
      tex_id = sit_gl_image_get_texture_id (gl_image, i);
      if (tex_id == 0)
        break;

      glBindTexture (GL_TEXTURE_2D, tex_id);

      p = sit_memory_format_get_shader_plane (layout.format,
                                              i,
                                              &width_subsample,
                                              &height_subsample,
                                              &bpp);

      gl_format = sit_gl_image_get_gl_format (gl_image, i);
      gl_type = sit_gl_image_get_gl_type (gl_image, i);
      stride = layout.planes[p].stride;
      pdata = data + sit_memory_layout_offset (&layout, p, 0, 0);

      if (stride == area->width * bpp / width_subsample)
        {
          glTexSubImage2D (GL_TEXTURE_2D, 0, 
                           area->x / width_subsample, area->y / height_subsample,
                           area->width / width_subsample, area->height / height_subsample,
                           gl_format, gl_type,
                           pdata);
        }
      else if (stride % bpp == 0)
        {
          glPixelStorei (GL_UNPACK_ROW_LENGTH, stride / bpp);

          glTexSubImage2D (GL_TEXTURE_2D, 0, 
                           area->x / width_subsample, area->y / height_subsample,
                           area->width / width_subsample, area->height / height_subsample,
                           gl_format, gl_type,
                           pdata);

          glPixelStorei (GL_UNPACK_ROW_LENGTH, 0);
        }
      else
        {
          gsize y;
          for (y = 0; y < area->height / height_subsample; y++)
            {
              glTexSubImage2D (GL_TEXTURE_2D, 0, 
                               area->x / width_subsample, area->y / height_subsample + y,
                               area->width / width_subsample, 1,
                               gl_format, gl_type,
                               pdata + (y * stride));

            }
        }
    }

  glPixelStorei (GL_UNPACK_ALIGNMENT, 4);

  g_free (data);

  return op->next;
}

static SitGpuOp *
sit_gpu_upload_op_gl_command (SitGpuOp          *op,
                              SitGpuFrame       *frame,
                              SitGpuImage       *image,
                              void (* draw_func) (SitGpuOp *, guchar *, const SitMemoryLayout *))
{
  return sit_gpu_upload_op_gl_command_with_area (op,
                                                 frame,
                                                 image,
                                                 &(cairo_rectangle_int_t) {
                                                     0, 0,
                                                     sit_gpu_image_get_width (image),
                                                     sit_gpu_image_get_height (image)
                                                 },
                                                 draw_func);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_upload_op_vk_command_with_area (SitGpuOp                    *op,
                                        SitGpuFrame                 *frame,
                                        SitVulkanCommandState       *state,
                                        SitVulkanImage              *image,
                                        const cairo_rectangle_int_t *area,
                                        void           (* draw_func) (SitGpuOp *, guchar *, const SitMemoryLayout *),
                                        SitGpuBuffer               **buffer)
{
  const VkImageAspectFlags aspect_flags[3] = { VK_IMAGE_ASPECT_PLANE_0_BIT, VK_IMAGE_ASPECT_PLANE_1_BIT, VK_IMAGE_ASPECT_PLANE_2_BIT };
  VkBufferImageCopy buffer_image_copy[3];
  SitMemoryLayout layout;
  SitMemoryFormat format;
  guchar *data;
  gsize i, n_planes;

  format = sit_gpu_image_get_format (SIT_GPU_IMAGE (image));
  sit_memory_layout_init (&layout,
                          format,
                          area->width,
                          area->height,
                          sit_memory_format_alignment (format));

  *buffer = sit_vulkan_buffer_new_write (SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame)),
                                         layout.size);
  data = sit_gpu_buffer_map (*buffer);

  draw_func (op, data, &layout);

  sit_gpu_buffer_unmap (*buffer, layout.size);
  n_planes = sit_memory_format_get_n_planes (layout.format);

  vkCmdPipelineBarrier (state->vk_command_buffer,
                        VK_PIPELINE_STAGE_HOST_BIT,
                        VK_PIPELINE_STAGE_TRANSFER_BIT,
                        0,
                        0, NULL,
                        1, &(VkBufferMemoryBarrier) {
                            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
                            .srcAccessMask = VK_ACCESS_HOST_WRITE_BIT,
                            .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
                            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                            .buffer = sit_vulkan_buffer_get_vk_buffer (SIT_VULKAN_BUFFER (*buffer)),
                            .offset = 0,
                            .size = VK_WHOLE_SIZE,
                        },
                        0, NULL);
  sit_vulkan_image_transition (image, 
                               state->semaphores,
                               state->vk_command_buffer,
                               VK_PIPELINE_STAGE_TRANSFER_BIT,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_ACCESS_TRANSFER_WRITE_BIT);

  for (i = 0; i < n_planes; i++)
    {
      gsize block_width, block_height, block_bytes;
      /* We use this function for now because it produces the values we expect;
       * In particular for SIT_MEMORY_G8B8G8R8_422 aka YUYV.
       */
      sit_memory_format_get_shader_plane (layout.format, i, &block_width, &block_height, &block_bytes);

      buffer_image_copy[i] = (VkBufferImageCopy) {
                                 .bufferOffset = layout.planes[i].offset,
                                 .bufferRowLength = layout.planes[i].stride / block_bytes,
                                 .bufferImageHeight = layout.height / block_height,
                                 .imageSubresource = {
                                     .aspectMask = n_planes == 1 ? VK_IMAGE_ASPECT_COLOR_BIT : aspect_flags[i],
                                     .mipLevel = 0,
                                     .baseArrayLayer = 0,
                                     .layerCount = 1
                                 },
                                 .imageOffset = {
                                     .x = area->x / block_width,
                                     .y = area->y / block_height,
                                     .z = 0
                                 },
                                 .imageExtent = {
                                     .width = layout.width / block_width,
                                     .height = layout.height / block_height,
                                     .depth = 1
                                 }
                             };
    }

  vkCmdCopyBufferToImage (state->vk_command_buffer,
                          sit_vulkan_buffer_get_vk_buffer (SIT_VULKAN_BUFFER (*buffer)),
                          sit_vulkan_image_get_vk_image (image),
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                          n_planes,
                          buffer_image_copy);

  return op->next;
}

static SitGpuOp *
sit_gpu_upload_op_vk_command (SitGpuOp              *op,
                              SitGpuFrame           *frame,
                              SitVulkanCommandState *state,
                              SitVulkanImage        *image,
                              void                 (* draw_func) (SitGpuOp *, guchar *, const SitMemoryLayout *),
                              SitGpuBuffer         **buffer)
{
  SitMemoryLayout layout;
  guchar *data;

  data = sit_vulkan_image_get_data (image, &layout);
  if (data)
    {
      draw_func (op, data, &layout);

      *buffer = NULL;

      return op->next;
    }

  return sit_gpu_upload_op_vk_command_with_area (op,
                                                 frame,
                                                 state,
                                                 image,
                                                 &(cairo_rectangle_int_t) {
                                                     0, 0,
                                                     sit_gpu_image_get_width (SIT_GPU_IMAGE (image)),
                                                     sit_gpu_image_get_height (SIT_GPU_IMAGE (image)),
                                                 },
                                                 draw_func,
                                                 buffer);

}
#endif

typedef struct _SitGpuUploadTextureOp SitGpuUploadTextureOp;

struct _SitGpuUploadTextureOp
{
  SitGpuOp op;

  SitGpuImage *image;
  SitGpuBuffer *buffer;
  SitTexture *texture;
  guint lod_level;
  SitScalingFilter lod_filter;
};

static void
sit_gpu_upload_texture_op_finish (SitGpuOp *op)
{
  SitGpuUploadTextureOp *self = (SitGpuUploadTextureOp *) op;

  g_object_unref (self->image);
  g_clear_object (&self->buffer);
  g_object_unref (self->texture);
}

static void
sit_gpu_upload_texture_op_print (SitGpuOp    *op,
                                 SitGpuFrame *frame,
                                 GString     *string,
                                 guint        indent)
{
  SitGpuUploadTextureOp *self = (SitGpuUploadTextureOp *) op;

  sit_gpu_print_op (string, indent, "upload-texture");
  sit_gpu_print_image (string, self->image);
  if (self->lod_level > 0)
    g_string_append_printf (string, " @%ux %s",
                            1 << self->lod_level,
                            self->lod_filter == SIT_SCALING_FILTER_TRILINEAR ? "linear" : "nearest");
  sit_gpu_print_newline (string);
}

static void
sit_gpu_upload_texture_op_draw (SitGpuOp              *op,
                                guchar                *data,
                                const SitMemoryLayout *layout)
{
  SitGpuUploadTextureOp *self = (SitGpuUploadTextureOp *) op;

  if (self->lod_level == 0)
    {
      sit_texture_do_download (self->texture, data, layout, sit_texture_get_color_state (self->texture));
    }
  else
    {
      SitMemoryLayout bytes_layout;
      GBytes *bytes;
      
      bytes = sit_texture_download_bytes (self->texture, &bytes_layout);
      sit_memory_mipmap (data,
                         layout,
                         g_bytes_get_data (bytes, NULL),
                         &bytes_layout,
                         self->lod_level,
                         self->lod_filter == SIT_SCALING_FILTER_TRILINEAR ? TRUE : FALSE);
      g_bytes_unref (bytes);
    }
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_upload_texture_op_vk_command (SitGpuOp              *op,
                                      SitGpuFrame           *frame,
                                      SitVulkanCommandState *state)
{
  SitGpuUploadTextureOp *self = (SitGpuUploadTextureOp *) op;

  return sit_gpu_upload_op_vk_command (op,
                                       frame,
                                       state,
                                       SIT_VULKAN_IMAGE (self->image),
                                       sit_gpu_upload_texture_op_draw,
                                       &self->buffer);
}
#endif

static SitGpuOp *
sit_gpu_upload_texture_op_gl_command (SitGpuOp          *op,
                                      SitGpuFrame       *frame,
                                      SitGLCommandState *state)
{
  SitGpuUploadTextureOp *self = (SitGpuUploadTextureOp *) op;

  return sit_gpu_upload_op_gl_command (op,
                                       frame,
                                       self->image,
                                       sit_gpu_upload_texture_op_draw);
}

static const SitGpuOpClass SIT_GPU_UPLOAD_TEXTURE_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuUploadTextureOp),
  SIT_GPU_STAGE_UPLOAD,
  sit_gpu_upload_texture_op_finish,
  sit_gpu_upload_texture_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_upload_texture_op_vk_command,
#endif
  sit_gpu_upload_texture_op_gl_command
};

SitGpuImage *
sit_gpu_upload_texture_op_try (SitGpuFrame      *frame,
                               gboolean          with_mipmap,
                               guint             lod_level,
                               SitScalingFilter  lod_filter,
                               SitTexture       *texture)
{
  SitGpuUploadTextureOp *self;
  SitGpuImage *image;
  SitMemoryFormat format;
  SitDebugProfile *profile;

  format = sit_texture_get_format (texture);

  image = sit_gpu_device_create_upload_image (sit_gpu_frame_get_device (frame),
                                              with_mipmap,
                                              lod_level == 0 ? format
                                                             : sit_memory_format_get_mipmap_format (format),
                                              sit_memory_format_alpha (format) == SIT_MEMORY_ALPHA_PREMULTIPLIED
                                              ? SIT_GPU_CONVERSION_NONE
                                              : sit_gpu_color_state_get_conversion (sit_texture_get_color_state (texture)),
                                              (sit_texture_get_width (texture) + (1 << lod_level) - 1) >> lod_level,
                                              (sit_texture_get_height (texture) + (1 << lod_level) - 1) >> lod_level);
  if (image == NULL)
    return NULL;

  if (SIT_RENDER_NOTE_ENABLED (FALLBACK))
    {
      GEnumClass *enum_class = g_type_class_ref (SIT_TYPE_MEMORY_FORMAT);

      if (!SIT_IS_MEMORY_TEXTURE (texture))
        {
          if (SIT_IS_DMABUF_TEXTURE (texture))
            {
              const SitDmabuf *dmabuf = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));
              sit_debug_message ("Unoptimized upload for dmabuf %.4s:%#" G_GINT64_MODIFIER "x",
                                 (char *) &dmabuf->fourcc, dmabuf->modifier);
            }
          else
            {
              sit_debug_message ("Unoptimized upload for %s", G_OBJECT_TYPE_NAME (texture));
            }
        }

      if (sit_texture_get_format (texture) != sit_gpu_image_get_format (image))
        {
          sit_debug_message ("Unsupported format %s, converting on CPU to %s",
                             g_enum_get_value (enum_class, sit_texture_get_format (texture))->value_nick,
                             g_enum_get_value (enum_class, sit_gpu_image_get_format (image))->value_nick);
        }
      if (with_mipmap && !(sit_gpu_image_get_flags (image) & SIT_GPU_IMAGE_CAN_MIPMAP))
        {
          sit_debug_message ("Format %s does not support mipmaps",
                             g_enum_get_value (enum_class, sit_gpu_image_get_format (image))->value_nick);
        }

      g_type_class_unref (enum_class);
    }

  self = (SitGpuUploadTextureOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_UPLOAD_TEXTURE_OP_CLASS);
  profile = sit_gpu_frame_get_profile (frame);
  if (profile)
    {
      profile->self.n_uploads++;
      profile->self.upload_pixels += sit_gpu_image_get_width (image) * sit_gpu_image_get_height (image);
    }

  self->texture = g_object_ref (texture);
  self->lod_level = lod_level;
  self->lod_filter = lod_filter;
  self->image = image;

  return g_object_ref (self->image);
}

typedef struct _SitGpuUploadCairoOp SitGpuUploadCairoOp;

struct _SitGpuUploadCairoOp
{
  SitGpuOp op;

  SitGpuImage *image;
  cairo_rectangle_int_t area;
  graphene_rect_t viewport;
  SitGpuCairoFunc func;
  SitGpuCairoPrintFunc print_func;
  gpointer user_data;
  GDestroyNotify user_destroy;

  SitGpuBuffer *buffer;
};

static void
sit_gpu_upload_cairo_op_finish (SitGpuOp *op)
{
  SitGpuUploadCairoOp *self = (SitGpuUploadCairoOp *) op;

  g_object_unref (self->image);
  if (self->user_destroy)
    self->user_destroy (self->user_data);
  g_clear_object (&self->buffer);
}

static void
sit_gpu_upload_cairo_op_print (SitGpuOp    *op,
                               SitGpuFrame *frame,
                               GString     *string,
                               guint        indent)
{
  SitGpuUploadCairoOp *self = (SitGpuUploadCairoOp *) op;

  sit_gpu_print_op (string, indent, "upload-cairo");
  sit_gpu_print_int_rect (string, &self->area);
  sit_gpu_print_image (string, self->image);
  if (self->print_func)
    self->print_func (self->user_data, string);
  sit_gpu_print_newline (string);
}

static void
sit_gpu_upload_cairo_op_draw (SitGpuOp              *op,
                              guchar                *data,
                              const SitMemoryLayout *layout)
{
  SitGpuUploadCairoOp *self = (SitGpuUploadCairoOp *) op;
  cairo_surface_t *surface;
  float sx, sy;
  cairo_t *cr;

  surface = cairo_image_surface_create_for_data (data,
                                                 CAIRO_FORMAT_ARGB32,
                                                 self->area.width,
                                                 self->area.height,
                                                 layout->planes[0].stride);
  sx = self->area.width / self->viewport.size.width;
  sy = self->area.height / self->viewport.size.height;
  cairo_surface_set_device_scale (surface, sx, sy);
  cairo_surface_set_device_offset (surface, - sx * self->viewport.origin.x,
                                            - sy * self->viewport.origin.y);

  cr = cairo_create (surface);
  cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
  cairo_paint (cr);
  cairo_set_operator (cr, CAIRO_OPERATOR_OVER);

  self->func (self->user_data, cr);

  cairo_destroy (cr);

  cairo_surface_finish (surface);
  cairo_surface_destroy (surface);
}

#ifdef SIT_RENDERING_VULKAN
static SitGpuOp *
sit_gpu_upload_cairo_op_vk_command (SitGpuOp              *op,
                                    SitGpuFrame           *frame,
                                    SitVulkanCommandState *state)
{
  SitGpuUploadCairoOp *self = (SitGpuUploadCairoOp *) op;

  return sit_gpu_upload_op_vk_command_with_area (op,
                                                 frame,
                                                 state,
                                                 SIT_VULKAN_IMAGE (self->image),
                                                 &self->area,
                                                 sit_gpu_upload_cairo_op_draw,
                                                 &self->buffer);
}
#endif

static SitGpuOp *
sit_gpu_upload_cairo_op_gl_command (SitGpuOp          *op,
                                    SitGpuFrame       *frame,
                                    SitGLCommandState *state)
{
  SitGpuUploadCairoOp *self = (SitGpuUploadCairoOp *) op;

  return sit_gpu_upload_op_gl_command_with_area (op,
                                                 frame,
                                                 self->image,
                                                 &self->area,
                                                 sit_gpu_upload_cairo_op_draw);
}

static const SitGpuOpClass SIT_GPU_UPLOAD_CAIRO_OP_CLASS = {
  SIT_GPU_OP_SIZE (SitGpuUploadCairoOp),
  SIT_GPU_STAGE_UPLOAD,
  sit_gpu_upload_cairo_op_finish,
  sit_gpu_upload_cairo_op_print,
#ifdef SIT_RENDERING_VULKAN
  sit_gpu_upload_cairo_op_vk_command,
#endif
  sit_gpu_upload_cairo_op_gl_command
};

SitGpuImage *
sit_gpu_upload_cairo_op (SitGpuFrame           *frame,
                         const graphene_vec2_t *scale,
                         const graphene_rect_t *viewport,
                         SitGpuCairoFunc        func,
                         gpointer               user_data,
                         GDestroyNotify         user_destroy)
{
  SitGpuImage *image;

  image = sit_gpu_device_create_upload_image (sit_gpu_frame_get_device (frame),
                                              FALSE,
                                              SIT_MEMORY_DEFAULT,
                                              sit_gpu_color_state_get_conversion (SIT_COLOR_STATE_SRGB),
                                              ceil (graphene_vec2_get_x (scale) * viewport->size.width),
                                              ceil (graphene_vec2_get_y (scale) * viewport->size.height));
  g_assert (image != NULL);

  sit_gpu_upload_cairo_into_op (frame,
                                image,
                                &(const cairo_rectangle_int_t) {
                                  0, 0,
                                  sit_gpu_image_get_width (image),
                                  sit_gpu_image_get_height (image),
                                },
                                viewport,
                                func,
                                NULL,
                                user_data,
                                user_destroy);

  g_object_unref (image);

  return image;
}

void
sit_gpu_upload_cairo_into_op (SitGpuFrame                 *frame,
                              SitGpuImage                 *image,
                              const cairo_rectangle_int_t *area,
                              const graphene_rect_t       *viewport,
                              SitGpuCairoFunc              func,
                              SitGpuCairoPrintFunc         print_func,
                              gpointer                     user_data,
                              GDestroyNotify               user_destroy)
{
  SitGpuUploadCairoOp *self;
  SitDebugProfile *profile;

  self = (SitGpuUploadCairoOp *) sit_gpu_frame_alloc_op (frame, &SIT_GPU_UPLOAD_CAIRO_OP_CLASS);
  profile = sit_gpu_frame_get_profile (frame);
  if (profile)
    {
      profile->self.n_uploads++;
      profile->self.upload_pixels += area->width * area->height;
    }

  self->image = g_object_ref (image);
  self->area = *area;
  self->viewport = *viewport;
  self->func = func;
  self->print_func = print_func;
  self->user_data = user_data;
  self->user_destroy = user_destroy;
}
