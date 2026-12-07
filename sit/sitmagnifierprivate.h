/* GTK - The GIMP Toolkit
 * Copyright © 2013 Carlos Garnacho <carlosg@gnome.org>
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

G_BEGIN_DECLS

#define SIT_TYPE_MAGNIFIER           (sit_magnifier_get_type ())
#define SIT_MAGNIFIER(o)             (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_MAGNIFIER, SitMagnifier))
#define SIT_IS_MAGNIFIER(o)          (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_MAGNIFIER))

typedef struct _SitMagnifier SitMagnifier;

GType       sit_magnifier_get_type           (void) G_GNUC_CONST;

SitWidget * _sit_magnifier_new               (SitWidget       *inspected);

SitWidget * _sit_magnifier_get_inspected     (SitMagnifier *magnifier);
void        _sit_magnifier_set_inspected     (SitMagnifier *magnifier,
                                              SitWidget    *inspected);

void        _sit_magnifier_set_coords        (SitMagnifier *magnifier,
                                              double        x,
                                              double        y);
void        _sit_magnifier_get_coords        (SitMagnifier *magnifier,
                                              double       *x,
                                              double       *y);

void        _sit_magnifier_set_magnification (SitMagnifier *magnifier,
                                              double        magnification);
double      _sit_magnifier_get_magnification (SitMagnifier *magnifier);

void        _sit_magnifier_set_resize        (SitMagnifier *magnifier,
                                              gboolean      resize);
gboolean    _sit_magnifier_get_resize        (SitMagnifier *magnifier);

G_END_DECLS

