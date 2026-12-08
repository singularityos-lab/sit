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

#include "sitpathopprivate.h"
#include "sitpath.h"
#include "sitboundingboxprivate.h"

G_BEGIN_DECLS

typedef gpointer sitpathop;

typedef union _SitCurve SitCurve;

typedef struct _SitLineCurve SitLineCurve;
typedef struct _SitQuadCurve SitQuadCurve;
typedef struct _SitCubicCurve SitCubicCurve;
typedef struct _SitConicCurve SitConicCurve;

struct _SitLineCurve
{
  SitPathOperation op;

  gboolean padding;

  union {
    graphene_point_t points[2];
    SitAlignedPoint aligned_points[2];
  };
};

struct _SitQuadCurve
{
  SitPathOperation op;

  gboolean has_coefficients;

  union {
    graphene_point_t points[3];
    SitAlignedPoint aligned_points[3];
  };

  graphene_point_t coeffs[3];
};

struct _SitCubicCurve
{
  SitPathOperation op;

  gboolean has_coefficients;

  union {
    graphene_point_t points[4];
    SitAlignedPoint aligned_points[4];
  };

  graphene_point_t coeffs[4];
};

struct _SitConicCurve
{
  SitPathOperation op;

  gboolean has_coefficients;

  /* points[0], points[1], points[3] are the control points,
   * points[2].x is the weight
   */
  union {
    graphene_point_t points[4];
    SitAlignedPoint aligned_points[4];
  };

  graphene_point_t num[3];
  graphene_point_t denom[3];
};

union _SitCurve
{
  SitPathOperation op;
  SitLineCurve line;
  SitQuadCurve quad;
  SitCubicCurve cubic;
  SitConicCurve conic;
};

typedef enum {
  SIT_CURVE_LINE_REASON_STRAIGHT,
  SIT_CURVE_LINE_REASON_SHORT
} SitCurveLineReason;

typedef gboolean (* SitCurveAddLineFunc) (const graphene_point_t *from,
                                          const graphene_point_t *to,
                                          float                   from_progress,
                                          float                   to_progress,
                                          SitCurveLineReason      reason,
                                          gpointer                user_data);

typedef gboolean (* SitCurveAddCurveFunc) (SitPathOperation        op,
                                           const graphene_point_t *pts,
                                           gsize                   n_pts,
                                           float                   weight,
                                           gpointer                user_data);

void                    sit_curve_init                          (SitCurve               *curve,
                                                                 sitpathop               op);
void                    sit_curve_init_foreach                  (SitCurve               *curve,
                                                                 SitPathOperation        op,
                                                                 const graphene_point_t *pts,
                                                                 gsize                   n_pts,
                                                                 float                   weight);

void                    sit_curve_print                         (const SitCurve         *curve,
                                                                 GString                *string);

char *                  sit_curve_to_string                     (const SitCurve         *curve);

sitpathop               sit_curve_pathop                        (const SitCurve         *curve);
const graphene_point_t *sit_curve_get_start_point               (const SitCurve         *curve);
const graphene_point_t *sit_curve_get_end_point                 (const SitCurve         *curve);
void                    sit_curve_get_start_tangent             (const SitCurve         *curve,
                                                                 graphene_vec2_t        *tangent);
void                    sit_curve_get_end_tangent               (const SitCurve         *curve,
                                                                 graphene_vec2_t        *tangent);
void                    sit_curve_get_point                     (const SitCurve         *curve,
                                                                 float                   progress,
                                                                 graphene_point_t       *pos);
void                    sit_curve_get_tangent                   (const SitCurve         *curve,
                                                                 float                   progress,
                                                                 graphene_vec2_t        *tangent);
void                    sit_curve_reverse                       (const SitCurve         *curve,
                                                                 SitCurve               *reverse);
void                    sit_curve_split                         (const SitCurve         *curve,
                                                                 float                   progress,
                                                                 SitCurve               *start,
                                                                 SitCurve               *end);
void                    sit_curve_segment                       (const SitCurve         *curve,
                                                                 float                   start,
                                                                 float                   end,
                                                                 SitCurve               *segment);
gboolean                sit_curve_decompose                     (const SitCurve         *curve,
                                                                 float                   tolerance,
                                                                 SitCurveAddLineFunc     add_line_func,
                                                                 gpointer                user_data);
gboolean                sit_curve_decompose_curve               (const SitCurve         *curve,
                                                                 SitPathForeachFlags     flags,
                                                                 float                   tolerance,
                                                                 SitCurveAddCurveFunc    add_curve_func,
                                                                 gpointer                user_data);

#define sit_curve_builder_to(curve, builder) sit_path_builder_pathop_to ((builder), sit_curve_pathop (curve))

float                   sit_curve_get_curvature                 (const SitCurve         *curve,
                                                                 float                   t,
                                                                 graphene_point_t       *center);
void                    sit_curve_get_bounds                    (const SitCurve         *curve,
                                                                 SitBoundingBox         *bounds);
void                    sit_curve_get_tight_bounds              (const SitCurve         *curve,
                                                                 SitBoundingBox         *bounds);

void                    sit_curve_get_derivative_at             (const SitCurve         *curve,
                                                                 float                   t,
                                                                 graphene_point_t       *value);
int                     sit_curve_get_crossing                  (const SitCurve         *curve,
                                                                 const graphene_point_t *point);
gboolean                sit_curve_get_closest_point             (const SitCurve         *curve,
                                                                 const graphene_point_t *point,
                                                                 float                   threshold,
                                                                 float                  *out_dist,
                                                                 float                  *out_t);
float                  sit_curve_get_length                     (const SitCurve         *curve);
float                  sit_curve_get_length_to                  (const SitCurve         *curve,
                                                                 float                   t);
float                  sit_curve_at_length                      (const SitCurve         *curve,
                                                                 float                   distance,
                                                                 float                   epsilon);

int                    sit_curve_get_curvature_points           (const SitCurve         *curve,
                                                                 float                   t[3]);

int                    sit_curve_get_cusps                      (const SitCurve         *curve,
                                                                 float                   t[2]);

int                    sit_curve_intersect                      (const SitCurve         *curve1,
                                                                 const SitCurve         *curve2,
                                                                 float                  *t1,
                                                                 float                  *t2,
                                                                 graphene_point_t       *p,
                                                                 SitPathIntersection    *kind,
                                                                 int                     n);

int                    sit_curve_self_intersect                 (const SitCurve         *curve,
                                                                 float                  *t1,
                                                                 graphene_point_t       *p,
                                                                 int                     n);


G_END_DECLS

