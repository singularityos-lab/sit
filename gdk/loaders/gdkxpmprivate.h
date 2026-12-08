/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "gdkloaderprivate.h"

GdkTexture *gdk_load_xpm (GBytes  *bytes,
                          GError **error);

static inline gboolean
gdk_is_xpm (GBytes *bytes)
{
  return gdk_loader_has_prefix (bytes, 0, "/* XPM */", 9) ||
         gdk_loader_has_prefix (bytes, 0, "! XPM2", 6);
}
