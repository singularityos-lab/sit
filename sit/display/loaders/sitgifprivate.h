/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sitloaderprivate.h"

SitTexture *sit_load_gif (GBytes  *bytes,
                          GError **error);

static inline gboolean
sit_is_gif (GBytes *bytes)
{
  return sit_loader_has_prefix (bytes, 0, "GIF87a", 6) ||
         sit_loader_has_prefix (bytes, 0, "GIF89a", 6);
}
