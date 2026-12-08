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

#include "sitcolorprivate.h"

#include "sitcolorstateprivate.h"


#define sit_color_init(...) _sit_color_init (__VA_ARGS__)
static inline void
_sit_color_init (SitColor        *self,
                 SitColorState   *color_state,
                 const float      values[4])
{
  self->color_state = sit_color_state_ref (color_state);
  memcpy (self->values, values, sizeof (float) * 4);
}

#define sit_color_init_copy(self, color) _sit_color_init_copy ((self), (color))
static inline void
_sit_color_init_copy (SitColor       *self,
                      const SitColor *color)
{
  _sit_color_init (self, color->color_state, color->values);
}

#define sit_color_init_from_rgb(self, rgba) _sit_color_init_from_rgba ((self), (rgba))
static inline void
_sit_color_init_from_rgba (SitColor      *self,
                           const SitRGBA *rgba)
{
  _sit_color_init (self, SIT_COLOR_STATE_SRGB, (const float *) rgba);
}

#define sit_color_finish(self) _sit_color_finish ((self))
static inline void
_sit_color_finish (SitColor *self)
{
  sit_color_state_unref (self->color_state);
  self->color_state = NULL;
}

#define sit_color_get_color_state(self) _sit_color_get_color_state ((self))
static inline SitColorState *
_sit_color_get_color_state (const SitColor *self)
{
  return self->color_state;
}

#define sit_color_equal(self, other) _sit_color_equal ((self), (other))
static inline gboolean
_sit_color_equal (const SitColor *self,
                  const SitColor *other)
{
  return self->values[0] == other->values[0] &&
         self->values[1] == other->values[1] &&
         self->values[2] == other->values[2] &&
         self->values[3] == other->values[3] &&
         sit_color_state_equal (self->color_state, other->color_state);
}

#define sit_color_is_clear(self) _sit_color_is_clear ((self))
static inline gboolean
_sit_color_is_clear (const SitColor *self)
{
  return self->alpha < (255.f / 65535.f);
}

#define sit_color_is_opaque(self) _sit_color_is_opaque ((self))
static inline gboolean
_sit_color_is_opaque (const SitColor *self)
{
  return self->alpha > (65280.f / 65535.f);
}

#define sit_color_convert(self, cs, other) _sit_color_convert ((self), (cs), (other))
static inline void
_sit_color_convert (SitColor        *self,
                    SitColorState   *color_state,
                    const SitColor  *other)
{
  if (sit_color_state_equal (color_state, other->color_state))
    {
      sit_color_init_copy (self, other);
      return;
    }

  self->color_state = sit_color_state_ref (color_state);

  sit_color_state_convert_color (other->color_state,
                                 other->values,
                                 self->color_state,
                                 self->values);
}

#define sit_color_to_float(self, cs, values) _sit_color_to_float ((self), (cs), (values))
static inline void
_sit_color_to_float (const SitColor  *self,
                     SitColorState   *color_state,
                     float            values[4])
{
  if (sit_color_state_equal (self->color_state, color_state))
    {
      values[0] = self->values[0];
      values[1] = self->values[1];
      values[2] = self->values[2];
      values[3] = self->values[3];
      return;
    }

  sit_color_state_convert_color (self->color_state,
                                 self->values,
                                 color_state,
                                 values);
}

