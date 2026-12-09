/* GTK - The GIMP Toolkit
 * Copyright (C) 2016 Red Hat, Inc.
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
#include "sit/render/loaders/sitimageloaderprivate.h"

G_BEGIN_DECLS

SitPaintable *sit_paintable_new_from_filename_scaled (const char    *filename,
                                                      double         scale);
SitPaintable *sit_paintable_new_from_resource_scaled (const char    *path,
                                                      double         scale);
SitPaintable *sit_paintable_new_from_file_scaled     (GFile         *file,
                                                      double         scale);

G_END_DECLS
