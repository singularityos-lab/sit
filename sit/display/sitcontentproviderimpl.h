/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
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


SIT_AVAILABLE_IN_ALL
SitContentProvider *    sit_content_provider_new_for_value              (const GValue           *value);
SIT_AVAILABLE_IN_ALL
SitContentProvider *    sit_content_provider_new_typed                  (GType                   type,
                                                                         ...);
SIT_AVAILABLE_IN_ALL
SitContentProvider *    sit_content_provider_new_union                  (SitContentProvider    **providers,
                                                                         gsize                   n_providers);
SIT_AVAILABLE_IN_ALL
SitContentProvider *    sit_content_provider_new_for_bytes              (const char             *mime_type,
                                                                         GBytes                 *bytes);


G_END_DECLS

