/*
 * Copyright © 2023 Red Hat, Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif


#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_PATH_POINT (sit_path_point_get_type ())

typedef struct _SitPathPoint SitPathPoint;

G_GNUC_EXTENSION struct _SitPathPoint
{
  /*< private >*/
  union {
    struct {
      gsize contour;
      gsize idx;
      float t;
    };
    gpointer padding[8];
    graphene_vec4_t alignment;
  };
};

SIT_AVAILABLE_IN_4_14
GType                   sit_path_point_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_14
SitPathPoint *          sit_path_point_copy            (SitPathPoint       *point);

SIT_AVAILABLE_IN_4_14
void                    sit_path_point_free            (SitPathPoint       *point);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_point_equal           (const SitPathPoint *point1,
                                                        const SitPathPoint *point2) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_14
int                     sit_path_point_compare         (const SitPathPoint *point1,
                                                        const SitPathPoint *point2) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_14
void                    sit_path_point_get_position    (const SitPathPoint *point,
                                                        SitPath            *path,
                                                        graphene_point_t   *position);

SIT_AVAILABLE_IN_4_14
void                    sit_path_point_get_tangent     (const SitPathPoint *point,
                                                        SitPath            *path,
                                                        SitPathDirection    direction,
                                                        graphene_vec2_t    *tangent);

SIT_AVAILABLE_IN_4_14
float                   sit_path_point_get_rotation    (const SitPathPoint *point,
                                                        SitPath            *path,
                                                        SitPathDirection    direction);

SIT_AVAILABLE_IN_4_14
float                   sit_path_point_get_curvature   (const SitPathPoint *point,
                                                        SitPath            *path,
                                                        SitPathDirection    direction,
                                                        graphene_point_t   *center);

SIT_AVAILABLE_IN_4_14
float                   sit_path_point_get_distance    (const SitPathPoint *point,
                                                        SitPathMeasure     *measure);

G_END_DECLS
