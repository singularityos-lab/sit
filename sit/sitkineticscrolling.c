/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Lieven van der Heide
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

#include "config.h"
#include "sitkineticscrollingprivate.h"

#define FOUNDATION_LIBRARY_STATIC
#include "sit_input.h"

struct _SitKineticScrolling
{
  sit_input_KineticScrolling state;
};

SitKineticScrolling *
sit_kinetic_scrolling_new (gint64 frame_time,
                           double lower,
                           double upper,
                           double overshoot_width,
                           double decel_friction,
                           double overshoot_friction,
                           double initial_position,
                           double initial_velocity)
{
  SitKineticScrolling *data;

  data = g_new0 (SitKineticScrolling, 1);
  data->state.Lower = lower;
  data->state.Upper = upper;
  data->state.DecelFriction = decel_friction;
  data->state.OvershootFriction = overshoot_friction;
  data->state.OvershootWidth = overshoot_width;
  sit_input_kinetic_begin (&data->state, frame_time, initial_position, initial_velocity);

  return data;
}

SitKineticScrollingChange
sit_kinetic_scrolling_update_size (SitKineticScrolling *data,
                                   double               lower,
                                   double               upper)
{
  return sit_input_kinetic_resize (&data->state, lower, upper);
}

void
sit_kinetic_scrolling_free (SitKineticScrolling *kinetic)
{
  g_free (kinetic);
}

gboolean
sit_kinetic_scrolling_tick (SitKineticScrolling *data,
                            gint64               frame_time,
                            double              *position,
                            double              *velocity)
{
  double moved_position, moved_velocity;
  gboolean moving;

  moving = sit_input_kinetic_tick (&data->state, frame_time, &moved_position, &moved_velocity);

  if (position)
    *position = moved_position;
  if (velocity)
    *velocity = moved_velocity;

  return moving;
}

void
sit_kinetic_scrolling_stop (SitKineticScrolling *data)
{
  sit_input_kinetic_stop (&data->state);
}
