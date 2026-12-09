/* GTK - The GIMP Toolkit
 * Copyright (C) 2023 Benjamin Otte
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

G_BEGIN_DECLS

#define SIT_TYPE_TEXTURE_DOWNLOADER    (sit_texture_downloader_get_type ())

SIT_AVAILABLE_IN_4_10
GType                   sit_texture_downloader_get_type         (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_10
SitTextureDownloader *  sit_texture_downloader_new              (SitTexture                     *texture);

SIT_AVAILABLE_IN_4_10
SitTextureDownloader *  sit_texture_downloader_copy             (const SitTextureDownloader     *self);
SIT_AVAILABLE_IN_4_10
void                    sit_texture_downloader_free             (SitTextureDownloader           *self);


SIT_AVAILABLE_IN_4_10
void                    sit_texture_downloader_set_texture      (SitTextureDownloader           *self,
                                                                 SitTexture                     *texture);
SIT_AVAILABLE_IN_4_10
SitTexture *            sit_texture_downloader_get_texture      (const SitTextureDownloader     *self);
SIT_AVAILABLE_IN_4_10
void                    sit_texture_downloader_set_format       (SitTextureDownloader           *self,
                                                                 SitMemoryFormat                 format);
SIT_AVAILABLE_IN_4_10
SitMemoryFormat         sit_texture_downloader_get_format       (const SitTextureDownloader     *self);
SIT_AVAILABLE_IN_4_16
void                    sit_texture_downloader_set_color_state  (SitTextureDownloader           *self,
                                                                 SitColorState                  *color_state);
SIT_AVAILABLE_IN_4_16
SitColorState *         sit_texture_downloader_get_color_state  (const SitTextureDownloader     *self);


SIT_AVAILABLE_IN_4_10
void                    sit_texture_downloader_download_into    (const SitTextureDownloader     *self,
                                                                 guchar                         *data,
                                                                 gsize                           stride);
SIT_AVAILABLE_IN_4_10
GBytes *                sit_texture_downloader_download_bytes   (const SitTextureDownloader     *self,
                                                                 gsize                          *out_stride);
SIT_AVAILABLE_IN_4_20
GBytes *                sit_texture_downloader_download_bytes_with_planes
                                                                (const SitTextureDownloader     *self,
                                                                 gsize                           out_offsets[4],
                                                                 gsize                           out_strides[4]);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextureDownloader, sit_texture_downloader_free)

G_END_DECLS

