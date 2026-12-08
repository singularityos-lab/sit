/*
 * Copyright © 2024 Benjamin Otte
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

#define SIT_TYPE_MEMORY_TEXTURE_BUILDER (sit_memory_texture_builder_get_type ())
SIT_AVAILABLE_IN_4_16
SIT_DECLARE_INTERNAL_TYPE (SitMemoryTextureBuilder, sit_memory_texture_builder, SIT, MEMORY_TEXTURE_BUILDER, GObject)

SIT_AVAILABLE_IN_4_16
SitMemoryTextureBuilder *       sit_memory_texture_builder_new                  (void);

SIT_AVAILABLE_IN_4_16
GBytes *                        sit_memory_texture_builder_get_bytes            (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_bytes            (SitMemoryTextureBuilder        *self,
                                                                                 GBytes                         *bytes);

SIT_AVAILABLE_IN_4_16
gsize                           sit_memory_texture_builder_get_stride           (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_stride           (SitMemoryTextureBuilder        *self,
                                                                                 gsize                           stride);

SIT_AVAILABLE_IN_4_20
gsize                           sit_memory_texture_builder_get_stride_for_plane (SitMemoryTextureBuilder        *self,
                                                                                 unsigned int                    plane) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_20
void                            sit_memory_texture_builder_set_stride_for_plane (SitMemoryTextureBuilder        *self,
                                                                                 unsigned int                    plane,
                                                                                 gsize                           stride);

SIT_AVAILABLE_IN_4_20
gsize                           sit_memory_texture_builder_get_offset           (SitMemoryTextureBuilder        *self,
                                                                                 unsigned int                    plane) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_20
void                            sit_memory_texture_builder_set_offset           (SitMemoryTextureBuilder        *self,
                                                                                 unsigned int                    plane,
                                                                                 gsize                           offset);

SIT_AVAILABLE_IN_4_16
int                             sit_memory_texture_builder_get_width            (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_width            (SitMemoryTextureBuilder        *self,
                                                                                 int                             width);

SIT_AVAILABLE_IN_4_16
int                             sit_memory_texture_builder_get_height           (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_height           (SitMemoryTextureBuilder        *self,
                                                                                 int                             height);

SIT_AVAILABLE_IN_4_16
SitMemoryFormat                 sit_memory_texture_builder_get_format           (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_format           (SitMemoryTextureBuilder        *self,
                                                                                 SitMemoryFormat                 format);

SIT_AVAILABLE_IN_4_16
SitColorState *                 sit_memory_texture_builder_get_color_state      (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_color_state      (SitMemoryTextureBuilder        *self,
                                                                                 SitColorState                  *color_state);

SIT_AVAILABLE_IN_4_16
SitTexture *                    sit_memory_texture_builder_get_update_texture   (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_update_texture   (SitMemoryTextureBuilder        *self,
                                                                                 SitTexture                     *texture);

SIT_AVAILABLE_IN_4_16
cairo_region_t *                sit_memory_texture_builder_get_update_region    (SitMemoryTextureBuilder        *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_16
void                            sit_memory_texture_builder_set_update_region    (SitMemoryTextureBuilder        *self,
                                                                                 cairo_region_t                 *region);

SIT_AVAILABLE_IN_4_16
SitTexture *                    sit_memory_texture_builder_build                (SitMemoryTextureBuilder        *self);

G_END_DECLS

