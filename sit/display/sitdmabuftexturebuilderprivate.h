#pragma once

#include "sitdmabuftexturebuilder.h"
#include "sitdmabufprivate.h"

G_BEGIN_DECLS

const SitDmabuf *       sit_dmabuf_texture_builder_get_dmabuf   (SitDmabufTextureBuilder *self);

void                    sit_dmabuf_texture_builder_set_dmabuf   (SitDmabufTextureBuilder *self,
                                                                 const SitDmabuf         *dmabuf);

G_END_DECLS

