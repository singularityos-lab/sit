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

#include "sitmemorytexture.h"

#include "sitmemorytexturebuilder.h"
#include "sittextureprivate.h"

G_BEGIN_DECLS

SitMemoryTexture *      sit_memory_texture_from_texture         (SitTexture             *texture);
SitTexture *            sit_memory_texture_new_subtexture       (SitMemoryTexture       *texture,
                                                                 int                     x,
                                                                 int                     y,
                                                                 int                     width,
                                                                 int                     height);

SitTexture *            sit_memory_texture_new_from_layout       (GBytes                *bytes,
                                                                  const SitMemoryLayout *layout,
                                                                  SitColorState         *color_state,
                                                                  SitTexture            *update_texture,
                                                                  const cairo_region_t  *update_region);

GBytes *                sit_memory_texture_get_bytes             (SitMemoryTexture      *self);
const SitMemoryLayout * sit_memory_texture_get_layout            (SitMemoryTexture      *self);


G_END_DECLS

