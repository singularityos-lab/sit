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

#include <sit/sitscale.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_SCALE            (sit_color_scale_get_type ())
#define SIT_COLOR_SCALE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COLOR_SCALE, SitColorScale))
#define SIT_IS_COLOR_SCALE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_SCALE))


typedef struct _SitColorScale SitColorScale;

typedef enum
{
  SIT_COLOR_SCALE_HUE,
  SIT_COLOR_SCALE_ALPHA
} SitColorScaleType;

GType       sit_color_scale_get_type        (void) G_GNUC_CONST;
SitWidget * sit_color_scale_new             (SitAdjustment     *adjustment,
                                             SitColorScaleType  type);
void        sit_color_scale_set_rgba        (SitColorScale     *scale,
                                             const SitRGBA     *color);

void        sit_color_scale_snapshot_trough (SitColorScale     *scale,
                                             SitSnapshot       *snapshot,
                                             int                width,
                                             int                height);

G_END_DECLS

