/* sitdmabufegl.c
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

#include "sitdmabufeglprivate.h"

#include "sitdmabufformatsbuilderprivate.h"
#include "sitdmabufformatsprivate.h"
#include "sitdisplaydebugprivate.h"
#include "sitdmabuffourccprivate.h"
#include "sitdmabuftextureprivate.h"
#include "sitmemoryformatprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitglcontextprivate.h"
#include "sittexturedownloader.h"

#include <graphene.h>

#if defined(HAVE_DMABUF) && defined (HAVE_EGL)

/* A dmabuf downloader implementation that downloads buffers via
 * sit_renderer_render_texture + GL texture download.
 */

static gboolean
sit_dmabuf_egl_downloader_collect_formats (SitDisplay                *display,
                                           SitDmabufFormatsBuilder   *formats,
                                           SitDmabufFormatsBuilder   *internal,
                                           SitDmabufFormatsBuilder   *external)
{
  SitGLContext *context = sit_display_get_gl_context (display);
  EGLDisplay egl_display = sit_display_get_egl_display (display);
  int num_fourccs;
  int *fourccs;
  guint64 *modifiers;
  unsigned int *external_only;
  int n_mods;

  if (egl_display == EGL_NO_DISPLAY ||
      !display->have_egl_dma_buf_import)
    return FALSE;

  sit_gl_context_make_current (context);

  eglQueryDmaBufFormatsEXT (egl_display, 0, NULL, &num_fourccs);
  fourccs = g_new (int, num_fourccs);
  eglQueryDmaBufFormatsEXT (egl_display, num_fourccs, fourccs, &num_fourccs);

  n_mods = 80;
  modifiers = g_new0 (guint64, n_mods);
  external_only = g_new0 (unsigned int, n_mods);

  for (int i = 0; i < num_fourccs; i++)
    {
      int num_modifiers;
      gboolean all_external;

      eglQueryDmaBufModifiersEXT (egl_display,
                                  fourccs[i],
                                  0,
                                  NULL,
                                  NULL,
                                  &num_modifiers);

      if (num_modifiers > n_mods)
        {
          n_mods = num_modifiers;
          modifiers = g_renew (guint64, modifiers, n_mods);
          external_only = g_renew (unsigned int, external_only, n_mods);
        }

      eglQueryDmaBufModifiersEXT (egl_display,
                                  fourccs[i],
                                  num_modifiers,
                                  modifiers,
                                  external_only,
                                  &num_modifiers);

      all_external = TRUE;

      for (int j = 0; j < num_modifiers; j++)
        {
          SitMemoryFormat format;
          gboolean is_yuv;

          if (external_only[j])
            {
              sit_dmabuf_formats_builder_add_format (external, fourccs[i], modifiers[j]);
            }
          else
            {
              sit_dmabuf_formats_builder_add_format (internal, fourccs[i], modifiers[j]);
              all_external = FALSE;
            }

          if (modifiers[j] == DRM_FORMAT_MOD_LINEAR)
            {
              /* All linear formats we support are already advertised by the mmap downloader. */
              SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                                 "Skipping EGL %sdmabuf format %.4s::0000000000000000 because we don't advertise linear formats",
                                 external_only[j] ? "external " : "",
                                 (char *) &fourccs[i]);
            }
          else if (external_only[j] && !sit_gl_context_get_use_es (context))
            {
              SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                                 "Skipping EGL external dmabuf format %.4s::%016" G_GINT64_MODIFIER "x because only GLES can use them",
                                 (char *) &fourccs[i],
                                 modifiers[j]);
            }
           else if (!sit_memory_format_find_by_dmabuf_fourcc (fourccs[i],
                                                              TRUE,
                                                              &format,
                                                              &is_yuv))
            {
              SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                                 "Skipping EGL %sdmabuf format %.4s::%016" G_GINT64_MODIFIER "x because the format is unsupported",
                                 external_only[j] ? "external " : "",
                                 (char *) &fourccs[i],
                                 modifiers[j]);
            }
          else
            {
              SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                                 "EGL advertises %sdmabuf format %.4s::%016" G_GINT64_MODIFIER "x as %s%s",
                                 external_only[j] ? "external " : "",
                                 (char *) &fourccs[i],
                                 modifiers[j],
                                 sit_memory_format_get_name (format),
                                 is_yuv ? " (YUV)" : "");

              sit_dmabuf_formats_builder_add_format (formats, fourccs[i], modifiers[j]);
            }
        }

      /* Accept implicit modifiers as long as we accept the format at all.
       * This is a bit of a crapshot, but unfortunately needed for a bunch
       * of drivers.
       *
       * As an extra wrinkle, treat the implicit modifier as 'external only'
       * if all formats with the same fourcc are 'external only'.
       */
      if (!all_external || sit_gl_context_get_use_es (context))
        sit_dmabuf_formats_builder_add_format (formats, fourccs[i], DRM_FORMAT_MOD_INVALID);
      if (!all_external)
        sit_dmabuf_formats_builder_add_format (internal, fourccs[i], DRM_FORMAT_MOD_INVALID);
    }

  g_free (modifiers);
  g_free (external_only);
  g_free (fourccs);

  return TRUE;
}

static void
sit_dmabuf_egl_downloader_add_multiplane_format (SitDisplay              *display,
                                                 SitDmabufFormats        *formats,
                                                 SitMemoryFormat          mf,
                                                 SitDmabufFormatsBuilder *advertise)
{
  const SitDmabufFormat *all;
  gsize i, n;
  guint fourcc, fourcc0, fourcc1, fourcc2;

  all = sit_dmabuf_formats_peek_formats (formats);
  n = sit_dmabuf_formats_get_n_formats (formats);

  fourcc0 = sit_memory_format_get_dmabuf_shader_fourcc (mf, 0);
  if (fourcc0 == 0)
    return;

  fourcc1 = sit_memory_format_get_dmabuf_shader_fourcc (mf, 1);
  fourcc2 = sit_memory_format_get_dmabuf_shader_fourcc (mf, 2);

  /* iterate over all modifiers */
  for (i = 0; i < n; i++)
    {
      if (all[i].fourcc != fourcc0)
        continue;

      if (all[i].modifier == DRM_FORMAT_MOD_LINEAR)
        continue;

      if (!sit_dmabuf_formats_contains (formats, fourcc1, all[i].modifier))
        continue;

      if (fourcc2 != 0 && !sit_dmabuf_formats_contains (formats, fourcc2, all[i].modifier))
        continue;

      fourcc = sit_memory_format_get_dmabuf_rgb_fourcc (mf);
      if (fourcc != 0)
        {
          SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                             "EGL advertises multiplane dmabuf format %.4s::%016" G_GINT64_MODIFIER "x as %s",
                             (char *) &fourcc,
                             all[i].modifier,
                             sit_memory_format_get_name (mf));
          sit_dmabuf_formats_builder_add_format (advertise, fourcc, all[i].modifier);
        }
      fourcc = sit_memory_format_get_dmabuf_yuv_fourcc (mf);
      if (fourcc != 0)
        {
          SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                             "EGL advertises multiplane dmabuf format %.4s::%016" G_GINT64_MODIFIER "x as %s (YUV)",
                             (char *) &fourcc,
                             all[i].modifier,
                             sit_memory_format_get_name (mf));
          sit_dmabuf_formats_builder_add_format (advertise, fourcc, all[i].modifier);
        }
    }
}

static void
sit_dmabuf_egl_downloader_create_multiplane_formats (SitDisplay              *display,
                                                     SitDmabufFormats        *formats,
                                                     SitDmabufFormatsBuilder *advertise)
{
  SitMemoryFormat mf;

  for (mf = 0; mf < SIT_MEMORY_N_FORMATS; mf++)
    {
      switch (sit_memory_format_get_default_shader_op (mf))
        {
        case SIT_SHADER_DEFAULT:
        case SIT_SHADER_STRAIGHT:
          break;
        case SIT_SHADER_2_PLANES:
        case SIT_SHADER_3_PLANES:
        case SIT_SHADER_3_PLANES_10BIT_LSB:
        case SIT_SHADER_3_PLANES_12BIT_LSB:
          sit_dmabuf_egl_downloader_add_multiplane_format (display,
                                                           formats,
                                                           mf,
                                                           advertise);
          break;
        default:
          g_assert_not_reached ();
          break;
        }
    }
}

static EGLImage
sit_dmabuf_egl_create_image (SitDisplay      *display,
                             int              width,
                             int              height,
                             const SitDmabuf *dmabuf,
                             EGLint           color_space_hint,
                             EGLint           range_hint)
{
  EGLDisplay egl_display = sit_display_get_egl_display (display);
  EGLint attribs[64];
  int i;
  EGLImage image;

  g_return_val_if_fail (width > 0, 0);
  g_return_val_if_fail (height > 0, 0);
  g_return_val_if_fail (1 <= dmabuf->n_planes && dmabuf->n_planes <= 4, 0);

  if (egl_display == EGL_NO_DISPLAY || !display->have_egl_dma_buf_import)
    {
      SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                         "Can't import dmabufs into GL, missing EGL or EGL_EXT_image_dma_buf_import_modifiers");
      return EGL_NO_IMAGE;
    }

  SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                     "Importing dmabuf (format: %.4s:%#" G_GINT64_MODIFIER "x, planes: %u) into GL",
                     (char *) &dmabuf->fourcc, dmabuf->modifier, dmabuf->n_planes);

  i = 0;
  attribs[i++] = EGL_IMAGE_PRESERVED_KHR;
  attribs[i++] = EGL_TRUE;
  attribs[i++] = EGL_WIDTH;
  attribs[i++] = width;
  attribs[i++] = EGL_HEIGHT;
  attribs[i++] = height;
  attribs[i++] = EGL_LINUX_DRM_FOURCC_EXT;
  attribs[i++] = dmabuf->fourcc;
  if (color_space_hint)
    {
      attribs[i++] = EGL_YUV_COLOR_SPACE_HINT_EXT;
      attribs[i++] = color_space_hint;
    }
  if (range_hint)
    {
      attribs[i++] = EGL_SAMPLE_RANGE_HINT_EXT;
      attribs[i++] = range_hint;
    }

#define ADD_PLANE(plane) \
  { \
    if (dmabuf->modifier != DRM_FORMAT_MOD_INVALID) \
      { \
        attribs[i++] = EGL_DMA_BUF_PLANE## plane ##_MODIFIER_LO_EXT; \
        attribs[i++] = dmabuf->modifier & 0xFFFFFFFF; \
        attribs[i++] = EGL_DMA_BUF_PLANE## plane ## _MODIFIER_HI_EXT; \
        attribs[i++] = dmabuf->modifier >> 32; \
      } \
    if (dmabuf->planes[plane].fd != -1) \
      { \
        attribs[i++] = EGL_DMA_BUF_PLANE## plane ##_FD_EXT; \
        attribs[i++] = dmabuf->planes[plane].fd; \
      } \
    attribs[i++] = EGL_DMA_BUF_PLANE## plane ##_PITCH_EXT; \
    attribs[i++] = dmabuf->planes[plane].stride; \
    attribs[i++] = EGL_DMA_BUF_PLANE## plane ##_OFFSET_EXT; \
    attribs[i++] = dmabuf->planes[plane].offset; \
  }

  ADD_PLANE (0);

  if (dmabuf->n_planes > 1) ADD_PLANE (1);
  if (dmabuf->n_planes > 2) ADD_PLANE (2);
  if (dmabuf->n_planes > 3) ADD_PLANE (3);

  attribs[i++] = EGL_NONE;
  g_assert (i < G_N_ELEMENTS (attribs));

  image = eglCreateImageKHR (egl_display,
                             EGL_NO_CONTEXT,
                             EGL_LINUX_DMA_BUF_EXT,
                             (EGLClientBuffer)NULL,
                             attribs);

  if (image == EGL_NO_IMAGE)
    {
      SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                         "Creating EGLImage for dmabuf failed: %#x",
                         eglGetError ());
    }

  return image;
}

guint
sit_dmabuf_egl_import_dmabuf (SitGLContext    *context,
                              int              width,
                              int              height,
                              const SitDmabuf *dmabuf,
                              EGLint           color_space_hint,
                              EGLint           range_hint,
                              gboolean        *external)
{
  SitDisplay *display = sit_gl_context_get_display (context);
  EGLImage image;
  guint texture_id;
  int target;

  sit_dmabuf_egl_init (display);

  if (sit_dmabuf_formats_contains (display->egl_internal_formats, dmabuf->fourcc, dmabuf->modifier))
    {
      target = GL_TEXTURE_2D;
    }
  else
    {
      /* This is the opportunistic path.
       * We hit it both for drivers that do not support modifiers as well as for dmabufs
       * that the driver did not explicitly advertise. */
      if (sit_gl_context_get_use_es (context))
        target = GL_TEXTURE_EXTERNAL_OES;
      else if (sit_dmabuf_formats_contains (display->egl_external_formats, dmabuf->fourcc, dmabuf->modifier))
        return 0; /* GL can't handle external only formats and drivers often fail to reject them */
      else
        target = GL_TEXTURE_2D;
    }

  image = sit_dmabuf_egl_create_image (display,
                                       width,
                                       height,
                                       dmabuf,
                                       color_space_hint,
                                       range_hint);
  if (image == EGL_NO_IMAGE)
    {
      SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                         "Import of %dx%d %.4s:%#" G_GINT64_MODIFIER "x dmabuf failed",
                         width, height,
                         (char *) &dmabuf->fourcc, dmabuf->modifier);
      return 0;
    }

  glGenTextures (1, &texture_id);
  glBindTexture (target, texture_id);
  glEGLImageTargetTexture2DOES (target, image);
  glTexParameteri (target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri (target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  eglDestroyImageKHR (sit_display_get_egl_display (display), image);

  SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                     "Imported %dx%d %.4s:%#" G_GINT64_MODIFIER "x dmabuf as %s texture",
                     width, height,
                     (char *) &dmabuf->fourcc, dmabuf->modifier,
                     target == GL_TEXTURE_EXTERNAL_OES ? "GL_TEXTURE_EXTERNAL_OES" : "GL_TEXTURE_2D");

  *external = target == GL_TEXTURE_EXTERNAL_OES;
  return texture_id;
}

gsize
sit_dmabuf_egl_import_dmabuf_multiplane (SitGLContext    *context,
                                         int              width,
                                         int              height,
                                         const SitDmabuf *dmabuf,
                                         guint            out_tex_id[3])
{
  SitDisplay *display = sit_gl_context_get_display (context);
  gsize i, n;
  guint32 fourcc;
  SitMemoryFormat format;
  gboolean ignored_is_yuv;
  EGLImage images[3];

  sit_dmabuf_egl_init (display);

  if (!sit_memory_format_find_by_dmabuf_fourcc (dmabuf->fourcc, TRUE, &format, &ignored_is_yuv))
    return 0;

  n = sit_shader_op_get_n_shaders (sit_memory_format_get_default_shader_op (format));

  for (i = 0; i < n; i++)
    {
      gsize plane, width_subsample, height_subsample, ignored_bpp;

      plane = sit_memory_format_get_shader_plane (format,
                                                  i,
                                                  &width_subsample,
                                                  &height_subsample,
                                                  &ignored_bpp);
      fourcc = sit_memory_format_get_dmabuf_shader_fourcc (format, i);
      if (fourcc == 0)
        break;
      if (!sit_dmabuf_formats_contains (display->egl_internal_formats, fourcc, dmabuf->modifier))
        break;

      images[i] = sit_dmabuf_egl_create_image (display,
                                               width / width_subsample,
                                               height / height_subsample,
                                               &(SitDmabuf) {
                                                   .fourcc = fourcc,
                                                   .modifier = dmabuf->modifier,
                                                   .n_planes = 1,
                                                   .planes = {
                                                       {
                                                         .fd = dmabuf->planes[plane].fd,
                                                         .stride = dmabuf->planes[plane].stride,
                                                         .offset = dmabuf->planes[plane].offset,
                                                       }
                                                   }
                                               },
                                               0, 0);
      if (images[i] == EGL_NO_IMAGE)
        break;
    }

  if (i < n)
    {
      gsize j;
      for (j = 0; j < i; j++)
        eglDestroyImageKHR (sit_display_get_egl_display (display), images[j]);
      return 0;
    }

  glGenTextures (n, out_tex_id);
  for (i = 0; i < n; i++)
    {
      glBindTexture (GL_TEXTURE_2D, out_tex_id[i]);
      glEGLImageTargetTexture2DOES (GL_TEXTURE_2D, images[i]);
      glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

      eglDestroyImageKHR (sit_display_get_egl_display (display), images[i]);
    }

  SIT_DISPLAY_NOTE_FOR (display, DMABUF,
                     "Imported %dx%d %.4s:%#" G_GINT64_MODIFIER "x dmabuf as multiplane texture with %zu planes",
                     width, height,
                     (char *) &dmabuf->fourcc, dmabuf->modifier,
                     n);

  return n;
}

#endif  /* HAVE_DMABUF && HAVE_EGL */

/* Hack. We don't include sit/render.h here to avoid a build order problem
 * with the generated header sitrenderenumtypes.h, so we need to hack around
 * a bit to access the sit api we need.
 */

typedef struct _SitRenderer SitRenderer;

extern SitRenderer *   sit_gl_renderer_new                      (void);
extern gboolean        sit_renderer_realize_for_display         (SitRenderer  *renderer,
                                                                 SitDisplay   *display,
                                                                 GError      **error);

void
sit_dmabuf_egl_init (SitDisplay *display)
{
#if defined (HAVE_DMABUF) && defined (HAVE_EGL)
  SitDmabufFormatsBuilder *formats, *internal, *external;
  gboolean retval = FALSE;
  GError *error = NULL;
  SitRenderer *renderer;
  SitGLContext *previous;

  if (display->egl_dmabuf_formats != NULL)
    return;

  if (!sit_has_feature (SIT_FEATURE_DMABUF) ||
      !sit_display_prepare_gl (display, NULL))
    {
      return;
    }

  formats = sit_dmabuf_formats_builder_new ();
  internal = sit_dmabuf_formats_builder_new ();
  external = sit_dmabuf_formats_builder_new ();

  previous = sit_gl_context_get_current ();
  if (previous)
    g_object_ref (previous);

  retval = sit_dmabuf_egl_downloader_collect_formats (display, formats, internal, external);

  display->egl_internal_formats = sit_dmabuf_formats_builder_free_to_formats (internal);
  display->egl_external_formats = sit_dmabuf_formats_builder_free_to_formats (external);

  sit_dmabuf_egl_downloader_create_multiplane_formats (display,
                                                       display->egl_internal_formats,
                                                       formats);

  display->egl_dmabuf_formats = sit_dmabuf_formats_builder_free_to_formats (formats);

  if (!retval)
    {
      if (previous)
        {
          sit_gl_context_make_current (previous);
          g_object_unref (previous);
        }
      return;
    }

  renderer = sit_gl_renderer_new ();

  if (!sit_renderer_realize_for_display (renderer, display, &error))
    {
      g_warning ("Failed to realize GL renderer: %s", error->message);
      g_error_free (error);
      g_object_unref (renderer);
      if (previous)
        {
          sit_gl_context_make_current (previous);
          g_object_unref (previous);
        }
      return;
    }

  if (previous)
    {
      sit_gl_context_make_current (previous);
      g_object_unref (previous);
    }

  display->egl_downloader = SIT_DMABUF_DOWNLOADER (renderer);

#endif
}

