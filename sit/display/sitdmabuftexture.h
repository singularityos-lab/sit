/* sitdmabuftexture.h
 *
 * Copyright 2023 Red Hat, Inc.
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
#include <sit/display/sittexture.h>

G_BEGIN_DECLS

#define SIT_TYPE_DMABUF_TEXTURE (sit_dmabuf_texture_get_type ())

#define SIT_DMABUF_TEXTURE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_DMABUF_TEXTURE, SitDmabufTexture))
#define SIT_IS_DMABUF_TEXTURE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_DMABUF_TEXTURE))

#define SIT_DMABUF_ERROR       (sit_dmabuf_error_quark ())

typedef struct _SitDmabufTextureClass       SitDmabufTextureClass;

SIT_AVAILABLE_IN_4_14
GType                   sit_dmabuf_texture_get_type                (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_14
GQuark                  sit_dmabuf_error_quark                     (void) G_GNUC_CONST;

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDmabufTexture, g_object_unref)

G_END_DECLS
