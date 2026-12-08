/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "gdkloaderprivate.h"

GdkTexture *gdk_load_webp (GBytes  *bytes,
                           GError **error);

static inline gboolean
gdk_is_webp (GBytes *bytes)
{
  return gdk_loader_has_prefix (bytes, 0, "RIFF", 4) &&
         gdk_loader_has_prefix (bytes, 8, "WEBP", 4);
}
