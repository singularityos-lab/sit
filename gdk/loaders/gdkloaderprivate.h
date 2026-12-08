/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "gdktexture.h"

#include <string.h>

GdkTexture *gdk_loader_texture_new_rgba8 (guchar   *data,
                                          guint     width,
                                          guint     height,
                                          gboolean  has_alpha);

guchar     *gdk_loader_alloc_rgba8       (guint     width,
                                          guint     height,
                                          GError  **error);

static inline gboolean
gdk_loader_has_prefix (GBytes     *bytes,
                       gsize       offset,
                       const char *prefix,
                       gsize       length)
{
  gsize size;
  const guchar *data = g_bytes_get_data (bytes, &size);

  return size >= offset + length &&
         memcmp (data + offset, prefix, length) == 0;
}
