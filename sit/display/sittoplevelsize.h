/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2020 Red Hat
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
 *
 */

#pragma once

#if !defined(__SIT_DISPLAY_H_INSIDE__) && !defined(SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

typedef struct _SitToplevelSize SitToplevelSize;

#define SIT_TYPE_TOPLEVEL_SIZE (sit_toplevel_size_get_type ())

SIT_AVAILABLE_IN_ALL
GType                   sit_toplevel_size_get_type      (void);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_size_get_bounds    (SitToplevelSize       *size,
                                                         int                   *bounds_width,
                                                         int                   *bounds_height);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_size_set_size      (SitToplevelSize       *size,
                                                         int                    width,
                                                         int                    height);
SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_size_set_min_size  (SitToplevelSize       *size,
                                                         int                    min_width,
                                                         int                    min_height);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_size_set_shadow_width (SitToplevelSize    *size,
                                                            int                 left,
                                                            int                 right,
                                                            int                 top,
                                                            int                 bottom);

G_END_DECLS

