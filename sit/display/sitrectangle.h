/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

/* Rectangle utilities
 */
SIT_AVAILABLE_IN_ALL
gboolean sit_rectangle_intersect (const SitRectangle *src1,
                                  const SitRectangle *src2,
                                  SitRectangle       *dest);
SIT_AVAILABLE_IN_ALL
void     sit_rectangle_union     (const SitRectangle *src1,
                                  const SitRectangle *src2,
                                  SitRectangle       *dest);

SIT_AVAILABLE_IN_ALL
gboolean sit_rectangle_equal     (const SitRectangle *rect1,
                                  const SitRectangle *rect2) G_GNUC_PURE;

SIT_AVAILABLE_IN_ALL
gboolean sit_rectangle_contains_point (const SitRectangle *rect,
                                       int                 x,
                                       int                 y) G_GNUC_PURE;

SIT_AVAILABLE_IN_ALL
GType sit_rectangle_get_type (void) G_GNUC_CONST;

#define SIT_TYPE_RECTANGLE (sit_rectangle_get_type ())

G_END_DECLS

