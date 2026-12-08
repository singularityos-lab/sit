/*
 * Copyright © 2023 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_GL_TEXTURE_BUILDER (sit_gl_texture_builder_get_type ())
SIT_AVAILABLE_IN_4_12
SIT_DECLARE_INTERNAL_TYPE (SitGLTextureBuilder, sit_gl_texture_builder, SIT, GL_TEXTURE_BUILDER, GObject)

SIT_AVAILABLE_IN_4_12
SitGLTextureBuilder *   sit_gl_texture_builder_new              (void);

SIT_AVAILABLE_IN_4_12
SitGLContext *          sit_gl_texture_builder_get_context      (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_context      (SitGLTextureBuilder    *self,
                                                                 SitGLContext           *context);

SIT_AVAILABLE_IN_4_12
guint                   sit_gl_texture_builder_get_id           (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_id           (SitGLTextureBuilder    *self,
                                                                 guint                   id);

SIT_AVAILABLE_IN_4_12
int                     sit_gl_texture_builder_get_width        (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_width        (SitGLTextureBuilder    *self,
                                                                 int                     width);

SIT_AVAILABLE_IN_4_12
int                     sit_gl_texture_builder_get_height       (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_height       (SitGLTextureBuilder    *self,
                                                                 int                     height);

SIT_AVAILABLE_IN_4_12
SitMemoryFormat         sit_gl_texture_builder_get_format       (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_format       (SitGLTextureBuilder    *self,
                                                                 SitMemoryFormat         format);

SIT_AVAILABLE_IN_4_12
gboolean                sit_gl_texture_builder_get_has_mipmap   (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_has_mipmap   (SitGLTextureBuilder    *self,
                                                                 gboolean                has_mipmap);

SIT_AVAILABLE_IN_4_12
gpointer                sit_gl_texture_builder_get_sync         (SitGLTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_sync         (SitGLTextureBuilder    *self,
                                                                 gpointer                sync);

SIT_AVAILABLE_IN_4_16
SitColorState *         sit_gl_texture_builder_get_color_state  (SitGLTextureBuilder    *self);
SIT_AVAILABLE_IN_4_16
void                    sit_gl_texture_builder_set_color_state  (SitGLTextureBuilder    *self,
                                                                 SitColorState          *color_state);

SIT_AVAILABLE_IN_4_12
SitTexture *            sit_gl_texture_builder_get_update_texture (SitGLTextureBuilder  *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_update_texture (SitGLTextureBuilder  *self,
                                                                 SitTexture             *texture);

SIT_AVAILABLE_IN_4_12
cairo_region_t *        sit_gl_texture_builder_get_update_region (SitGLTextureBuilder   *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
void                    sit_gl_texture_builder_set_update_region (SitGLTextureBuilder   *self,
                                                                 cairo_region_t         *region);

SIT_AVAILABLE_IN_4_12
SitTexture *            sit_gl_texture_builder_build            (SitGLTextureBuilder    *self,
                                                                 GDestroyNotify          destroy,
                                                                 gpointer                data);

G_END_DECLS

