/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sitloaderprivate.h"

SitTexture *sit_load_ico (GBytes  *bytes,
                          GError **error);

static inline gboolean
sit_is_ico (GBytes *bytes)
{
  gsize size;
  const guchar *data = g_bytes_get_data (bytes, &size);

  return size >= 22 &&
         data[0] == 0 && data[1] == 0 &&
         (data[2] == 1 || data[2] == 2) && data[3] == 0 &&
         (data[4] != 0 || data[5] != 0) &&
         data[9] == 0;
}
