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

G_BEGIN_DECLS

#define SIT_TYPE_TEXTURE (sit_texture_get_type ())

#define SIT_TEXTURE(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXTURE, SitTexture))
#define SIT_IS_TEXTURE(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXTURE))

typedef struct _SitTextureClass        SitTextureClass;

#define SIT_TEXTURE_ERROR       (sit_texture_error_quark ())

SIT_AVAILABLE_IN_4_6
GQuark sit_texture_error_quark (void);

/**
 * SitTextureError:
 * @SIT_TEXTURE_ERROR_TOO_LARGE: Not enough memory to handle this image
 * @SIT_TEXTURE_ERROR_CORRUPT_IMAGE: The image data appears corrupted
 * @SIT_TEXTURE_ERROR_UNSUPPORTED_CONTENT: The image contains features
 *   that cannot be loaded
 * @SIT_TEXTURE_ERROR_UNSUPPORTED_FORMAT: The image format is not supported
 *
 * Possible errors that can be returned by `SitTexture` constructors.
 *
 * Since: 4.6
 */
typedef enum
{
  SIT_TEXTURE_ERROR_TOO_LARGE,
  SIT_TEXTURE_ERROR_CORRUPT_IMAGE,
  SIT_TEXTURE_ERROR_UNSUPPORTED_CONTENT,
  SIT_TEXTURE_ERROR_UNSUPPORTED_FORMAT,
} SitTextureError;

SIT_AVAILABLE_IN_ALL
GType                   sit_texture_get_type                   (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitTexture *            sit_texture_new_from_resource          (const char      *resource_path);
SIT_AVAILABLE_IN_ALL
SitTexture *            sit_texture_new_from_file              (GFile           *file,
                                                                GError         **error);
SIT_AVAILABLE_IN_4_6
SitTexture *            sit_texture_new_from_filename          (const char      *path,
                                                                GError         **error);
SIT_AVAILABLE_IN_4_6
SitTexture *            sit_texture_new_from_bytes             (GBytes          *bytes,
                                                                GError         **error);

SIT_AVAILABLE_IN_ALL
int                     sit_texture_get_width                  (SitTexture      *texture) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
int                     sit_texture_get_height                 (SitTexture      *texture) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_10
SitMemoryFormat         sit_texture_get_format                 (SitTexture      *self) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_16
SitColorState *         sit_texture_get_color_state            (SitTexture      *self);

SIT_AVAILABLE_IN_ALL
void                    sit_texture_download                   (SitTexture      *texture,
                                                                guchar          *data,
                                                                gsize            stride);
SIT_AVAILABLE_IN_ALL
gboolean                sit_texture_save_to_png                (SitTexture      *texture,
                                                                const char      *filename);
SIT_AVAILABLE_IN_4_6
GBytes *                sit_texture_save_to_png_bytes          (SitTexture      *texture);
SIT_AVAILABLE_IN_4_6
gboolean                sit_texture_save_to_tiff               (SitTexture      *texture,
                                                                const char      *filename);
SIT_AVAILABLE_IN_4_6
GBytes *                sit_texture_save_to_tiff_bytes         (SitTexture      *texture);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTexture, g_object_unref)

G_END_DECLS

