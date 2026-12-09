/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "sitloaderprivate.h"

SitTexture *sit_load_xpm (GBytes  *bytes,
                          GError **error);

static inline gboolean
sit_is_xpm (GBytes *bytes)
{
  return sit_loader_has_prefix (bytes, 0, "/* XPM */", 9) ||
         sit_loader_has_prefix (bytes, 0, "! XPM2", 6);
}
