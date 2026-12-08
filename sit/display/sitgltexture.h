/* sittexture.h
 *
 * Copyright 2016  Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitglcontext.h>
#include <sit/display/sittexture.h>

G_BEGIN_DECLS

#define SIT_TYPE_GL_TEXTURE (sit_gl_texture_get_type ())

#define SIT_GL_TEXTURE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GL_TEXTURE, SitGLTexture))
#define SIT_IS_GL_TEXTURE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GL_TEXTURE))

typedef struct _SitGLTexture            SitGLTexture;
typedef struct _SitGLTextureClass       SitGLTextureClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_gl_texture_get_type                (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_12_FOR(SitGLTextureBuilder)
SitTexture *            sit_gl_texture_new                     (SitGLContext    *context,
                                                                guint            id,
                                                                int              width,
                                                                int              height,
                                                                GDestroyNotify   destroy,
                                                                gpointer         data);

SIT_AVAILABLE_IN_ALL
void                    sit_gl_texture_release                 (SitGLTexture    *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGLTexture, g_object_unref)

G_END_DECLS

