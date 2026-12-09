/*
 * Copyright © 2023 Red Hat, Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DMABUF_TEXTURE_BUILDER (sit_dmabuf_texture_builder_get_type ())
SIT_AVAILABLE_IN_4_14
SIT_DECLARE_INTERNAL_TYPE (SitDmabufTextureBuilder, sit_dmabuf_texture_builder, SIT, DMABUF_TEXTURE_BUILDER, GObject)

SIT_AVAILABLE_IN_4_14
SitDmabufTextureBuilder *sit_dmabuf_texture_builder_new              (void);

SIT_AVAILABLE_IN_4_14
SitDisplay *             sit_dmabuf_texture_builder_get_display      (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_display      (SitDmabufTextureBuilder    *self,
                                                                      SitDisplay                 *display);

SIT_AVAILABLE_IN_4_14
unsigned int             sit_dmabuf_texture_builder_get_width        (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_width        (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                width);

SIT_AVAILABLE_IN_4_14
unsigned int             sit_dmabuf_texture_builder_get_height       (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_height       (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                height);

SIT_AVAILABLE_IN_4_14
guint32                  sit_dmabuf_texture_builder_get_fourcc       (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_fourcc       (SitDmabufTextureBuilder    *self,
                                                                      guint32                     fourcc);

SIT_AVAILABLE_IN_4_14
guint64                  sit_dmabuf_texture_builder_get_modifier     (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_modifier     (SitDmabufTextureBuilder    *self,
                                                                      guint64                     modifier);

SIT_AVAILABLE_IN_4_14
gboolean                 sit_dmabuf_texture_builder_get_premultiplied (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_premultiplied (SitDmabufTextureBuilder    *self,
                                                                       gboolean                    premultiplied);

SIT_AVAILABLE_IN_4_14
unsigned int             sit_dmabuf_texture_builder_get_n_planes     (SitDmabufTextureBuilder    *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_n_planes     (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                n_planes);

SIT_AVAILABLE_IN_4_14
int                      sit_dmabuf_texture_builder_get_fd           (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_fd           (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane,
                                                                      int                         fd);

SIT_AVAILABLE_IN_4_14
unsigned int             sit_dmabuf_texture_builder_get_stride       (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_stride       (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane,
                                                                      unsigned int                stride);

SIT_AVAILABLE_IN_4_14
unsigned int             sit_dmabuf_texture_builder_get_offset       (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_offset       (SitDmabufTextureBuilder    *self,
                                                                      unsigned int                plane,
                                                                      unsigned int                offset);

SIT_AVAILABLE_IN_4_16
SitColorState *          sit_dmabuf_texture_builder_get_color_state    (SitDmabufTextureBuilder  *self);
SIT_AVAILABLE_IN_4_16
void                     sit_dmabuf_texture_builder_set_color_state    (SitDmabufTextureBuilder  *self,
                                                                        SitColorState            *color_state);

SIT_AVAILABLE_IN_4_14
SitTexture *             sit_dmabuf_texture_builder_get_update_texture (SitDmabufTextureBuilder  *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_update_texture (SitDmabufTextureBuilder  *self,
                                                                        SitTexture               *texture);

SIT_AVAILABLE_IN_4_14
cairo_region_t *         sit_dmabuf_texture_builder_get_update_region (SitDmabufTextureBuilder   *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
void                     sit_dmabuf_texture_builder_set_update_region (SitDmabufTextureBuilder   *self,
                                                                       cairo_region_t            *region);

SIT_AVAILABLE_IN_4_14
SitTexture *             sit_dmabuf_texture_builder_build            (SitDmabufTextureBuilder    *self,
                                                                      GDestroyNotify              destroy,
                                                                      gpointer                    data,
                                                                      GError                    **error);

G_END_DECLS

