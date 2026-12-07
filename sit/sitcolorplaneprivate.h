/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Red Hat, Inc.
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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_PLANE            (sit_color_plane_get_type ())
#define SIT_COLOR_PLANE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COLOR_PLANE, SitColorPlane))
#define SIT_IS_COLOR_PLANE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_PLANE))


typedef struct _SitColorPlane         SitColorPlane;


GType       sit_color_plane_get_type (void) G_GNUC_CONST;
SitWidget * sit_color_plane_new      (SitAdjustment *h_adj,
                                      SitAdjustment *s_adj,
                                      SitAdjustment *v_adj);

G_END_DECLS

