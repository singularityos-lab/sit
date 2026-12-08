/* SPDX-License-Identifier: LGPL-2.1-or-later */

#pragma once

#include "gdkloaderprivate.h"

GdkTexture *gdk_load_gif (GBytes  *bytes,
                          GError **error);

static inline gboolean
gdk_is_gif (GBytes *bytes)
{
  return gdk_loader_has_prefix (bytes, 0, "GIF87a", 6) ||
         gdk_loader_has_prefix (bytes, 0, "GIF89a", 6);
}
