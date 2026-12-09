/* GTK - The GIMP Toolkit
 * Copyright (C) 2015 Benjamin Otte <otte@gnome.org>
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

#include "sit/sitimage.h"
#include "sit/sittypes.h"

G_BEGIN_DECLS

typedef union _SitImageDefinition SitImageDefinition;

SitImageDefinition *    sit_image_definition_new_empty          (void);
SitImageDefinition *    sit_image_definition_new_icon_name      (const char                     *icon_name);
SitImageDefinition *    sit_image_definition_new_gicon          (GIcon                          *gicon);
SitImageDefinition *    sit_image_definition_new_paintable      (SitPaintable                   *paintable);

SitImageDefinition *    sit_image_definition_ref                (SitImageDefinition             *def);
void                    sit_image_definition_unref              (SitImageDefinition             *def);

SitImageType            sit_image_definition_get_storage_type   (const SitImageDefinition       *def);
int                     sit_image_definition_get_scale          (const SitImageDefinition       *def);
const char *           sit_image_definition_get_icon_name      (const SitImageDefinition       *def);
GIcon *                 sit_image_definition_get_gicon          (const SitImageDefinition       *def);
SitPaintable *          sit_image_definition_get_paintable      (const SitImageDefinition       *def);


G_END_DECLS

