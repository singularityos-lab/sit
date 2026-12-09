/* GTK - The GIMP Toolkit
 * Copyright (C) 2040 Red Hat, Inc.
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

#include <glib.h>
#include <math.h>

#include "sit/css/sitcssparserprivate.h"
#include "sitcsstypesprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sit/render/sitrendernodeprivate.h"

G_BEGIN_DECLS


typedef struct
{
  SitCssColorSpace color_space;
  float values[4];
  guint missing;
} SitCssColor;

static inline gboolean
sit_css_color_equal (const SitCssColor *color1,
                     const SitCssColor *color2)
{
  return color1->color_space == color2->color_space &&
         color1->missing == color2->missing &&
         memcmp (color1->values, color2->values, sizeof (float) * 4) == 0;
}

static inline gboolean
sit_css_color_component_missing (const SitCssColor *color,
                                 guint              idx)
{
  return (color->missing & (1 << idx)) != 0;
}

static inline float
sit_css_color_get_component (const SitCssColor *color,
                             guint              idx)
{
  return color->values[idx];
}

static inline void
sit_css_color_init_with_missing (SitCssColor      *color,
                                 SitCssColorSpace  color_space,
                                 const float       values[4],
                                 gboolean          missing[4])
{
  color->color_space = color_space;
  for (guint i = 0; i < 4; i++)
    color->values[i] = missing[i] ? 0 : values[i];
  color->missing = missing[0] | (missing[1] << 1) | (missing[2] << 2) | (missing[3] << 3);
}

static inline void
sit_css_color_init_from_color (SitCssColor       *color,
                               const SitCssColor *src)
{
  memcpy (color, src, sizeof (SitCssColor));
}

void    sit_css_color_init      (SitCssColor            *color,
                                 SitCssColorSpace        color_space,
                                 const float             values[4]);

GString * sit_css_color_print   (const SitCssColor      *color,
                                 gboolean                serialize_as_rgb,
                                 GString                *string);

char *  sit_css_color_to_string (const SitCssColor      *color);

void    sit_css_color_convert   (const SitCssColor      *input,
                                 SitCssColorSpace        dest,
                                 SitCssColor            *output);

void    sit_css_color_interpolate (const SitCssColor      *from,
                                   const SitCssColor      *to,
                                   float                   progress,
                                   SitCssColorSpace        in,
                                   SitCssHueInterpolation  interp,
                                   SitCssColor            *output);

const char * sit_css_color_space_get_coord_name (SitCssColorSpace color_space,
                                                 guint            coord);

void sit_css_color_space_get_coord_range (SitCssColorSpace  color_space,
                                          gboolean          legacy_rgb_scale,
                                          guint             coord,
                                          float            *lower,
                                          float            *upper);

SitColorState *sit_css_color_space_get_color_state (SitCssColorSpace color_space);

gboolean sit_css_color_interpolation_method_can_parse (SitCssParser *parser);

gboolean sit_css_color_interpolation_method_parse (SitCssParser           *parser,
                                                   SitCssColorSpace       *in,
                                                   SitCssHueInterpolation *interp);

void sit_css_color_interpolation_method_print (SitCssColorSpace        in,
                                               SitCssHueInterpolation  interp,
                                               GString                *string);

SitHueInterpolation sit_css_hue_interpolation_to_hue_interpolation (SitCssHueInterpolation interp);

static inline gboolean
sit_css_color_is_clear (const SitCssColor *color)
{
  return color->values[3] < (float) 0x00ff / (float) 0xffff;
}

void sit_css_color_to_color (const SitCssColor *css,
                             SitColor          *color);

G_END_DECLS
