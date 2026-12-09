/* Copyright (C) 2016 Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/render.h>
#include "sit/render/loaders/svg/sitsvgsymbolicprivate.h"

G_BEGIN_DECLS

gboolean    sit_is_svg                              (GBytes        *bytes);
gboolean    sit_can_load_image                      (GBytes        *bytes);
SitTexture *sit_texture_new_from_image_bytes        (GBytes        *bytes,
                                                     double         scale,
                                                     GError       **error);
SitTexture *sit_texture_new_from_svg_bytes          (GBytes        *bytes,
                                                     double         scale,
                                                     gboolean       strict,
                                                     SitRGBA       *colors,
                                                     size_t         n_colors,
                                                     GError       **error);

SitTexture *sit_texture_new_from_filename_with_fg   (const char    *filename,
                                                     gboolean      *only_fg,
                                                     GError       **error);
SitTexture *sit_texture_new_from_resource_with_fg   (const char    *path,
                                                     gboolean      *only_fg);
SitTexture *sit_texture_new_from_stream_with_fg     (GInputStream  *stream,
                                                     gboolean      *only_fg,
                                                     GCancellable  *cancellable,
                                                     GError       **error);
SitTexture *sit_texture_new_from_stream_at_scale    (GInputStream  *stream,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GCancellable  *cancellable,
                                                     GError       **error);
SitTexture *sit_texture_new_from_stream_at_scale_full (GInputStream  *stream,
                                                       int            width,
                                                       int            height,
                                                       gboolean      *only_fg,
                                                       gboolean      *vector,
                                                       GCancellable  *cancellable,
                                                       GError       **error);
SitTexture *sit_texture_new_from_resource_at_scale  (const char    *path,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GError       **error);
SitTexture *sit_texture_new_from_filename_at_scale  (const char    *filename,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GError       **error);

SitTexture *sit_texture_new_from_filename_symbolic  (const char    *path,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GError       **error);
SitTexture *sit_texture_new_from_file_symbolic      (GFile         *file,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GError       **error);
SitTexture *sit_texture_new_from_resource_symbolic  (const char    *path,
                                                     int            width,
                                                     int            height,
                                                     gboolean      *only_fg,
                                                     GError       **error);

void        sit_image_content_init                  (void);
const char * const *
            sit_image_get_mime_types                (void);

G_END_DECLS
