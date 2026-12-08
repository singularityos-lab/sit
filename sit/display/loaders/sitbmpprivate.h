/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sitloaderprivate.h"

SitTexture *sit_load_bmp (GBytes  *bytes,
                          GError **error);

SitTexture *sit_load_dib (const guchar  *data,
                          gsize          size,
                          gsize          header_offset,
                          gsize          pixel_offset,
                          gboolean       icon,
                          GError       **error);

static inline gboolean
sit_is_bmp (GBytes *bytes)
{
  return sit_loader_has_prefix (bytes, 0, "BM", 2) &&
         g_bytes_get_size (bytes) > 18;
}
