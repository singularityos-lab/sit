/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "gdkloaderprivate.h"

#include <glib/gi18n-lib.h>
#include "gdkcolorstateprivate.h"
#include "gdkmemorytexturebuilder.h"

#define GDK_LOADER_MAX_PIXELS (G_MAXINT / 4)

guchar *
gdk_loader_alloc_rgba8 (guint    width,
                        guint    height,
                        GError **error)
{
  guchar *data;

  if (width == 0 || height == 0)
    {
      g_set_error_literal (error,
                           GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_CORRUPT_IMAGE,
                           _("Image has no pixels"));
      return NULL;
    }

  if ((guint64) width * height > GDK_LOADER_MAX_PIXELS)
    data = NULL;
  else
    data = g_try_malloc0_n ((gsize) width * height, 4);

  if (data == NULL)
    g_set_error (error,
                 GDK_TEXTURE_ERROR, GDK_TEXTURE_ERROR_TOO_LARGE,
                 _("Not enough memory for image size %ux%u"), width, height);

  return data;
}

GdkTexture *
gdk_loader_texture_new_rgba8 (guchar   *data,
                              guint     width,
                              guint     height,
                              gboolean  has_alpha)
{
  GdkMemoryTextureBuilder *builder;
  GdkTexture *texture;
  GBytes *bytes;

  bytes = g_bytes_new_take (data, (gsize) width * height * 4);

  builder = gdk_memory_texture_builder_new ();
  gdk_memory_texture_builder_set_bytes (builder, bytes);
  gdk_memory_texture_builder_set_stride (builder, (gsize) width * 4);
  gdk_memory_texture_builder_set_width (builder, width);
  gdk_memory_texture_builder_set_height (builder, height);
  gdk_memory_texture_builder_set_format (builder,
                                         has_alpha ? GDK_MEMORY_R8G8B8A8
                                                   : GDK_MEMORY_R8G8B8X8);
  gdk_memory_texture_builder_set_color_state (builder, GDK_COLOR_STATE_SRGB);

  texture = gdk_memory_texture_builder_build (builder);

  g_object_unref (builder);
  g_bytes_unref (bytes);

  return texture;
}
