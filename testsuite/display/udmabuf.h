#pragma once

#include <sit/sit.h>

#define UDMABUF_STRIDE_ALIGN 256U

gboolean        udmabuf_initialize              (GError        **error);

SitTexture *    udmabuf_texture_new             (gsize           width,
                                                 gsize           height,
                                                 guint           fourcc,
                                                 SitColorState  *color_state,
                                                 gboolean        premultiplied,
                                                 GBytes         *bytes,
                                                 gsize           stride,
                                                 GError        **error);

SitTexture *    udmabuf_texture_from_texture    (SitTexture     *texture,
                                                 GError        **error);
