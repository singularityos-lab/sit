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

#include "sitpathprivate.h"
#include "sitpathpoint.h"
#include "sitpathopprivate.h"
#include "sitboundingboxprivate.h"

G_BEGIN_DECLS

SitContour *            sit_standard_contour_new                (SitPathFlags            flags,
                                                                 const SitAlignedPoint  *points,
                                                                 gsize                   n_points,
                                                                 const sitpathop        *ops,
                                                                 gsize                   n_ops,
                                                                 gssize                  offset);

SitContour *            sit_circle_contour_new                  (const graphene_point_t *center,
                                                                 float                   radius);
gboolean                sit_contour_get_circle                  (const SitContour       *contour,
                                                                 graphene_point_t       *center,
                                                                 float                  *radius,
                                                                 gboolean               *ccw);
SitContour *            sit_rect_contour_new                    (const graphene_rect_t  *rect);
gboolean                sit_contour_get_rect                    (const SitContour       *contour,
                                                                 graphene_rect_t        *rect);
SitContour *            sit_rounded_rect_contour_new            (const SitRoundedRect   *rounded_rect);
gboolean                sit_contour_get_rounded_rect            (const SitContour       *contour,
                                                                 SitRoundedRect         *rect);

size_t                  sit_contour_get_standard_ops            (const SitContour       *self,
                                                                 size_t                  n_ops,
                                                                 SitPathOperation       *ops);
size_t                  sit_contour_get_standard_points         (const SitContour       *self,
                                                                 size_t                  n_points,
                                                                 graphene_point_t       *points);

const char *            sit_contour_get_type_name               (const SitContour       *self);
void                    sit_contour_copy                        (SitContour *            dest,
                                                                 const SitContour       *src);
SitContour *            sit_contour_dup                         (const SitContour       *src);
SitContour *            sit_contour_reverse                     (const SitContour       *src);

gsize                   sit_contour_get_size                    (const SitContour       *self);
SitPathFlags            sit_contour_get_flags                   (const SitContour       *self);
void                    sit_contour_print                       (const SitContour       *self,
                                                                 GString                *string);
gboolean                sit_contour_get_bounds                  (const SitContour       *self,
                                                                 SitBoundingBox         *bounds);
gboolean                sit_contour_get_tight_bounds            (const SitContour       *self,
                                                                 SitBoundingBox         *bounds);
gboolean                sit_contour_get_stroke_bounds           (const SitContour       *self,
                                                                 const SitStroke        *stroke,
                                                                 SitBoundingBox         *bounds);
gboolean                sit_contour_foreach                     (const SitContour       *self,
                                                                 SitPathForeachFunc      func,
                                                                 gpointer                user_data);
int                     sit_contour_get_winding                 (const SitContour       *self,
                                                                 const graphene_point_t *point);
gsize                   sit_contour_get_n_ops                   (const SitContour       *self);
gboolean                sit_contour_get_closest_point           (const SitContour       *self,
                                                                 const graphene_point_t *point,
                                                                 float                   threshold,
                                                                 SitPathPoint           *result,
                                                                 float                  *out_dist);
void                    sit_contour_get_position                (const SitContour       *self,
                                                                 const SitPathPoint     *point,
                                                                 graphene_point_t       *pos);
void                    sit_contour_get_tangent                 (const SitContour       *self,
                                                                 const SitPathPoint     *point,
                                                                 SitPathDirection        direction,
                                                                 graphene_vec2_t        *tangent);
float                   sit_contour_get_curvature               (const SitContour       *self,
                                                                 const SitPathPoint     *point,
                                                                 SitPathDirection        direction,
                                                                 graphene_point_t       *center);
void                    sit_contour_add_segment                 (const SitContour       *self,
                                                                 SitPathBuilder         *builder,
                                                                 gboolean                emit_move_to,
                                                                 const SitPathPoint     *start,
                                                                 const SitPathPoint     *end);

gpointer                sit_contour_init_measure                (const SitContour       *self,
                                                                 float                   tolerance,
                                                                 float                  *out_length);
void                    sit_contour_free_measure                (const SitContour       *self,
                                                                 gpointer                data);
void                    sit_contour_get_point                   (const SitContour       *self,
                                                                 gpointer                measure_data,
                                                                 float                   distance,
                                                                 SitPathPoint           *result);
float                   sit_contour_get_distance                (const SitContour       *self,
                                                                 const SitPathPoint     *point,
                                                                 gpointer                measure_data);
gboolean                sit_contour_equal                       (const SitContour *contour1,
                                                                 const SitContour *contour2);

G_END_DECLS
