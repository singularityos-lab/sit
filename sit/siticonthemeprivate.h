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

#include <sit/siticontheme.h>
#include <sit/sitcssstyleprivate.h>

typedef struct _SitStringSet SitStringSet;
const char *sit_string_set_add (SitStringSet *set,
                                const char   *string);

#define IMAGE_MISSING_RESOURCE_PATH "/org/gtk/libgtk/icons/16x16/status/image-missing.png"

int sit_icon_theme_get_serial (SitIconTheme *self);

void icon_cache_remove              (SitIconPaintable *icon);
void icon_cache_mark_used_if_cached (SitIconPaintable *icon);

