/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2021 Benjamin Otte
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

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitcolorstate.h>
#include <sit/display/sitrgba.h>


typedef struct _SitColor SitColor;

/* The interpretation of the first 3 components depends on the color state.
 * values[3] is always alpha.
 */
struct _SitColor
{
  SitColorState *color_state;
  union {
    float values[4];
    struct {
      float r;
      float g;
      float b;
      float a;
    };
    struct {
      float red;
      float green;
      float blue;
      float alpha;
    };
  };
};

G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, r) == G_STRUCT_OFFSET (SitColor, red));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, g) == G_STRUCT_OFFSET (SitColor, green));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, b) == G_STRUCT_OFFSET (SitColor, blue));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, a) == G_STRUCT_OFFSET (SitColor, alpha));

/* The committee notes that since all known implementations but one "get it right"
 * this may well not be a defect at all.
 * https://open-std.org/JTC1/SC22/WG14/www/docs/n2396.htm#dr_496
 */
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, r) == G_STRUCT_OFFSET (SitColor, values[0]));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, g) == G_STRUCT_OFFSET (SitColor, values[1]));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, b) == G_STRUCT_OFFSET (SitColor, values[2]));
G_STATIC_ASSERT (G_STRUCT_OFFSET (SitColor, a) == G_STRUCT_OFFSET (SitColor, values[3]));

#define SIT_COLOR_SRGB(r,g,b,a) (SitColor) { \
  .color_state = SIT_COLOR_STATE_SRGB, \
  .values = { (r), (g), (b), (a) } \
}

void              sit_color_init                (SitColor               *self,
                                                 SitColorState          *color_state,
                                                 const float             values[4]);
void              sit_color_init_copy           (SitColor               *self,
                                                 const SitColor         *color);
void              sit_color_init_from_rgba      (SitColor               *self,
                                                 const SitRGBA          *rgba);
void              sit_color_finish              (SitColor               *self);

gboolean          sit_color_equal               (const SitColor         *self,
                                                 const SitColor         *other);
gboolean          sit_color_is_clear            (const SitColor         *self);
gboolean          sit_color_is_opaque           (const SitColor         *self);
gboolean          sit_color_is_srgb             (const SitColor         *self);

void              sit_color_convert             (SitColor               *self,
                                                 SitColorState          *color_state,
                                                 const SitColor         *other);

void              sit_color_to_float            (const SitColor         *self,
                                                 SitColorState          *target,
                                                 float                   values[4]);

void              sit_color_from_rgba           (SitColor               *self,
                                                 SitColorState          *color_state,
                                                 const SitRGBA          *rgba);

void              sit_color_print               (const SitColor         *self,
                                                 GString                *string);

char *            sit_color_to_string           (const SitColor         *self);

#include "sitcolorimpl.h"

G_END_DECLS
