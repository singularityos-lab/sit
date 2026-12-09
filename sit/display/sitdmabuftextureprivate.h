#pragma once

#include "sitdmabuftexture.h"

#include "sitdmabuftexturebuilder.h"
#include "sitdmabufprivate.h"

G_BEGIN_DECLS

SitTexture *            sit_dmabuf_texture_new_from_builder (SitDmabufTextureBuilder *builder,
                                                             GDestroyNotify           destroy,
                                                             gpointer                 data,
                                                             GError                 **error);

SitDisplay *            sit_dmabuf_texture_get_display      (SitDmabufTexture        *self);
const SitDmabuf *       sit_dmabuf_texture_get_dmabuf       (SitDmabufTexture        *self);

G_END_DECLS

