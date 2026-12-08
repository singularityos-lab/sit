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

#include <sit/sitdrawingarea.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_SWATCH                  (sit_color_swatch_get_type ())
#define SIT_COLOR_SWATCH(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COLOR_SWATCH, SitColorSwatch))
#define SIT_IS_COLOR_SWATCH(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_SWATCH))


typedef struct _SitColorSwatch        SitColorSwatch;

GType       sit_color_swatch_get_type         (void) G_GNUC_CONST;
SitWidget * sit_color_swatch_new              (void);
void        sit_color_swatch_set_rgba         (SitColorSwatch *swatch,
                                               const SitRGBA  *color);
gboolean    sit_color_swatch_get_rgba         (SitColorSwatch *swatch,
                                               SitRGBA        *color);
void        sit_color_swatch_set_hsva         (SitColorSwatch *swatch,
                                               double          h,
                                               double          s,
                                               double          v,
                                               double          a);
void        sit_color_swatch_set_can_drop     (SitColorSwatch *swatch,
                                               gboolean        can_drop);
void        sit_color_swatch_set_can_drag     (SitColorSwatch *swatch,
                                               gboolean        can_drag);
void        sit_color_swatch_set_icon         (SitColorSwatch *swatch,
                                               const char     *icon);
void        sit_color_swatch_set_use_alpha    (SitColorSwatch *swatch,
                                               gboolean        use_alpha);
void        sit_color_swatch_set_selectable   (SitColorSwatch *swatch,
                                               gboolean        selectable);
gboolean    sit_color_swatch_get_selectable   (SitColorSwatch *swatch);

void        sit_color_swatch_select    (SitColorSwatch *swatch);
void        sit_color_swatch_activate  (SitColorSwatch *swatch);
void        sit_color_swatch_customize (SitColorSwatch *swatch);

G_END_DECLS

