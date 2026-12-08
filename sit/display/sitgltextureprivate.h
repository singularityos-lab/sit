#pragma once

#include "sitgltexture.h"

#include "sitgltexturebuilder.h"
#include "sittextureprivate.h"

G_BEGIN_DECLS

SitTexture *            sit_gl_texture_new_from_builder (SitGLTextureBuilder    *builder,
                                                         GDestroyNotify          destroy,
                                                         gpointer                data);


SitGLContext *          sit_gl_texture_get_context      (SitGLTexture           *self);
guint                   sit_gl_texture_get_id           (SitGLTexture           *self);
gboolean                sit_gl_texture_has_mipmap       (SitGLTexture           *self);
gpointer                sit_gl_texture_get_sync         (SitGLTexture           *self);

G_END_DECLS

