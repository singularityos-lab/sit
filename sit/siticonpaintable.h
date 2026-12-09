/* SitIconPaintable
 * siticonpaintable.h Copyright (C) 2002, 2003 Red Hat, Inc.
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_ICON_PAINTABLE    (sit_icon_paintable_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitIconPaintable, sit_icon_paintable, SIT, ICON_PAINTABLE, GObject)

SIT_AVAILABLE_IN_ALL
SitIconPaintable *      sit_icon_paintable_new_for_file         (GFile                  *file,
                                                                 int                     size,
                                                                 int                     scale);

SIT_AVAILABLE_IN_ALL
GFile *                 sit_icon_paintable_get_file             (SitIconPaintable       *self);
SIT_DEPRECATED_IN_4_20
const char *            sit_icon_paintable_get_icon_name        (SitIconPaintable       *self);
SIT_DEPRECATED_IN_4_20
gboolean                sit_icon_paintable_is_symbolic          (SitIconPaintable       *self);

G_END_DECLS

