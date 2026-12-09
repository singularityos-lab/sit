#include "config.h"

#include "sitglframeprivate.h"

#include "sitgpuglobalsopprivate.h"
#include "sitgpuopprivate.h"
#include "sitgpushaderopprivate.h"
#include "sitgpuutilsprivate.h"
#include "sitglbufferprivate.h"
#include "sitgldeviceprivate.h"
#include "sitglimageprivate.h"

#include "sitdmabuftextureprivate.h"
#include "sitdmabufeglprivate.h"
#include "sitglcontextprivate.h"
#include "sitgltextureprivate.h"

struct _SitGLFrame
{
  SitGpuFrame parent_instance;

  guint next_texture_slot;
  GLsync sync;

  GHashTable *vaos;
};

struct _SitGLFrameClass
{
  SitGpuFrameClass parent_class;
};

G_DEFINE_TYPE (SitGLFrame, sit_gl_frame, SIT_TYPE_GPU_FRAME)

static gboolean
sit_gl_frame_is_busy (SitGpuFrame *frame)
{
  SitGLFrame *self = SIT_GL_FRAME (frame);

  if (!self->sync)
    return FALSE;

  return glClientWaitSync (self->sync, 0, 0) == GL_TIMEOUT_EXPIRED;
}

static void
sit_gl_frame_wait (SitGpuFrame *frame)
{
  SitGLFrame *self = SIT_GL_FRAME (frame);

  if (!self->sync)
    return;

  glClientWaitSync (self->sync, GL_SYNC_FLUSH_COMMANDS_BIT, G_MAXUINT64);
}

static void
sit_gl_frame_cleanup (SitGpuFrame *frame)
{
  SitGLFrame *self = SIT_GL_FRAME (frame);

  if (self->sync)
    {
      glClientWaitSync (self->sync, GL_SYNC_FLUSH_COMMANDS_BIT, G_MAXUINT64);

      /* can't use g_clear_pointer() on glDeleteSync(), see MR !7294 */
      glDeleteSync (self->sync);
      self->sync = NULL;
    }

  self->next_texture_slot = 0;

  SIT_GPU_FRAME_CLASS (sit_gl_frame_parent_class)->cleanup (frame);
}

static SitGpuImage *
sit_gl_frame_upload_texture (SitGpuFrame  *frame,
                             gboolean      with_mipmap,
                             SitTexture   *texture)
{
  if (SIT_IS_GL_TEXTURE (texture))
    {
      SitGLTexture *gl_texture = SIT_GL_TEXTURE (texture);

      if (sit_gl_context_is_shared (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                    sit_gl_texture_get_context (gl_texture)))
        {
          SitGpuImage *image;
          GLsync sync;

          image = sit_gl_image_new_for_texture (SIT_GL_DEVICE (sit_gpu_frame_get_device (frame)),
                                                texture,
                                                1,
                                                (GLuint[1]) { sit_gl_texture_get_id (gl_texture), },
                                                NULL,
                                                0,
                                                FALSE,
                                                sit_gl_texture_has_mipmap (gl_texture) ? (SIT_GPU_IMAGE_CAN_MIPMAP | SIT_GPU_IMAGE_MIPMAP) : 0,
                                                SIT_GPU_CONVERSION_NONE);

          /* This is a hack, but it works */
          sync = sit_gl_texture_get_sync (gl_texture);
          if (sync)
            glWaitSync (sync, 0, GL_TIMEOUT_IGNORED);

          return image;
        }
    }
#if defined(HAVE_DMABUF) && defined (HAVE_EGL)
  else if (SIT_IS_DMABUF_TEXTURE (texture))
    {
      const SitDmabuf *dmabuf = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));
      SitMemoryFormat format = sit_texture_get_format (texture);
      gboolean external, supported_conversion = TRUE;
      GLuint tex_id[3];
      SitGpuConversion conv;
      EGLint color_space_hint, range_hint;
      gsize n;

      /* First try single-image import */
      if (sit_memory_format_get_dmabuf_yuv_fourcc (format) == dmabuf->fourcc)
        {
          conv = sit_gpu_color_state_get_conversion (sit_texture_get_color_state (texture));

          range_hint = EGL_YUV_NARROW_RANGE_EXT;
          switch (conv)
            {
            case SIT_GPU_CONVERSION_NONE:
            case SIT_GPU_CONVERSION_SRGB:
              SIT_DISPLAY_NOTE (DMABUF, "EGL cannot import YUV dmabufs of colorstate %s",
                         sit_color_state_get_name (sit_texture_get_color_state (texture)));
              /* no hints for these */
              supported_conversion = FALSE;
              break;

            case SIT_GPU_CONVERSION_BT601:
              range_hint = EGL_YUV_FULL_RANGE_EXT;
              G_GNUC_FALLTHROUGH;
            case SIT_GPU_CONVERSION_BT601_NARROW:
              color_space_hint = EGL_ITU_REC601_EXT;
              break;

            case SIT_GPU_CONVERSION_BT709:
              range_hint = EGL_YUV_FULL_RANGE_EXT;
              G_GNUC_FALLTHROUGH;
            case SIT_GPU_CONVERSION_BT709_NARROW:
              color_space_hint = EGL_ITU_REC709_EXT;
              break;

            case SIT_GPU_CONVERSION_BT2020:
              range_hint = EGL_YUV_FULL_RANGE_EXT;
              G_GNUC_FALLTHROUGH;
            case SIT_GPU_CONVERSION_BT2020_NARROW:
              color_space_hint = EGL_ITU_REC2020_EXT;
              break;

            default:
              g_assert_not_reached ();
              supported_conversion = FALSE;
              break;
            }
        }
      else if (sit_memory_format_get_dmabuf_rgb_fourcc (format) == dmabuf->fourcc)
        {
          conv = SIT_GPU_CONVERSION_NONE;
          color_space_hint = 0;
          range_hint = 0;
        }
      else
        {
          supported_conversion = FALSE;
        }

      if (supported_conversion)
        {
          tex_id[0] = sit_dmabuf_egl_import_dmabuf (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                                    sit_texture_get_width (texture),
                                                    sit_texture_get_height (texture),
                                                    dmabuf,
                                                    color_space_hint,
                                                    range_hint,
                                                    &external);
          if (tex_id[0])
            {
              return sit_gl_image_new_for_texture (SIT_GL_DEVICE (sit_gpu_frame_get_device (frame)),
                                                   texture,
                                                   1,
                                                   tex_id,
                                                   NULL,
                                                   0,
                                                   TRUE,
                                                   (external ? SIT_GPU_IMAGE_EXTERNAL : 0),
                                                   conv);
            }
        }

      /* Then try multi-image import */
      n = sit_dmabuf_egl_import_dmabuf_multiplane (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                                   sit_texture_get_width (texture),
                                                   sit_texture_get_height (texture),
                                                   dmabuf,
                                                   tex_id);
      if (n > 0)
        {
          return sit_gl_image_new_for_texture (SIT_GL_DEVICE (sit_gpu_frame_get_device (frame)),
                                               texture,
                                               n,
                                               tex_id,
                                               NULL,
                                               0,
                                               TRUE,
                                               0,
                                               SIT_GPU_CONVERSION_NONE);
        }
    }
#endif  /* HAVE_DMABUF && HAVE_EGL */

  return SIT_GPU_FRAME_CLASS (sit_gl_frame_parent_class)->upload_texture (frame, with_mipmap, texture);
}

static SitGpuBuffer *
sit_gl_frame_create_vertex_buffer (SitGpuFrame *frame,
                                   gsize        size)
{
  SitGLFrame *self = SIT_GL_FRAME (frame);

  /* We could also reassign them all to the new buffer here?
   * Is that faster?
   */
  g_hash_table_remove_all (self->vaos);

  if (sit_gl_context_has_feature (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                  SIT_GL_FEATURE_BUFFER_STORAGE))
    return sit_gl_mapped_buffer_new (GL_ARRAY_BUFFER, size);
  else
    return sit_gl_copied_buffer_new (GL_ARRAY_BUFFER, size);
}

static SitGpuBuffer *
sit_gl_frame_create_globals_buffer (SitGpuFrame *frame,
                                    gsize        size)
{
  if (sit_gl_context_has_feature (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                  SIT_GL_FEATURE_BUFFER_STORAGE))
    return sit_gl_mapped_buffer_new (GL_UNIFORM_BUFFER, size);
  else
    return sit_gl_copied_buffer_new (GL_UNIFORM_BUFFER, size);
}

static SitGpuBuffer *
sit_gl_frame_create_storage_buffer (SitGpuFrame *frame,
                                    gsize        size)
{
  if (sit_gl_context_has_feature (SIT_GL_CONTEXT (sit_gpu_frame_get_context (frame)),
                                  SIT_GL_FEATURE_BUFFER_STORAGE))
    return sit_gl_mapped_buffer_new (GL_UNIFORM_BUFFER, size);
  else
    return sit_gl_copied_buffer_new (GL_UNIFORM_BUFFER, size);
}

static void
sit_gl_frame_write_texture_vertex_data (SitGpuFrame    *self,
                                        guchar         *data,
                                        SitGpuImage   **images,
                                        SitGpuSampler  *samplers,
                                        gsize           n_images)
{
}

static void
sit_gl_frame_submit (SitGpuFrame       *frame,
                     SitRenderPassType  pass_type,
                     SitGpuBuffer      *vertex_buffer,
                     SitGpuBuffer      *globals_buffer,
                     SitGpuOp          *op)
{
  SitGLFrame *self = SIT_GL_FRAME (frame);
  SitGLCommandState state = {
    /* rest is 0 */
    .current_samplers = { SIT_GPU_SAMPLER_N_SAMPLERS, SIT_GPU_SAMPLER_N_SAMPLERS },
    .globals = globals_buffer,
  };

  glEnable (GL_SCISSOR_TEST);

  glDisable (GL_DEPTH_TEST);
  glEnable (GL_BLEND);

  if (vertex_buffer)
    sit_gl_buffer_bind (SIT_GL_BUFFER (vertex_buffer));

  while (op)
    {
      op = sit_gpu_op_gl_command (op, frame, &state);
    }

  self->sync = glFenceSync (GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
}

static void
sit_gl_frame_finalize (GObject *object)
{
  SitGLFrame *self = SIT_GL_FRAME (object);

  g_hash_table_unref (self->vaos);

  G_OBJECT_CLASS (sit_gl_frame_parent_class)->finalize (object);
}

static void
sit_gl_frame_class_init (SitGLFrameClass *klass)
{
  SitGpuFrameClass *gpu_frame_class = SIT_GPU_FRAME_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  gpu_frame_class->is_busy = sit_gl_frame_is_busy;
  gpu_frame_class->wait = sit_gl_frame_wait;
  gpu_frame_class->cleanup = sit_gl_frame_cleanup;
  gpu_frame_class->upload_texture = sit_gl_frame_upload_texture;
  gpu_frame_class->create_vertex_buffer = sit_gl_frame_create_vertex_buffer;
  gpu_frame_class->create_globals_buffer = sit_gl_frame_create_globals_buffer;
  gpu_frame_class->create_storage_buffer = sit_gl_frame_create_storage_buffer;
  gpu_frame_class->write_texture_vertex_data = sit_gl_frame_write_texture_vertex_data;
  gpu_frame_class->submit = sit_gl_frame_submit;

  object_class->finalize = sit_gl_frame_finalize;
}

static void
free_vao (gpointer vao)
{
  glDeleteVertexArrays (1, (GLuint[1]) { GPOINTER_TO_UINT (vao) });
}

static void
sit_gl_frame_init (SitGLFrame *self)
{
  self->vaos = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL, free_vao);
}

void
sit_gl_frame_use_program (SitGLFrame                *self,
                          const SitGpuShaderOpClass *op_class,
                          SitGpuShaderFlags          flags,
                          SitGpuColorStates          color_states,
                          guint32                    variation)
{
  GLuint vao;

  sit_gl_device_use_program (SIT_GL_DEVICE (sit_gpu_frame_get_device (SIT_GPU_FRAME (self))),
                             op_class,
                             flags,
                             color_states,
                             variation);

  vao = GPOINTER_TO_UINT (g_hash_table_lookup (self->vaos, op_class));
  if (vao)
    {
      glBindVertexArray (vao);
      return;
    }
  glGenVertexArrays (1, &vao);
  glBindVertexArray (vao);
  op_class->setup_vao (0);

  g_hash_table_insert (self->vaos, (gpointer) op_class, GUINT_TO_POINTER (vao));
}

