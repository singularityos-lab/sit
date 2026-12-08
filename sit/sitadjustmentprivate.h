/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Red Hat, Inc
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


#include <sit/sitadjustment.h>


G_BEGIN_DECLS

double sit_adjustment_get_bounded_upper (SitAdjustment *self);

void sit_adjustment_enable_animation (SitAdjustment *adjustment,
                                      SitFrameClock *clock,
                                      guint          duration);
guint sit_adjustment_get_animation_duration (SitAdjustment *adjustment);
void sit_adjustment_animate_to_value (SitAdjustment *adjustment,
                                      double         value);
double sit_adjustment_get_target_value (SitAdjustment *adjustment);

gboolean sit_adjustment_is_animating (SitAdjustment *adjustment);

G_END_DECLS


