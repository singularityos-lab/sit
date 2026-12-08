/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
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

#include <glib-object.h>
#include <cairo.h>
#include <sit/render.h>
#include <sit/sitenums.h>
#include <sit/sittypes.h>

#include "sitcsstypesprivate.h"

G_BEGIN_DECLS

double          _sit_rounded_box_guess_length                   (const SitRoundedRect   *box,
                                                                 SitCssSide              side);

void            _sit_rounded_box_path_side                      (const SitRoundedRect   *box,
                                                                 cairo_t                *cr,
                                                                 SitCssSide              side);
void            _sit_rounded_box_path_top                       (const SitRoundedRect   *outer,
                                                                 const SitRoundedRect   *inner,
                                                                 cairo_t                *cr);
void            _sit_rounded_box_path_right                     (const SitRoundedRect   *outer,
                                                                 const SitRoundedRect   *inner,
                                                                 cairo_t                *cr);
void            _sit_rounded_box_path_bottom                    (const SitRoundedRect   *outer,
                                                                 const SitRoundedRect   *inner,
                                                                 cairo_t                *cr);
void            _sit_rounded_box_path_left                      (const SitRoundedRect   *outer,
                                                                 const SitRoundedRect   *inner,
                                                                 cairo_t                *cr);

G_END_DECLS

