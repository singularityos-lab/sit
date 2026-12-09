/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "sitloaderprivate.h"

#include <glib/gi18n-lib.h>
#include "sitcolorstateprivate.h"
#include "sitmemorytexturebuilder.h"

#define SIT_LOADER_MAX_PIXELS (G_MAXINT / 4)

guchar *
sit_loader_alloc_rgba8 (guint    width,
                        guint    height,
                        GError **error)
{
  guchar *data;

  if (width == 0 || height == 0)
    {
      g_set_error_literal (error,
                           SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_CORRUPT_IMAGE,
                           _("Image has no pixels"));
      return NULL;
    }

  if ((guint64) width * height > SIT_LOADER_MAX_PIXELS)
    data = NULL;
  else
    data = g_try_malloc0_n ((gsize) width * height, 4);

  if (data == NULL)
    g_set_error (error,
                 SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_TOO_LARGE,
                 _("Not enough memory for image size %ux%u"), width, height);

  return data;
}

SitTexture *
sit_loader_texture_new_rgba8 (guchar   *data,
                              guint     width,
                              guint     height,
                              gboolean  has_alpha)
{
  SitMemoryTextureBuilder *builder;
  SitTexture *texture;
  GBytes *bytes;

  bytes = g_bytes_new_take (data, (gsize) width * height * 4);

  builder = sit_memory_texture_builder_new ();
  sit_memory_texture_builder_set_bytes (builder, bytes);
  sit_memory_texture_builder_set_stride (builder, (gsize) width * 4);
  sit_memory_texture_builder_set_width (builder, width);
  sit_memory_texture_builder_set_height (builder, height);
  sit_memory_texture_builder_set_format (builder,
                                         has_alpha ? SIT_MEMORY_R8G8B8A8
                                                   : SIT_MEMORY_R8G8B8X8);
  sit_memory_texture_builder_set_color_state (builder, SIT_COLOR_STATE_SRGB);

  texture = sit_memory_texture_builder_build (builder);

  g_object_unref (builder);
  g_bytes_unref (bytes);

  return texture;
}
