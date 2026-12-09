/* sitdmabuftexture.c
 *
 * Copyright 2023  Red Hat, Inc.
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

#include "sitdmabuftextureprivate.h"

#include "sitcolorstateprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitdmabufdownloaderprivate.h"
#include "sitdmabufformatsbuilderprivate.h"
#include "sitdmabuffourccprivate.h"
#include "sitdmabufprivate.h"
#include "sitdmabuftexturebuilderprivate.h"
#include "sittextureprivate.h"
#include <sit/display/sitglcontext.h>
#include <sit/display/sitgltexturebuilder.h>
#include <sit/display/sittexturedownloader.h>

/**
 * SitDmabufTexture:
 *
 * A `SitTexture` representing a DMA buffer.
 *
 * To create a `SitDmabufTexture`, use the auxiliary
 * [class@Sit.DmabufTextureBuilder] object.
 *
 * Dma-buf textures can only be created on Linux.
 *
 * Since: 4.14
 */

struct _SitDmabufTexture
{
  SitTexture parent_instance;

  SitDisplay *display;

  SitDmabuf dmabuf;

  GDestroyNotify destroy;
  gpointer data;
};

struct _SitDmabufTextureClass
{
  SitTextureClass parent_class;
};

/**
 * sit_dmabuf_error_quark:
 *
 * Registers an error quark for [class@Sit.DmabufTexture] errors.
 *
 * Returns: the error quark
 **/
G_DEFINE_QUARK (sit-dmabuf-error-quark, sit_dmabuf_error)

G_DEFINE_TYPE (SitDmabufTexture, sit_dmabuf_texture, SIT_TYPE_TEXTURE)

static void
sit_dmabuf_texture_dispose (GObject *object)
{
  SitDmabufTexture *self = SIT_DMABUF_TEXTURE (object);

  if (self->destroy)
    {
      self->destroy (self->data);
      self->destroy = NULL;
    }

  g_clear_object (&self->display);

  G_OBJECT_CLASS (sit_dmabuf_texture_parent_class)->dispose (object);
}

typedef struct _Download Download;

struct _Download
{
  SitDmabufTexture *texture;
  guchar *data;
  SitMemoryLayout layout;
  SitColorState *color_state;
  volatile int spinlock;
};

static gboolean
sit_dmabuf_texture_invoke_callback (gpointer data)
{
  Download *download = data;
  SitDisplay *display = download->texture->display;

  if (display->egl_downloader &&
      sit_dmabuf_downloader_download (display->egl_downloader,
                                      download->texture,
                                      download->data,
                                      &download->layout,
                                      download->color_state))
    {
      /* Successfully downloaded using EGL */
    }
  else if (display->vk_downloader &&
           sit_dmabuf_downloader_download (display->vk_downloader,
                                           download->texture,
                                           download->data,
                                           &download->layout,
                                           download->color_state))
    {
      /* Successfully downloaded using Vulkan */
    }
#ifdef HAVE_DMABUF
  else if (sit_dmabuf_download_mmap (SIT_TEXTURE (download->texture),
                                     download->data,
                                     &download->layout,
                                     download->color_state))
    {
      /* Successfully downloaded using mmap */
    }
#endif
  else
    {
      const SitDmabuf *dmabuf = sit_dmabuf_texture_get_dmabuf (download->texture);

      g_critical ("Failed to download %dx%d dmabuf texture (format %.4s:%#" G_GINT64_MODIFIER "x)",
                  sit_texture_get_width (SIT_TEXTURE (download->texture)),
                  sit_texture_get_height (SIT_TEXTURE (download->texture)),
                  (char *)&(dmabuf->fourcc), dmabuf->modifier);
    }

  g_atomic_int_set (&download->spinlock, 1);
  return FALSE;
}

static void
sit_dmabuf_texture_download (SitTexture            *texture,
                             guchar                *data,
                             const SitMemoryLayout *layout,
                             SitColorState         *color_state)
{
  SitDmabufTexture *self = SIT_DMABUF_TEXTURE (texture);
  Download download = { self, data, *layout, color_state, 0 };

  g_main_context_invoke (NULL, sit_dmabuf_texture_invoke_callback, &download);

  while (g_atomic_int_get (&download.spinlock) == 0);
}

static void
sit_dmabuf_texture_class_init (SitDmabufTextureClass *klass)
{
  SitTextureClass *texture_class = SIT_TEXTURE_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  texture_class->download = sit_dmabuf_texture_download;

  gobject_class->dispose = sit_dmabuf_texture_dispose;
}

static void
sit_dmabuf_texture_init (SitDmabufTexture *self)
{
}

SitDisplay *
sit_dmabuf_texture_get_display (SitDmabufTexture *self)
{
  return self->display;
}

const SitDmabuf *
sit_dmabuf_texture_get_dmabuf (SitDmabufTexture *self)
{
  return &self->dmabuf;
}

SitTexture *
sit_dmabuf_texture_new_from_builder (SitDmabufTextureBuilder *builder,
                                     GDestroyNotify           destroy,
                                     gpointer                 data,
                                     GError                 **error)
{
#ifdef HAVE_DMABUF
  SitDmabufTexture *self;
  SitTexture *update_texture;
  SitDisplay *display;
  SitDmabuf dmabuf;
  SitColorState *color_state;
  int width, height;
  gboolean premultiplied;
  SitMemoryFormat format;
  gboolean is_yuv;

  display = sit_dmabuf_texture_builder_get_display (builder);
  width = sit_dmabuf_texture_builder_get_width (builder);
  height = sit_dmabuf_texture_builder_get_height (builder);
  premultiplied = sit_dmabuf_texture_builder_get_premultiplied (builder);

  if (!sit_dmabuf_sanitize (&dmabuf,
                            width,
                            height,
                            sit_dmabuf_texture_builder_get_dmabuf (builder),
                            error))
    return NULL;

  if (sit_memory_format_find_by_dmabuf_fourcc (dmabuf.fourcc, premultiplied, &format, &is_yuv))
    {
      if (!sit_memory_format_is_block_boundary (format, width, height))
        {
          g_set_error (error,
                       SIT_DMABUF_ERROR, SIT_DMABUF_ERROR_UNSUPPORTED_FORMAT,
                       "Size of %dx%d is not valid for dmabuf format %.4s, must be multiple of %zux%zu",
                       width, height,
                       (char *) &dmabuf.fourcc,
                       sit_memory_format_get_block_width (format),
                       sit_memory_format_get_block_height (format));
          return NULL;
        }
    }
  else
    {
      g_set_error (error,
                   SIT_DMABUF_ERROR, SIT_DMABUF_ERROR_UNSUPPORTED_FORMAT,
                   "Unsupported dmabuf format %.4s",
                   (char *) &dmabuf.fourcc);
      return NULL;
    }

  sit_display_init_dmabuf (display);

  if (!sit_dmabuf_formats_contains (display->dmabuf_formats, dmabuf.fourcc, dmabuf.modifier))
    {
      g_set_error (error,
                   SIT_DMABUF_ERROR, SIT_DMABUF_ERROR_UNSUPPORTED_FORMAT,
                   "Unsupported dmabuf format: %.4s:%#" G_GINT64_MODIFIER "x",
                   (char *) &dmabuf.fourcc, dmabuf.modifier);
      return NULL;
    }

  color_state = sit_dmabuf_texture_builder_get_color_state (builder);
  if (color_state == NULL)
    {
      if (is_yuv)
        color_state = SIT_COLOR_STATE_YUV;
      else
        color_state = SIT_COLOR_STATE_SRGB;
    }

  self = g_object_new (SIT_TYPE_DMABUF_TEXTURE,
                       "width", width,
                       "height", height,
                       "color-state", color_state,
                       NULL);

  g_set_object (&self->display, display);
  SIT_TEXTURE (self)->format = format;
  self->dmabuf = dmabuf;

  SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                     "Creating dmabuf texture, format %.4s:%#" G_GINT64_MODIFIER "x, %s%u planes, memory format %s",
                     (char *) &dmabuf.fourcc, dmabuf.modifier,
                     sit_dmabuf_texture_builder_get_premultiplied (builder) ? " premultiplied, " : "",
                     dmabuf.n_planes,
                     sit_memory_format_get_name (SIT_TEXTURE (self)->format));

  /* Set this only once we know that the texture will be created.
   * Otherwise dispose() will run the callback */
  self->destroy = destroy;
  self->data = data;

  update_texture = sit_dmabuf_texture_builder_get_update_texture (builder);
  if (update_texture)
    {
      cairo_region_t *update_region = sit_dmabuf_texture_builder_get_update_region (builder);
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

#else /* !HAVE_DMABUF */
  g_set_error_literal (error, SIT_DMABUF_ERROR, SIT_DMABUF_ERROR_NOT_AVAILABLE,
                       "dmabuf support disabled at compile-time.");
  return NULL;
#endif
}

