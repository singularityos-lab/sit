/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2025 Red Hat, Inc.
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

#include "config.h"

#include <stdint.h>
#include <glib.h>

#define SIT_FRACTIONAL_SCALE_FACTOR 120

typedef struct _SitFractionalScale SitFractionalScale;

struct _SitFractionalScale
{
  uint32_t scale;
};

#define SIT_FRACTIONAL_SCALE_INIT(fractional_scale) (SitFractionalScale) { fractional_scale }
#define SIT_FRACTIONAL_SCALE_INIT_INT(scale) SIT_FRACTIONAL_SCALE_INIT (scale * SIT_FRACTIONAL_SCALE_FACTOR)

static inline int
sit_fractional_scale_to_int (const SitFractionalScale *self)
{
  /* ceil() */
  return (self->scale + SIT_FRACTIONAL_SCALE_FACTOR - 1) / SIT_FRACTIONAL_SCALE_FACTOR;
}

static inline double
sit_fractional_scale_to_double (const SitFractionalScale *self)
{
  return (double) self->scale / SIT_FRACTIONAL_SCALE_FACTOR;
}

static inline int
sit_fractional_scale_scale (const SitFractionalScale *self,
                            int                       value)
{
  return (value * self->scale + SIT_FRACTIONAL_SCALE_FACTOR / 2) / SIT_FRACTIONAL_SCALE_FACTOR;
}

static inline gboolean
sit_fractional_scale_equal (const SitFractionalScale *a,
                            const SitFractionalScale *b)
{
  return a->scale == b->scale;
}
