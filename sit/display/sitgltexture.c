/* sitgltexture.c
 *
 * Copyright 2016  Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitgltextureprivate.h"

#include "sitcolorstateprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitglcontextprivate.h"
#include "sitmemoryformatprivate.h"
#include "sitmemorytextureprivate.h"

#include <epoxy/gl.h>

/**
 * SitGLTexture:
 *
 * A `SitTexture` representing a GL texture object.
 */

struct _SitGLTexture {
  SitTexture parent_instance;

  SitGLContext *context;
  guint id;
  gboolean has_mipmap;
  gpointer sync;

  SitTexture *saved;

  GDestroyNotify destroy;
  gpointer data;
};

struct _SitGLTextureClass {
  SitTextureClass parent_class;
};

G_DEFINE_TYPE (SitGLTexture, sit_gl_texture, SIT_TYPE_TEXTURE)

static void
drop_gl_resources (SitGLTexture *self)
{
  if (self->destroy)
    {
      self->destroy (self->data);
      self->destroy = NULL;
      self->data = NULL;
    }

  g_clear_object (&self->context);
  self->id = 0;
}

static void
sit_gl_texture_dispose (GObject *object)
{
  SitGLTexture *self = SIT_GL_TEXTURE (object);

  drop_gl_resources (self);

  g_clear_object (&self->saved);

  G_OBJECT_CLASS (sit_gl_texture_parent_class)->dispose (object);
}

typedef void (* GLFunc) (SitGLTexture *self,
                         SitGLContext *context,
                         gpointer      data);

typedef struct _InvokeData
{
  SitGLTexture *self;
  volatile int spinlock;
  GLFunc func;
  gpointer data;
} InvokeData;

static gboolean
sit_gl_texture_invoke_callback (gpointer data)
{
  InvokeData *invoke = data;
  SitGLContext *context, *previous;

  context = sit_display_get_gl_context (sit_gl_context_get_display (invoke->self->context));

  previous = sit_gl_context_get_current ();

  if (previous)
    g_object_ref (previous);

  sit_gl_context_make_current (context);

  if (invoke->self->sync && context != invoke->self->context)
    glWaitSync (invoke->self->sync, 0, GL_TIMEOUT_IGNORED);

  glBindTexture (GL_TEXTURE_2D, invoke->self->id);

  invoke->func (invoke->self, context, invoke->data);

  g_atomic_int_set (&invoke->spinlock, 1);

  if (previous)
    {
      sit_gl_context_make_current (previous);
      g_object_unref (previous);
    }
  else
    {
      sit_gl_context_clear_current ();
    }

  return FALSE;
}

static void
sit_gl_texture_run (SitGLTexture *self,
                    GLFunc        func,
                    gpointer      data)
{
  InvokeData invoke = { self, 0, func, data };

  g_main_context_invoke (NULL, sit_gl_texture_invoke_callback, &invoke);

  while (g_atomic_int_get (&invoke.spinlock) == 0);
}

typedef struct _Download Download;

struct _Download
{
  guchar *data;
  SitMemoryLayout layout;
  SitColorState *color_state;
};

static void
sit_gl_texture_do_download (SitGLTexture *self,
                            SitGLContext *context,
                            gpointer      download_)
{
  SitTexture *texture = SIT_TEXTURE (self);
  Download *download = download_;

  sit_gl_context_download (context,
                           sit_gl_texture_get_id (self),
                           sit_texture_get_format (texture),
                           sit_texture_get_color_state (texture),
                           download->data,
                           &download->layout,
                           download->color_state);
}
                            
static void
sit_gl_texture_download (SitTexture            *texture,
                         guchar                *data,
                         const SitMemoryLayout *layout,
                         SitColorState         *color_state)
{
  SitGLTexture *self = SIT_GL_TEXTURE (texture);
  Download download;

  if (self->saved)
    {
      sit_texture_do_download (self->saved, data, layout, color_state);
      return;
    }

  download.data = data;
  download.layout = *layout;
  download.color_state = color_state;

  sit_gl_texture_run (self, sit_gl_texture_do_download, &download);
}

static void
sit_gl_texture_class_init (SitGLTextureClass *klass)
{
  SitTextureClass *texture_class = SIT_TEXTURE_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  texture_class->download = sit_gl_texture_download;

  gobject_class->dispose = sit_gl_texture_dispose;
}

static void
sit_gl_texture_init (SitGLTexture *self)
{
}

SitGLContext *
sit_gl_texture_get_context (SitGLTexture *self)
{
  return self->context;
}

guint
sit_gl_texture_get_id (SitGLTexture *self)
{
  return self->id;
}

gboolean
sit_gl_texture_has_mipmap (SitGLTexture *self)
{
  return self->has_mipmap;
}

gpointer
sit_gl_texture_get_sync (SitGLTexture *self)
{
  return self->sync;
}

/**
 * sit_gl_texture_release:
 * @self: a `SitTexture` wrapping a GL texture
 *
 * Releases the GL resources held by a `SitGLTexture`.
 *
 * The texture contents are still available via the
 * [method@Sit.Texture.download] function, after this
 * function has been called.
 */
void
sit_gl_texture_release (SitGLTexture *self)
{
  SitTexture *texture;

  g_return_if_fail (SIT_IS_GL_TEXTURE (self));
  g_return_if_fail (self->saved == NULL);

  texture = SIT_TEXTURE (self);
  self->saved = SIT_TEXTURE (sit_memory_texture_from_texture (texture));

  drop_gl_resources (self);
}

SitTexture *
sit_gl_texture_new_from_builder (SitGLTextureBuilder *builder,
                                 GDestroyNotify       destroy,
                                 gpointer             data)
{
  SitGLTexture *self;
  SitTexture *update_texture;

  self = g_object_new (SIT_TYPE_GL_TEXTURE,
                       "width", sit_gl_texture_builder_get_width (builder),
                       "height", sit_gl_texture_builder_get_height (builder),
                       "color-state", sit_gl_texture_builder_get_color_state (builder),
                       NULL);

  self->context = g_object_ref (sit_gl_texture_builder_get_context (builder));
  self->id = sit_gl_texture_builder_get_id (builder);
  SIT_TEXTURE (self)->format = sit_gl_texture_builder_get_format (builder);
  self->has_mipmap = sit_gl_texture_builder_get_has_mipmap (builder);
  self->sync = sit_gl_texture_builder_get_sync (builder);
  self->destroy = destroy;
  self->data = data;

  update_texture = sit_gl_texture_builder_get_update_texture (builder);
  if (update_texture)
    {
      cairo_region_t *update_region = sit_gl_texture_builder_get_update_region (builder);
      if (update_region)
        {
          update_region = cairo_region_copy (update_region);
          cairo_region_intersect_rectangle (update_region,
                                            &(cairo_rectangle_int_t) {
                                              0, 0,
                                              update_texture->width, update_texture->height
                                            });
          sit_texture_set_diff (SIT_TEXTURE (self), update_texture, update_region);
        }
    }

  return SIT_TEXTURE (self);
}

static void
sit_gl_texture_determine_format (SitGLTexture *self)
{
  SitTexture *texture = SIT_TEXTURE (self);
  SitGLContext *context;
  GLint active_texture;
  GLint internal_format;
  GLint width, height;

  /* Abort if somebody else is GL-ing here... */
  context = sit_gl_context_get_current ();
  if (context == NULL ||
      !sit_gl_context_is_shared (self->context, context) ||
      /* ... or glGetTexLevelParameter() isn't supported */
      !sit_gl_context_check_version (context, NULL, "3.1"))
    {
      texture->format = SIT_MEMORY_DEFAULT;
      self->has_mipmap = FALSE;
      return;
    }

  /* We need to be careful about modifying the GL context, as this is not
   * expected during construction */
  glGetIntegerv (GL_TEXTURE_BINDING_2D, &active_texture);
  glBindTexture (GL_TEXTURE_2D, self->id);

  glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &internal_format);

  switch (internal_format)
  {
    case GL_RGB8:
    case GL_RGB:
      texture->format = SIT_MEMORY_R8G8B8;
      break;

    case GL_RGBA8:
      texture->format = SIT_MEMORY_R8G8B8A8_PREMULTIPLIED;
      break;

    case GL_RGB16:
      texture->format = SIT_MEMORY_R16G16B16;
      break;

    case GL_RGBA16:
      texture->format = SIT_MEMORY_R16G16B16A16_PREMULTIPLIED;
      break;

    case GL_RGB16F:
      texture->format = SIT_MEMORY_R16G16B16_FLOAT;
      break;

    case GL_RGBA16F:
      texture->format = SIT_MEMORY_R16G16B16A16_FLOAT_PREMULTIPLIED;
      break;

    case GL_RGB32F:
      texture->format = SIT_MEMORY_R32G32B32_FLOAT;
      break;

    case GL_RGBA32F:
      texture->format = SIT_MEMORY_R32G32B32A32_FLOAT_PREMULTIPLIED;
      break;

    case GL_RGBA:
      {
        GLint red_size = 0;
        GLint green_size = 0;
        GLint blue_size = 0;
        GLint alpha_size = 0;
        GLint red_type = 0;
        GLint green_type = 0;
        GLint blue_type = 0;
        GLint alpha_type = 0;

        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_RED_TYPE, &red_type);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_GREEN_TYPE, &green_type);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_BLUE_TYPE, &blue_type);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_ALPHA_TYPE, &alpha_type);

        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_RED_SIZE, &red_size);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_GREEN_SIZE, &green_size);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_BLUE_SIZE, &blue_size);
        glGetTexLevelParameteriv (GL_TEXTURE_2D, 0, GL_TEXTURE_ALPHA_SIZE, &alpha_size);

#define CHECK_RGBA(rt,gt,bt,at,rs,gs,bs,as) \
        (red_type == rt && green_type == gt && blue_type == bt && alpha_type == at && \
         red_size == rs && green_size == gs && blue_size == bs && alpha_size == as)

        if (CHECK_RGBA (GL_UNSIGNED_NORMALIZED, GL_UNSIGNED_NORMALIZED, GL_UNSIGNED_NORMALIZED, GL_UNSIGNED_NORMALIZED, 8, 8, 8, 8))
          {
            texture->format = SIT_MEMORY_R8G8B8A8_PREMULTIPLIED;
            break;
          }

#undef CHECK_RGBA
      }

      G_GNUC_FALLTHROUGH;

    default:
      g_warning ("Texture in unexpected format 0x%X (%d). File a bug about adding it to SIT", internal_format, internal_format);
      /* fallback to the dumbest possible format
       * so that even age old GLES can do it */
      texture->format = SIT_MEMORY_R8G8B8A8_PREMULTIPLIED;
      break;
  }

  /* Determine if the texture has a mipmap.
   * We do this here, since it requires binding the texture,
   * and we're already doing that here.
   * GL has no way to directly query 'mipmap completeness' of textures,
   * so we just check that level 1 has the expected size, and assume
   * that means somebody called glGenerateMipmap().
   */
  glGetTexLevelParameteriv (GL_TEXTURE_2D, 1, GL_TEXTURE_WIDTH, &width);
  glGetTexLevelParameteriv (GL_TEXTURE_2D, 1, GL_TEXTURE_HEIGHT, &height);

  self->has_mipmap = width == texture->width / 2 &&
                     height == texture->height / 2;

  /* restore previous state */
  glBindTexture (GL_TEXTURE_2D, active_texture);
}

/**
 * sit_gl_texture_new:
 * @context: a `SitGLContext`
 * @id: the ID of a texture that was created with @context
 * @width: the nominal width of the texture
 * @height: the nominal height of the texture
 * @destroy: a destroy notify that will be called when the GL resources
 *   are released
 * @data: data that gets passed to @destroy
 *
 * Creates a new texture for an existing GL texture.
 *
 * Note that the GL texture must not be modified until @destroy is called,
 * which will happen when the SitTexture object is finalized, or due to
 * an explicit call of [method@Sit.GLTexture.release].
 *
 * Return value: (transfer full) (type SitGLTexture): A newly-created
 *   `SitTexture`
 *
 * Deprecated: 4.12: [class@Sit.GLTextureBuilder] supersedes this function
 *   and provides extended functionality for creating GL textures.
 */
SitTexture *
sit_gl_texture_new (SitGLContext   *context,
                    guint           id,
                    int             width,
                    int             height,
                    GDestroyNotify  destroy,
                    gpointer        data)
{
  SitGLTexture *self;

  g_return_val_if_fail (SIT_IS_GL_CONTEXT (context), NULL);
  g_return_val_if_fail (id != 0, NULL);
  g_return_val_if_fail (width > 0, NULL);
  g_return_val_if_fail (height > 0, NULL);

  self = g_object_new (SIT_TYPE_GL_TEXTURE,
                       "width", width,
                       "height", height,
                       "color-state", SIT_COLOR_STATE_SRGB,
                       NULL);

  self->context = g_object_ref (context);
  self->id = id;
  self->destroy = destroy;
  self->data = data;

  sit_gl_texture_determine_format (self);

  return SIT_TEXTURE (self);
}

