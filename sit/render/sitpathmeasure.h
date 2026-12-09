/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif


#include <sit/render/sitpath.h>
#include <sit/render/sitpathpoint.h>

G_BEGIN_DECLS

#define SIT_TYPE_PATH_MEASURE (sit_path_measure_get_type ())

SIT_AVAILABLE_IN_4_14
GType                   sit_path_measure_get_type               (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_14
SitPathMeasure *        sit_path_measure_new                    (SitPath                *path);
SIT_AVAILABLE_IN_4_14
SitPathMeasure *        sit_path_measure_new_with_tolerance     (SitPath                *path,
                                                                 float                   tolerance);

SIT_AVAILABLE_IN_4_14
SitPathMeasure *        sit_path_measure_ref                    (SitPathMeasure         *self);
SIT_AVAILABLE_IN_4_14
void                    sit_path_measure_unref                  (SitPathMeasure         *self);

SIT_AVAILABLE_IN_4_14
SitPath *               sit_path_measure_get_path               (SitPathMeasure         *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_14
float                   sit_path_measure_get_tolerance          (SitPathMeasure         *self) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_14
float                   sit_path_measure_get_length             (SitPathMeasure         *self);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_measure_get_point              (SitPathMeasure         *self,
                                                                 float                   distance,
                                                                 SitPathPoint           *result);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPathMeasure, sit_path_measure_unref)

G_END_DECLS
