/*
 * Copyright © 2018 Benjamin Otte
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
#include <sit/display/sittexture.h>

G_BEGIN_DECLS

/**
 * SIT_MEMORY_DEFAULT:
 *
 * The default memory format used by SIT.
 *
 * This is the format provided by [method@Sit.Texture.download].
 * It is equal to %CAIRO_FORMAT_ARGB32.
 *
 * Be aware that unlike the `SitMemoryFormat` values, this format
 * is different for different endianness.
 */
#if G_BYTE_ORDER == G_LITTLE_ENDIAN
#define SIT_MEMORY_DEFAULT SIT_MEMORY_B8G8R8A8_PREMULTIPLIED
#elif G_BYTE_ORDER == G_BIG_ENDIAN
#define SIT_MEMORY_DEFAULT SIT_MEMORY_A8R8G8B8_PREMULTIPLIED
#else
#error "Unknown byte order for SIT_MEMORY_DEFAULT"
#endif

#define SIT_TYPE_MEMORY_TEXTURE (sit_memory_texture_get_type ())

#define SIT_MEMORY_TEXTURE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_MEMORY_TEXTURE, SitMemoryTexture))
#define SIT_IS_MEMORY_TEXTURE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_MEMORY_TEXTURE))

typedef struct _SitMemoryTexture        SitMemoryTexture;
typedef struct _SitMemoryTextureClass   SitMemoryTextureClass;

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitMemoryTexture, g_object_unref)


SIT_AVAILABLE_IN_ALL
GType                   sit_memory_texture_get_type         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitTexture *            sit_memory_texture_new              (int                width,
                                                             int                height,
                                                             SitMemoryFormat    format,
                                                             GBytes            *bytes,
                                                             gsize              stride);


G_END_DECLS

