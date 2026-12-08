/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "gdkloaderprivate.h"

GdkTexture *gdk_load_bmp (GBytes  *bytes,
                          GError **error);

GdkTexture *gdk_load_dib (const guchar  *data,
                          gsize          size,
                          gsize          header_offset,
                          gsize          pixel_offset,
                          gboolean       icon,
                          GError       **error);

static inline gboolean
gdk_is_bmp (GBytes *bytes)
{
  return gdk_loader_has_prefix (bytes, 0, "BM", 2) &&
         g_bytes_get_size (bytes) > 18;
}
