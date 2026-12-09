/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sitloaderprivate.h"

SitTexture *sit_load_webp (GBytes  *bytes,
                           GError **error);

static inline gboolean
sit_is_webp (GBytes *bytes)
{
  return sit_loader_has_prefix (bytes, 0, "RIFF", 4) &&
         sit_loader_has_prefix (bytes, 8, "WEBP", 4);
}
