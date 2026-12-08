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

#include "config.h"

#include "sitcontourprivate.h"

#include "sitcurveprivate.h"
#include "sitpathbuilder.h"
#include "sitpathprivate.h"
#include "sitpathpoint.h"
#include "sitstrokeprivate.h"
#include "sitroundedrectprivate.h"

#include <float.h>

/* This is C11 */
#ifndef FLT_DECIMAL_DIG
#define FLT_DECIMAL_DIG 9
#endif

typedef struct _SitContourClass SitContourClass;

struct _SitContour
{
  const SitContourClass *klass;
};

struct _SitContourClass
{
  gsize struct_size;
  const char *type_name;

  void                  (* copy)                (const SitContour       *contour,
                                                 SitContour             *dest);
  gsize                 (* get_size)            (const SitContour       *contour);
  SitPathFlags          (* get_flags)           (const SitContour       *contour);
  void                  (* print)               (const SitContour       *contour,
                                                 GString                *string);
  gboolean              (* get_bounds)          (const SitContour       *contour,
                                                 SitBoundingBox         *bounds);
  gboolean              (* get_tight_bounds)    (const SitContour       *contour,
                                                 SitBoundingBox         *bounds);
  gboolean              (* get_stroke_bounds)   (const SitContour       *contour,
                                                 const SitStroke        *stroke,
                                                 SitBoundingBox         *bounds);
  gboolean              (* foreach)             (const SitContour       *contour,
                                                 SitPathForeachFunc      func,
                                                 gpointer                user_data);
  SitContour *          (* reverse)             (const SitContour       *contour);
  int                   (* get_winding)         (const SitContour       *contour,
                                                 const graphene_point_t *point);
  gsize                 (* get_n_ops)           (const SitContour       *contour);
  gboolean              (* get_closest_point)   (const SitContour       *contour,
                                                 const graphene_point_t *point,
                                                 float                   threshold,
                                                 SitPathPoint           *result,
                                                 float                  *out_dist);
  void                  (* get_position)        (const SitContour       *contour,
                                                 const SitPathPoint     *point,
                                                 graphene_point_t       *position);
  void                  (* get_tangent)         (const SitContour       *contour,
                                                 const SitPathPoint     *point,
                                                 SitPathDirection        direction,
                                                 graphene_vec2_t        *tangent);
  float                 (* get_curvature)       (const SitContour       *contour,
                                                 const SitPathPoint     *point,
                                                 SitPathDirection        direction,
                                                 graphene_point_t       *center);
  void                  (* add_segment)         (const SitContour       *contour,
                                                 SitPathBuilder         *builder,
                                                 gboolean                emit_move_to,
                                                 const SitPathPoint     *start,
                                                 const SitPathPoint     *end);
  gpointer              (* init_measure)        (const SitContour       *contour,
                                                 float                   tolerance,
                                                 float                  *out_length);
  void                  (* free_measure)        (const SitContour       *contour,
                                                 gpointer                measure_data);
  void                  (* get_point)           (const SitContour       *contour,
                                                 gpointer                measure_data,
                                                 float                   distance,
                                                 SitPathPoint           *result);
  float                 (* get_distance)        (const SitContour       *contour,
                                                 const SitPathPoint     *point,
                                                 gpointer                measure_data);
  gboolean              (* equal)               (const SitContour       *contour1,
                                                 const SitContour       *contour2);
};

/* {{{ Utilities */

#define DEG_TO_RAD(x)          ((x) * (G_PI / 180.f))
#define RAD_TO_DEG(x)          ((x) / (G_PI / 180.f))

static inline void
_sincosf (float  angle,
          float *out_s,
          float *out_c)
{
#ifdef HAVE_SINCOSF
  sincosf (angle, out_s, out_c);
#else
  *out_s = sinf (angle);
  *out_c = cosf (angle);
#endif
}

static void
_g_string_append_float (GString    *string,
                        const char *prefix,
                        float       f)
{
  char buf[G_ASCII_DTOSTR_BUF_SIZE];

  g_string_append (string, prefix);
  g_ascii_formatd (buf, G_ASCII_DTOSTR_BUF_SIZE, "%.9g", f);
  g_string_append (string, buf);
}

static void
_g_string_append_point (GString                *string,
                        const char             *prefix,
                        const graphene_point_t *pt)
{
  _g_string_append_float (string, prefix, pt->x);
  _g_string_append_float (string, " ", pt->y);
}

static gboolean
add_segment (SitPathOperation        op,
             const graphene_point_t *pts,
             gsize                   n_pts,
             float                   weight,
             gpointer                user_data)
{
  SitPathBuilder *builder = user_data;

  switch (op)
    {
    case SIT_PATH_MOVE:
      sit_path_builder_move_to (builder, pts[0].x, pts[0].y);
      break;
    case SIT_PATH_LINE:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      break;
    case SIT_PATH_QUAD:
      sit_path_builder_quad_to (builder,
                                pts[1].x, pts[1].y,
                                pts[2].x, pts[2].y);
      break;
    case SIT_PATH_CUBIC:
      sit_path_builder_cubic_to (builder,
                                 pts[1].x, pts[1].y,
                                 pts[2].x, pts[2].y,
                                 pts[3].x, pts[3].y);
      break;
    case SIT_PATH_CONIC:
      sit_path_builder_conic_to (builder,
                                 pts[1].x, pts[1].y,
                                 pts[2].x, pts[2].y,
                                 weight);
      break;
    case SIT_PATH_CLOSE:
      sit_path_builder_close (builder);
      break;
    default:
      g_assert_not_reached ();
    }

  return TRUE;
}

static SitPath *
convert_to_standard_contour (const SitContour *contour)
{
  SitPathBuilder *builder;

  builder = sit_path_builder_new ();
  sit_contour_foreach (contour, add_segment, builder);
  return sit_path_builder_free_to_path (builder);
}

typedef struct
{
  SitCurve *curve;
  unsigned int idx;
  unsigned int count;
} InitCurveData;

static gboolean
init_curve_cb (SitPathOperation        op,
               const graphene_point_t *pts,
               gsize                   n_pts,
               float                   weight,
               gpointer                user_data)
{
  InitCurveData *data = user_data;

  if (data->idx == data->count)
    {
      sit_curve_init_foreach (data->curve, op, pts, n_pts, weight);
      return FALSE;
    }

  data->count++;
  return TRUE;
}

static void
contour_init_curve (const SitContour *contour,
                    unsigned int      idx,
                    SitCurve         *curve)
{
  InitCurveData data;

  data.curve = curve;
  data.idx = idx;
  data.count = 0;

  sit_contour_foreach (contour, init_curve_cb, &data);
}

typedef struct
{
  graphene_point_t point;
  float threshold;
  gsize idx;
  gsize best_idx;
  float best_t;
} ClosestPointData;

static gboolean
get_closest_point_cb (SitPathOperation        op,
                      const graphene_point_t *pts,
                      gsize                   n_pts,
                      float                   weight,
                      gpointer                data)
{
  SitCurve curve;
  ClosestPointData *pd = data;
  float distance, t;

  if (op == SIT_PATH_MOVE)
    return TRUE;

  pd->idx++;

  sit_curve_init_foreach (&curve, op, pts, n_pts, weight);

  if (sit_curve_get_closest_point (&curve, &pd->point, pd->threshold, &distance, &t) &&
      distance < pd->threshold)
    {
      pd->best_idx = pd->idx;
      pd->best_t = t;
      pd->threshold = distance;
    }

  return TRUE;
}

static gboolean
contour_get_closest_point (const SitContour       *contour,
                           const graphene_point_t *point,
                           float                   threshold,
                           SitPathPoint           *result,
                           float                  *out_dist)
{
  ClosestPointData pd;

  pd.point = *point;
  pd.threshold = threshold;
  pd.idx = 0;
  pd.best_idx = G_MAXUINT;

  sit_contour_foreach (contour, get_closest_point_cb, &pd);

  if (pd.best_idx != G_MAXUINT)
    {
      result->idx = pd.best_idx;
      result->t = pd.best_t;
      *out_dist = pd.threshold;

      return TRUE;
    }

  return FALSE;
}

static void
add_curve (SitCurve       *curve,
           SitPathBuilder *builder,
           gboolean       *emit_move_to)
{
  if (*emit_move_to)
    {
      const graphene_point_t *s;

      s = sit_curve_get_start_point (curve);
      sit_path_builder_move_to (builder, s->x, s->y);
      *emit_move_to = FALSE;
    }
  sit_curve_builder_to (curve, builder);
}

typedef struct
{
  SitPathBuilder *builder;
  gboolean emit_move_to;
  SitPathPoint start;
  SitPathPoint end;
  gsize idx;
} AddSegmentData;

static gboolean
add_segment_cb (SitPathOperation        op,
                const graphene_point_t *pts,
                gsize                   n_pts,
                float                   weight,
                gpointer                data)
{
  AddSegmentData *sd = data;
  SitCurve c, c1, c2;

  if (op == SIT_PATH_MOVE)
    return TRUE;

  sd->idx++;

  if (sd->start.idx > sd->idx)
    return TRUE;

  if (sd->end.idx < sd->idx)
    return FALSE;

  if (op == SIT_PATH_CLOSE)
    op = SIT_PATH_LINE;

  sit_curve_init_foreach (&c, op, pts, n_pts, weight);

  if (sd->start.idx == sd->idx)
    {
      if (sd->end.idx == sd->idx)
        {
          sit_curve_segment (&c, sd->start.t, sd->end.t, &c1);
          add_curve (&c1, sd->builder, &sd->emit_move_to);
          return FALSE;
        }
      else
        {
          sit_curve_split (&c, sd->start.t, &c1, &c2);
          add_curve (&c2, sd->builder, &sd->emit_move_to);
          return TRUE;
        }
    }
  else
    {
      if (sd->end.idx == sd->idx)
        {
          sit_curve_split (&c, sd->end.t, &c1, &c2);
          add_curve (&c1, sd->builder, &sd->emit_move_to);
          return FALSE;
        }
      else
        {
          add_curve (&c, sd->builder, &sd->emit_move_to);
          return TRUE;
        }
    }
}

static void
contour_add_segment (const SitContour   *contour,
                     SitPathBuilder     *builder,
                     gboolean            emit_move_to,
                     const SitPathPoint *start,
                     const SitPathPoint *end)
{
  AddSegmentData sd;

  sd.builder = builder;
  sd.emit_move_to = emit_move_to;
  sd.start = *start;
  sd.end = *end;
  sd.idx = 0;

  sit_contour_foreach (contour, add_segment_cb, &sd);
}

static inline gboolean
maybe_emit_line (const graphene_point_t pts[2],
                 SitPathForeachFunc     func,
                 gpointer               user_data)
{
  if (graphene_point_equal (&pts[0], &pts[1]))
    return TRUE;

  return func (SIT_PATH_LINE, pts, 2, 0.f, user_data);
}

static inline gboolean
maybe_emit_conic (const graphene_point_t pts[3],
                  float                  weight,
                  SitPathForeachFunc     func,
                  gpointer               user_data)
{
  if (graphene_point_equal (&pts[0], &pts[1]))
    {
      if (graphene_point_equal (&pts[1], &pts[2]))
        return TRUE;
      else
        return func (SIT_PATH_LINE, &pts[1], 2, 0.f, user_data);
    }
  else if (graphene_point_equal (&pts[1], &pts[2]))
    return func (SIT_PATH_LINE, &pts[0], 2, 0.f, user_data);

  return func (SIT_PATH_CONIC, pts, 3, weight, user_data);
}

/* Assumes a closed contour */
static void
apply_corner_direction (SitPathDirection  direction,
                        gsize            *idx,
                        float            *t,
                        gsize             n_ops)
{
  if (*t == 0 &&
      (direction == SIT_PATH_FROM_START || direction == SIT_PATH_TO_START))
    {
      if (*idx > 1)
        *idx = *idx - 1;
      else
        *idx = n_ops - 1;
      *t = 1;
    }
  else if (*t == 1 &&
           (direction == SIT_PATH_FROM_END || direction == SIT_PATH_TO_END))
    {
      if (*idx < n_ops - 1)
        *idx = *idx + 1;
      else
        *idx = 1;
      *t = 0;
    }
}

/* }}} */
/* {{{ Default implementations */

static gsize
sit_contour_get_size_default (const SitContour *contour)
{
  return contour->klass->struct_size;
}

static gboolean
foreach_print (SitPathOperation        op,
               const graphene_point_t *pts,
               gsize                   n_pts,
               float                   weight,
               gpointer                data)
{
  GString *string = data;

  switch (op)
    {
    case SIT_PATH_MOVE:
      _g_string_append_point (string, "M ", &pts[0]);
      break;

    case SIT_PATH_CLOSE:
      g_string_append (string, " Z");
      break;

    case SIT_PATH_LINE:
      _g_string_append_point (string, " L ", &pts[1]);
      break;

    case SIT_PATH_QUAD:
      _g_string_append_point (string, " Q ", &pts[1]);
      _g_string_append_point (string, ", ", &pts[2]);
      break;

    case SIT_PATH_CUBIC:
      _g_string_append_point (string, " C ", &pts[1]);
      _g_string_append_point (string, ", ", &pts[2]);
      _g_string_append_point (string, ", ", &pts[3]);
      break;

    case SIT_PATH_CONIC:
      _g_string_append_point (string, " O ", &pts[1]);
      _g_string_append_point (string, ", ", &pts[2]);
      _g_string_append_float (string, ", ", weight);
      break;

    default:
      g_assert_not_reached ();
    }

  return TRUE;
}

static void
sit_contour_print_default (const SitContour *contour,
                           GString          *string)
{
  sit_contour_foreach (contour, foreach_print, string);
}

/* }}} */
/* {{{ Standard */

typedef struct _SitStandardContour SitStandardContour;
struct _SitStandardContour
{
  SitContour contour;

  SitPathFlags flags;

  SitBoundingBox bounds;

  gsize n_ops;
  gsize n_points;
  SitAlignedPoint *points;
  sitpathop ops[];
};

static gsize
sit_standard_contour_compute_size (gsize n_ops,
                                   gsize n_points)
{
  const gsize point_align = G_ALIGNOF (SitAlignedPoint);
  const gsize align = MAX (G_ALIGNOF (SitAlignedPoint),
                           MAX (G_ALIGNOF (gpointer),
                                G_ALIGNOF (SitStandardContour)));
  gsize s = sizeof (SitStandardContour);

  s += sizeof (sitpathop) * n_ops;

  /* The array of points needs to be 8-byte aligned, but on 32-bit,
   * a single entry in ops might only be 4 bytes, so we might need
   * 4 bytes of padding before starting the array of points */
  s += (point_align - (s % point_align));
  s += sizeof (SitAlignedPoint) * n_points;

  return s + (align - (s % align));
}

static void
sit_standard_contour_init (SitContour             *contour,
                           SitPathFlags            flags,
                           const SitAlignedPoint  *points,
                           gsize                   n_points,
                           const sitpathop        *ops,
                           gsize                   n_ops,
                           gssize                  offset);

static void
sit_standard_contour_copy (const SitContour *contour,
                           SitContour       *dest)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  sit_standard_contour_init (dest, self->flags, self->points, self->n_points, self->ops, self->n_ops, 0);
}

static gsize
sit_standard_contour_get_size (const SitContour *contour)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  return sit_standard_contour_compute_size (self->n_ops, self->n_points);
}

static gboolean
sit_standard_contour_foreach (const SitContour   *contour,
                              SitPathForeachFunc  func,
                              gpointer            user_data)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;
  gsize i;

  for (i = 0; i < self->n_ops; i ++)
    {
      if (!sit_pathop_foreach (self->ops[i], func, user_data))
        return FALSE;
    }

  return TRUE;
}

static gboolean
add_reverse (SitPathOperation        op,
             const graphene_point_t *pts,
             gsize                   n_pts,
             float                   weight,
             gpointer                user_data)
{
  SitPathBuilder *builder = user_data;
  SitCurve c, r;

  if (op == SIT_PATH_MOVE)
    return TRUE;

  if (op == SIT_PATH_CLOSE)
    op = SIT_PATH_LINE;

  sit_curve_init_foreach (&c, op, pts, n_pts, weight);
  sit_curve_reverse (&c, &r);
  sit_curve_builder_to (&r, builder);

  return TRUE;
}

static SitContour *
sit_standard_contour_reverse (const SitContour *contour)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;
  SitPathBuilder *builder;
  SitPath *path;
  SitContour *res;

  builder = sit_path_builder_new ();

  sit_path_builder_move_to (builder, self->points[self->n_points - 1].pt.x,
                                     self->points[self->n_points - 1].pt.y);

  for (int i = self->n_ops - 1; i >= 0; i--)
    sit_pathop_foreach (self->ops[i], add_reverse, builder);

  if (self->flags & SIT_PATH_CLOSED)
    sit_path_builder_close (builder);

  path = sit_path_builder_free_to_path (builder);

  g_assert (sit_path_get_n_contours (path) == 1);

  res = sit_contour_dup (sit_path_get_contour (path, 0));

  sit_path_unref (path);

  return res;
}

static SitPathFlags
sit_standard_contour_get_flags (const SitContour *contour)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  return self->flags;
}

static gboolean
sit_standard_contour_get_bounds (const SitContour *contour,
                                 SitBoundingBox   *bounds)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  if (self->n_points == 0)
    return FALSE;

  *bounds = self->bounds;

  return bounds->max.x > bounds->min.x && bounds->max.y > bounds->min.y;
}

static gboolean
add_tight_bounds (SitPathOperation        op,
                  const graphene_point_t *pts,
                  gsize                   n_pts,
                  float                   weight,
                  gpointer                user_data)
{
  SitBoundingBox *bounds = user_data;
  SitCurve c;
  SitBoundingBox b;

  if (op == SIT_PATH_MOVE)
    return TRUE;

  sit_curve_init_foreach (&c, op, pts, n_pts, weight);
  sit_curve_get_tight_bounds (&c, &b);
  sit_bounding_box_union (&b, bounds, bounds);

  return TRUE;
}

static gboolean
sit_standard_contour_get_tight_bounds (const SitContour *contour,
                                       SitBoundingBox   *bounds)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  if (self->n_points == 0)
    return FALSE;

  sit_bounding_box_init (bounds, &self->points[0].pt, &self->points[0].pt);
  for (gsize i = 0; i < self->n_ops; i ++)
    sit_pathop_foreach (self->ops[i], add_tight_bounds, bounds);

  return bounds->max.x > bounds->min.x && bounds->max.y > bounds->min.y;
}

static gboolean
sit_standard_contour_get_stroke_bounds (const SitContour *contour,
                                        const SitStroke  *stroke,
                                        SitBoundingBox   *bounds)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  float extra;

  if (self->n_points == 0)
    return FALSE;

  extra = MAX (stroke->line_width, sit_stroke_get_join_width (stroke));

  sit_bounding_box_init (bounds, &GRAPHENE_POINT_INIT (self->bounds.min.x - extra,
                                                       self->bounds.min.y - extra),
                                 &GRAPHENE_POINT_INIT (self->bounds.max.x + extra,
                                                       self->bounds.max.y + extra));

  return TRUE;
}

static int
sit_standard_contour_get_winding (const SitContour       *contour,
                                  const graphene_point_t *point)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  int winding = 0;

  if (!sit_bounding_box_contains_point (&self->bounds, point))
    return 0;

  for (gsize i = 0; i < self->n_ops; i ++)
    {
      SitCurve c;

      if (sit_pathop_op (self->ops[i]) == SIT_PATH_MOVE)
        continue;

      sit_curve_init (&c, self->ops[i]);
      winding += sit_curve_get_crossing (&c, point);
    }

  if ((self->flags & SIT_PATH_CLOSED) == 0)
    {
      SitCurve c;

      sit_curve_init (&c, sit_pathop_encode (SIT_PATH_CLOSE,
                                             (const SitAlignedPoint[]) { self->points[self->n_points - 1],
                                                                         self->points[0] }));

      winding += sit_curve_get_crossing (&c, point);
    }

  return winding;
}

static gsize
sit_standard_contour_get_n_ops (const SitContour *contour)
{
  SitStandardContour *self = (SitStandardContour *) contour;

  return self->n_ops;
}

static gboolean
sit_standard_contour_get_closest_point (const SitContour       *contour,
                                        const graphene_point_t *point,
                                        float                   threshold,
                                        SitPathPoint           *result,
                                        float                  *out_dist)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  unsigned int best_idx = G_MAXUINT;
  float best_t = 0;

  g_assert (sit_pathop_op (self->ops[0]) == SIT_PATH_MOVE);

  if (self->n_ops == 1)
    {
      float dist;

      dist = graphene_point_distance (point, &self->points[0].pt, NULL, NULL);
      if (dist <= threshold)
        {
          *out_dist = dist;
          result->idx = 0;
          result->t = 1;
          return TRUE;
        }

      return FALSE;
    }

  for (gsize i = 0; i < self->n_ops; i ++)
    {
      SitCurve c;
      float distance, t;

      if (sit_pathop_op (self->ops[i]) == SIT_PATH_MOVE)
        continue;

      sit_curve_init (&c, self->ops[i]);
      if (sit_curve_get_closest_point (&c, point, threshold, &distance, &t) &&
          distance < threshold)
        {
          best_idx = i;
          best_t = t;
          threshold = distance;
        }
    }

  if (best_idx != G_MAXUINT)
    {
      *out_dist = threshold;
      result->idx = best_idx;
      result->t = best_t;
      return TRUE;
    }

  return FALSE;
}

static void
sit_standard_contour_get_position (const SitContour   *contour,
                                   const SitPathPoint *point,
                                   graphene_point_t   *position)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  SitCurve curve;

  if (G_UNLIKELY (point->idx == 0))
    {
      *position = self->points[0].pt;
      return;
    }

  sit_curve_init (&curve, self->ops[point->idx]);
  sit_curve_get_point (&curve, point->t, position);
}

static void
sit_standard_contour_get_tangent (const SitContour   *contour,
                                  const SitPathPoint *point,
                                  SitPathDirection    direction,
                                  graphene_vec2_t    *tangent)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  SitCurve curve;
  gsize idx;
  float t;

  if (G_UNLIKELY (point->idx == 0))
    {
      graphene_vec2_init (tangent, 0, 0);
      return;
    }

  idx = point->idx;
  t = point->t;

  if (t == 0 && (direction == SIT_PATH_FROM_START ||
                 direction == SIT_PATH_TO_START))
    {
      /* Look at the previous segment */
      if (idx > 1)
        {
          idx--;
          t = 1;
        }
      else if (self->flags & SIT_PATH_CLOSED)
        {
          idx = self->n_ops - 1;
          t = 1;
        }
    }
  else if (t == 1 && (direction == SIT_PATH_TO_END ||
                      direction == SIT_PATH_FROM_END))
    {
      /* Look at the next segment */
      if (idx < self->n_ops - 1)
        {
          idx++;
          t = 0;
        }
      else if (self->flags & SIT_PATH_CLOSED)
        {
          idx = 1;
          t = 0;
        }
    }

  sit_curve_init (&curve, self->ops[idx]);
  sit_curve_get_tangent (&curve, t, tangent);
  if (direction == SIT_PATH_TO_START || direction == SIT_PATH_FROM_END)
    graphene_vec2_negate (tangent, tangent);
}

static float
sit_standard_contour_get_curvature (const SitContour   *contour,
                                    const SitPathPoint *point,
                                    SitPathDirection    direction,
                                    graphene_point_t   *center)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  SitCurve curve;
  gsize idx;
  float t;

  if (G_UNLIKELY (point->idx == 0))
    return 0;

  idx = point->idx;
  t = point->t;

  if (t == 0 && idx > 1 &&
      (direction == SIT_PATH_FROM_START || direction == SIT_PATH_TO_START))
    {
      idx--;
      t = 1;
    }
  else if (t == 1 && idx + 1 < self->n_ops &&
           (direction == SIT_PATH_FROM_END || direction == SIT_PATH_TO_END))
    {
      idx++;
      t = 0;
    }

  sit_curve_init (&curve, self->ops[idx]);
  return sit_curve_get_curvature (&curve, t, center);
}

static void
sit_standard_contour_add_segment (const SitContour   *contour,
                                  SitPathBuilder     *builder,
                                  gboolean            emit_move_to,
                                  const SitPathPoint *start,
                                  const SitPathPoint *end)
{
  SitStandardContour *self = (SitStandardContour *) contour;
  SitCurve c, c1, c2;

  g_assert (start->idx < self->n_ops);
  g_assert (end->idx < self->n_ops);

  sit_curve_init (&c, self->ops[start->idx]);

  if (start->idx == end->idx)
    {
      sit_curve_segment (&c, start->t, end->t, &c1);
      add_curve (&c1, builder, &emit_move_to);
      return;
    }
  if (start->t == 0)
    {
      add_curve (&c, builder, &emit_move_to);
    }
  else if (start->t < 1)
    {
      sit_curve_split (&c, start->t, &c1, &c2);
      add_curve (&c2, builder, &emit_move_to);
    }

  for (gsize i = start->idx + 1; i < end->idx; i++)
    {
      sit_curve_init (&c, self->ops[i]);
      add_curve (&c, builder, &emit_move_to);
    }

  sit_curve_init (&c, self->ops[end->idx]);
  if (c.op == SIT_PATH_CLOSE)
    c.op = SIT_PATH_LINE;

  if (end->t == 1)
    {
      add_curve (&c, builder, &emit_move_to);
    }
  else if (end->t > 0)
    {
      sit_curve_split (&c, end->t, &c1, &c2);
      add_curve (&c1, builder, &emit_move_to);
    }
}

typedef struct
{
  gsize idx;
  float length0;
  float length1;
  gsize n_samples;
  gsize first;
} CurveMeasure;

typedef struct
{
  float t;
  float length;
} CurvePoint;

typedef struct
{
  GArray *curves;
  GArray *points;
  float tolerance;
} SitStandardContourMeasure;

static void
add_measure (const SitCurve *curve,
             gsize           idx,
             float           length,
             float           tolerance,
             float           t1,
             float           l1,
             GArray         *array,
             int             depth)
{
  SitCurve c;
  float ll, l0;
  float t0;
  CurvePoint *p;

  if (depth > 10)
    goto done;

  /* Check if we can add (t1, length + l1) without further
   * splitting. We check two things:
   * - Is the curve close to a straight line (length-wise) ?
   * - Does the roundtrip length<>t not deviate too much ?
   */

  if (curve->op == SIT_PATH_LINE ||
      curve->op == SIT_PATH_CLOSE)
    goto done;

  p = &g_array_index (array, CurvePoint, array->len - 1);

  t0 = (p->t + t1) / 2;
  if (t0 == p->t  || t0 == t1)
    goto done;

  sit_curve_split (curve, t0, &c, NULL);
  l0 = sit_curve_get_length (&c);
  ll = (p->length + length + l1) / 2;

  if (fabsf (length + l0 - ll) < tolerance)
    {
done:
      g_array_append_val (array, ((CurvePoint) { t1, length + l1 }));
    }
  else
    {
      add_measure (curve, idx, length, tolerance, t0, l0, array, depth + 1);
      add_measure (curve, idx, length, tolerance, t1, l1, array, depth + 1);
    }
}

static int
cmpfloat (const void *p1, const void *p2)
{
  const float *f1 = p1;
  const float *f2 = p2;
  return *f1 < *f2 ? -1 : (*f1 > *f2 ? 1 : 0);
}

static void
add_samples (const SitStandardContour  *self,
             SitStandardContourMeasure *measure,
             CurveMeasure              *curve_measure)
{
  gsize first;
  SitCurve curve;
  float l0, l1;
  float t[3];
  int n;

  g_assert (curve_measure->n_samples == 0);
  g_assert (0 < curve_measure->idx && curve_measure->idx < self->n_ops);

  first = measure->points->len;

  l0 = curve_measure->length0;
  l1 = curve_measure->length1;

  g_array_append_val (measure->points, ((CurvePoint) { 0, l0 } ));

  sit_curve_init (&curve, self->ops[curve_measure->idx]);

  n = sit_curve_get_curvature_points (&curve, t);
  qsort (t, n, sizeof (float), cmpfloat);

  for (int j = 0; j < n; j++)
    {
      float l = sit_curve_get_length_to (&curve, t[j]);
      add_measure (&curve, curve_measure->idx, l0, measure->tolerance, t[j], l, measure->points, 0);
    }

  add_measure (&curve, curve_measure->idx, l0, measure->tolerance, 1, l1 - l0, measure->points, 0);

  curve_measure->first = first;
  curve_measure->n_samples = measure->points->len - first;
}

static void
ensure_samples (const SitStandardContour  *self,
                SitStandardContourMeasure *measure,
                CurveMeasure              *curve_measure)
{
  if (curve_measure->n_samples == 0)
    add_samples (self, measure, curve_measure);
}

static gpointer
sit_standard_contour_init_measure (const SitContour *contour,
                                   float             tolerance,
                                   float            *out_length)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;
  SitStandardContourMeasure *measure;
  float length;

  measure = g_new (SitStandardContourMeasure, 1);

  measure->curves = g_array_new (FALSE, FALSE, sizeof (CurveMeasure));
  measure->points = g_array_new (FALSE, FALSE, sizeof (CurvePoint));
  measure->tolerance = tolerance;

  /* Add a placeholder for the move, so indexes match up */
  g_array_append_val (measure->curves, ((CurveMeasure) { 0, -1, -1, 0, 0 } ));

  length = 0;

  for (gsize i = 1; i < self->n_ops; i++)
    {
      SitCurve curve;
      float l;

      sit_curve_init (&curve, self->ops[i]);
      l = sit_curve_get_length (&curve);

      g_array_append_val (measure->curves, ((CurveMeasure) { i, length, length + l, 0, 0 } ));

      length += l;
    }

  *out_length = length;

  return measure;
}

static void
sit_standard_contour_free_measure (const SitContour *contour,
                                   gpointer          data)
{
  SitStandardContourMeasure *measure = data;

  g_array_free (measure->curves, TRUE);
  g_array_free (measure->points, TRUE);
  g_free (measure);
}

static int
find_curve (gconstpointer a,
            gconstpointer b)
{
  const CurveMeasure *m = a;
  const float distance = *(const float *) b;

  if (distance < m->length0)
    return 1;
  else if (distance > m->length1)
    return -1;
  else
    return 0;
}

static void
sit_standard_contour_get_point (const SitContour *contour,
                                gpointer          measure_data,
                                float             distance,
                                SitPathPoint     *result)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;
  SitStandardContourMeasure *measure = measure_data;
  CurveMeasure *curve_measure;
  gboolean found G_GNUC_UNUSED;
  guint idx;
  gsize i0, i1;
  CurvePoint *p0, *p1;

  if (self->n_ops == 1)
    {
      result->idx = 0;
      result->t = 1;
      return;
    }

  found = g_array_binary_search (measure->curves, &distance, find_curve, &idx);
  g_assert (found);

  curve_measure = &g_array_index (measure->curves, CurveMeasure, idx);
  ensure_samples (self, measure, curve_measure);

  i0 = curve_measure->first;
  i1 = curve_measure->first + curve_measure->n_samples - 1;
  while (i0 + 1 < i1)
    {
      gsize i = (i0 + i1) / 2;
      CurvePoint *p = &g_array_index (measure->points, CurvePoint, i);

      if (p->length < distance)
        i0 = i;
      else if (p->length > distance)
        i1 = i;
      else
        {
          result->idx = curve_measure->idx;
          result->t = p->t;
          g_assert (0 <= result->t && result->t <= 1);
          return;
        }
    }

  p0 = &g_array_index (measure->points, CurvePoint, i0);
  p1 = &g_array_index (measure->points, CurvePoint, i1);

  if (distance >= p1->length)
    {
      if (curve_measure->idx == self->n_ops - 1)
        {
          result->idx = curve_measure->idx;
          result->t = 1;
        }
      else
        {
          result->idx = curve_measure->idx + 1;
          result->t = 0;
        }
    }
  else
    {
      float fraction;

      result->idx = curve_measure->idx;

      fraction = (distance - p0->length) / (p1->length - p0->length);
      g_assert (fraction >= 0 && fraction <= 1);
      result->t = p0->t * (1 - fraction) + p1->t * fraction;
      g_assert (result->t >= 0 && result->t <= 1);
    }
}

static float
sit_standard_contour_get_distance (const SitContour   *contour,
                                   const SitPathPoint *point,
                                   gpointer            measure_data)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;
  SitStandardContourMeasure *measure = measure_data;
  CurveMeasure *curve_measure;
  gsize i0, i1;
  CurvePoint *p0, *p1;
  float fraction;

  if (G_UNLIKELY (point->idx == 0))
    return 0;

  curve_measure = &g_array_index (measure->curves, CurveMeasure, point->idx);
  ensure_samples (self, measure, curve_measure);

  i0 = curve_measure->first;
  i1 = curve_measure->first + curve_measure->n_samples - 1;
  while (i0 + 1 < i1)
    {
      gsize i = (i0 + i1) / 2;
      CurvePoint *p = &g_array_index (measure->points, CurvePoint, i);

      if (p->t > point->t)
       i1 = i;
      else if (p->t < point->t)
       i0 = i;
      else
        return p->length;
    }

  p0 = &g_array_index (measure->points, CurvePoint, i0);
  p1 = &g_array_index (measure->points, CurvePoint, i1);

  g_assert (p0->t <= point->t && point->t <= p1->t);

  fraction = (point->t - p0->t) / (p1->t - p0->t);
  g_assert (fraction >= 0 && fraction <= 1);

  return p0->length * (1 - fraction) + p1->length * fraction;
}

static gboolean
sit_standard_contour_equal (const SitContour *contour1,
                            const SitContour *contour2)
{
  const SitStandardContour *std1 = (const SitStandardContour *) contour1;
  const SitStandardContour *std2 = (const SitStandardContour *) contour2;

  if (std1->n_ops != std2->n_ops || std1->n_points != std2->n_points)
    return FALSE;

  for (gsize i = 0; i < std1->n_ops; i++)
    {
      if (sit_pathop_op (std1->ops[i]) != sit_pathop_op (std2->ops[i]))
        return FALSE;
    }

  for (gsize i = 0; i < std1->n_points; i++)
    {
      if (std1->points[i].pt.x != std2->points[i].pt.x ||
          std1->points[i].pt.y != std2->points[i].pt.y)
        return FALSE;
    }

  return TRUE;
}

static const SitContourClass SIT_STANDARD_CONTOUR_CLASS =
{
  sizeof (SitStandardContour),
  "SitStandardContour",
  sit_standard_contour_copy,
  sit_standard_contour_get_size,
  sit_standard_contour_get_flags,
  sit_contour_print_default,
  sit_standard_contour_get_bounds,
  sit_standard_contour_get_tight_bounds,
  sit_standard_contour_get_stroke_bounds,
  sit_standard_contour_foreach,
  sit_standard_contour_reverse,
  sit_standard_contour_get_winding,
  sit_standard_contour_get_n_ops,
  sit_standard_contour_get_closest_point,
  sit_standard_contour_get_position,
  sit_standard_contour_get_tangent,
  sit_standard_contour_get_curvature,
  sit_standard_contour_add_segment,
  sit_standard_contour_init_measure,
  sit_standard_contour_free_measure,
  sit_standard_contour_get_point,
  sit_standard_contour_get_distance,
  sit_standard_contour_equal,
};

/* You must ensure the contour has enough size allocated,
 * see sit_standard_contour_compute_size()
 */
static void
sit_standard_contour_init (SitContour             *contour,
                           SitPathFlags            flags,
                           const SitAlignedPoint  *points,
                           gsize                   n_points,
                           const sitpathop        *ops,
                           gsize                   n_ops,
                           gssize                  offset)

{
  const gsize align = G_ALIGNOF (SitAlignedPoint);
  SitStandardContour *self = (SitStandardContour *) contour;
  guint8 *points_addr;

  self->contour.klass = &SIT_STANDARD_CONTOUR_CLASS;

  self->flags = flags;
  self->n_ops = n_ops;
  self->n_points = n_points;
  points_addr = (guint8 *) &self->ops[n_ops];
  /* The array of points needs to be 8-byte aligned, but on 32-bit,
   * a single entry in ops might only be 4 bytes, so we might need
   * 4 bytes of padding before starting the array of points. */
  points_addr += align - (((gsize) points_addr) % align);
  self->points = (SitAlignedPoint *) points_addr;
  memcpy (self->points, points, sizeof (graphene_point_t) * n_points);

  offset += self->points - points;
  for (gsize i = 0; i < n_ops; i++)
    self->ops[i] = sit_pathop_encode (sit_pathop_op (ops[i]),
                                      sit_pathop_aligned_points (ops[i]) + offset);

  sit_bounding_box_init (&self->bounds,  &self->points[0].pt, &self->points[0].pt);
  for (gsize i = 1; i < self->n_points; i ++)
    sit_bounding_box_expand (&self->bounds, &self->points[i].pt);
}

SitContour *
sit_standard_contour_new (SitPathFlags            flags,
                          const SitAlignedPoint  *points,
                          gsize                   n_points,
                          const sitpathop        *ops,
                          gsize                   n_ops,
                          gssize                  offset)
{
  SitContour *contour;

  contour = g_malloc0 (sit_standard_contour_compute_size (n_ops, n_points));

  sit_standard_contour_init (contour, flags, points, n_points, ops, n_ops, offset);

  return contour;
}

size_t
sit_contour_get_standard_ops (const SitContour *contour,
                              size_t            n_ops,
                              SitPathOperation *ops)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  if (contour->klass != &SIT_STANDARD_CONTOUR_CLASS)
    return 0;

  for (size_t i = 0; i < MIN (n_ops, self->n_ops); i++)
    ops[i] = sit_pathop_op (self->ops[i]);

  return self->n_ops;
}

size_t
sit_contour_get_standard_points (const SitContour *contour,
                                 size_t            n_points,
                                 graphene_point_t *points)
{
  const SitStandardContour *self = (const SitStandardContour *) contour;

  if (contour->klass != &SIT_STANDARD_CONTOUR_CLASS)
    return 0;

  for (size_t i = 0; i < MIN (n_points, self->n_points); i++)
    points[i] = self->points[i].pt;

  return self->n_points;
}

/* }}} */
/* {{{ Circle */

typedef struct _SitCircleContour SitCircleContour;
struct _SitCircleContour
{
  SitContour contour;

  graphene_point_t center;
  float radius;
  gboolean ccw;
};

static void
sit_circle_contour_copy (const SitContour *contour,
                         SitContour       *dest)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  SitCircleContour *target = (SitCircleContour *) dest;

  *target = *self;
}

static SitPathFlags
sit_circle_contour_get_flags (const SitContour *contour)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  return SIT_PATH_CLOSED |
         (self->radius == 0 ? SIT_PATH_ZERO_LENGTH : 0);
}

static void
sit_circle_contour_print (const SitContour *contour,
                          GString          *string)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  float radius, radius_neg;

  if (self->radius > 0)
    {
      radius = self->radius;
      radius_neg = - self->radius;
    }
  else
    {
      radius = 0.f;
      radius_neg = 0.f;
    }


  _g_string_append_point (string, "M ", &GRAPHENE_POINT_INIT (self->center.x + radius, self->center.y));
  _g_string_append_point (string, " o ", &GRAPHENE_POINT_INIT (0, radius));
  _g_string_append_point (string, ", ", &GRAPHENE_POINT_INIT (radius_neg, radius));
  _g_string_append_float (string, ", ", M_SQRT1_2);
  _g_string_append_point (string, " o ", &GRAPHENE_POINT_INIT (radius_neg, 0));
  _g_string_append_point (string, ", ", &GRAPHENE_POINT_INIT (radius_neg, radius_neg));
  _g_string_append_float (string, ", ", M_SQRT1_2);
  _g_string_append_point (string, " o ", &GRAPHENE_POINT_INIT (0, radius_neg));
  _g_string_append_point (string, ", ", &GRAPHENE_POINT_INIT (radius, radius_neg));
  _g_string_append_float (string, ", ", M_SQRT1_2);
  _g_string_append_point (string, " o ", &GRAPHENE_POINT_INIT (radius, 0));
  _g_string_append_point (string, ", ", &GRAPHENE_POINT_INIT (radius, radius));
  _g_string_append_float (string, ", ", M_SQRT1_2);
  g_string_append (string, " z");
}

static gboolean
sit_circle_contour_get_bounds (const SitContour *contour,
                               SitBoundingBox   *bounds)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  sit_bounding_box_init (bounds,
                         &GRAPHENE_POINT_INIT (self->center.x - self->radius,
                                               self->center.y - self->radius),
                         &GRAPHENE_POINT_INIT (self->center.x + self->radius,
                                               self->center.y + self->radius));

  return TRUE;
}

static gboolean
sit_circle_contour_get_stroke_bounds (const SitContour *contour,
                                      const SitStroke  *stroke,
                                      SitBoundingBox   *bounds)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  sit_bounding_box_init (bounds,
                         &GRAPHENE_POINT_INIT (self->center.x - self->radius - stroke->line_width,
                                               self->center.y - self->radius - stroke->line_width),
                         &GRAPHENE_POINT_INIT (self->center.x + self->radius + stroke->line_width/2,
                                               self->center.y + self->radius + stroke->line_width));

  return TRUE;
}

static gboolean
sit_circle_contour_foreach (const SitContour   *contour,
                            SitPathForeachFunc  func,
                            gpointer            user_data)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  float rx, ry;
  graphene_point_t pts[10];

  rx = ry = self->radius;
  if (self->ccw)
    ry = - self->radius;

  pts[0] = GRAPHENE_POINT_INIT (self->center.x + rx, self->center.y);
  pts[1] = GRAPHENE_POINT_INIT (self->center.x + rx, self->center.y + ry);
  pts[2] = GRAPHENE_POINT_INIT (self->center.x, self->center.y + ry);
  pts[3] = GRAPHENE_POINT_INIT (self->center.x - rx, self->center.y + ry);
  pts[4] = GRAPHENE_POINT_INIT (self->center.x - rx, self->center.y);
  pts[5] = GRAPHENE_POINT_INIT (self->center.x - rx, self->center.y - ry);
  pts[6] = GRAPHENE_POINT_INIT (self->center.x, self->center.y - ry);
  pts[7] = GRAPHENE_POINT_INIT (self->center.x + rx, self->center.y - ry);
  pts[8] = GRAPHENE_POINT_INIT (self->center.x + rx, self->center.y);
  pts[9] = GRAPHENE_POINT_INIT (self->center.x + rx, self->center.y);

  return func (SIT_PATH_MOVE, &pts[0], 1, 0.f, user_data) &&
         maybe_emit_conic (&pts[0], M_SQRT1_2, func, user_data) &&
         maybe_emit_conic (&pts[2], M_SQRT1_2, func, user_data) &&
         maybe_emit_conic (&pts[4], M_SQRT1_2, func, user_data) &&
         maybe_emit_conic (&pts[6], M_SQRT1_2, func, user_data) &&
         func (SIT_PATH_CLOSE, &pts[8], 2, 0.f, user_data);
}

static SitContour *
sit_circle_contour_reverse (const SitContour *contour)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  SitCircleContour *copy;

  copy = g_new0 (SitCircleContour, 1);
  sit_circle_contour_copy (contour, (SitContour *)copy);
  copy->ccw = !self->ccw;

  return (SitContour *)copy;
}

static int
sit_circle_contour_get_winding (const SitContour       *contour,
                                const graphene_point_t *point)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  if (graphene_point_distance (point, &self->center, NULL, NULL) <= self->radius)
    return self->ccw ? -1 : 1;

  return 0;
}

static gsize
sit_circle_contour_get_n_ops (const SitContour *contour)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  /* idx == 0 is the move (which does not really exist here,
   * but sitpath.c assumes there is one).
   */
  return self->radius > 0 ? 6 : 2;
}

static gboolean
sit_circle_contour_get_closest_point (const SitContour       *contour,
                                      const graphene_point_t *point,
                                      float                   threshold,
                                      SitPathPoint           *result,
                                      float                  *out_dist)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  float d, dist, angle, t;
  gsize idx;

  d = graphene_point_distance (&self->center, point, NULL, NULL);
  if (d > self->radius)
    dist = d - self->radius;
  else
    dist = self->radius - d;

  if (dist > threshold)
    return FALSE;

  angle = atan2f (point->y - self->center.y, point->x - self->center.x);

  if (angle < 0)
    angle = 2 * M_PI + angle;

  t = CLAMP (angle / (2 * M_PI), 0, 1);

  if (self->ccw)
    t = 1 - t;

  t = t * 4;
  idx = 1;
  do {
    if (t < 1)
      break;
    t = t - 1;
    idx = idx + 1;
  } while (t != 0);

  result->idx = idx;
  result->t = t;

  *out_dist = dist;

  return TRUE;
}

static void
sit_circle_contour_get_position (const SitContour   *contour,
                                 const SitPathPoint *point,
                                 graphene_point_t   *position)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  gsize idx = point->idx;
  float t = point->t;

  if (self->radius == 0)
    {
      *position = self->center;
      return;
    }

  /* avoid the z */
  if (idx == 5)
    {
      idx = 4;
      t = 1;
    }

  if (self->ccw)
    {
      idx = 5 - idx;
      t = 1 - t;
    }

  if ((idx == 1 && t == 0) || (idx == 4 && t == 1))
    {
      *position = GRAPHENE_POINT_INIT (self->center.x + self->radius, self->center.y);
    }
  else
    {
      float s, c;

      _sincosf (M_PI_2 * ((idx - 1) + t), &s, &c);
      *position = GRAPHENE_POINT_INIT (self->center.x + c * self->radius,
                                       self->center.y + s * self->radius);
    }
}

static void
sit_circle_contour_get_tangent (const SitContour   *contour,
                                const SitPathPoint *point,
                                SitPathDirection    direction,
                                graphene_vec2_t    *tangent)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  graphene_point_t p;

  sit_circle_contour_get_position (contour, point, &p);

  if (direction == SIT_PATH_TO_END || direction == SIT_PATH_FROM_START)
    graphene_vec2_init (tangent, - p.y + self->center.y, p.x - self->center.x);
  else
    graphene_vec2_init (tangent, p.y - self->center.y, - p.x + self->center.x);
  graphene_vec2_normalize (tangent, tangent);
}

static float
sit_circle_contour_get_curvature (const SitContour   *contour,
                                  const SitPathPoint *point,
                                  SitPathDirection    direction,
                                  graphene_point_t   *center)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  if (center)
    *center = self->center;

  if (self->radius == 0)
    return INFINITY;

  return 1.f / self->radius;
}

static void
sit_circle_contour_add_segment (const SitContour   *contour,
                                SitPathBuilder     *builder,
                                gboolean            emit_move_to,
                                const SitPathPoint *start,
                                const SitPathPoint *end)
{
  SitPath *path;
  const SitContour *std;

  path = convert_to_standard_contour (contour);
  std = sit_path_get_contour (path, 0);

  sit_standard_contour_add_segment (std, builder, emit_move_to, start, end);

  sit_path_unref (path);
}

static gpointer
sit_circle_contour_init_measure (const SitContour *contour,
                                 float             tolerance,
                                 float            *out_length)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  *out_length = 2 * M_PI * self->radius;

  return NULL;
}

static void
sit_circle_contour_free_measure (const SitContour *contour,
                                 gpointer          data)
{
}

static void
sit_circle_contour_get_point (const SitContour *contour,
                              gpointer          measure_data,
                              float             distance,
                              SitPathPoint     *result)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  float t;
  gsize idx;

  if (self->radius == 0)
    {
      result->idx = 1;
      result->t = 0;
      return;
    }

  t = distance / (M_PI_2 * self->radius);
  idx = 1;
  do {
    if (t < 1)
      break;

     t = t - 1;
     idx = idx + 1;
  } while (t > 0);

  if (self->ccw)
    {
      idx = 5 - idx;
      t = 1 - t;
    }

  result->idx = idx;
  result->t = t;
}

static float
sit_circle_contour_get_distance (const SitContour   *contour,
                                 const SitPathPoint *point,
                                 gpointer            measure_data)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;
  float t;
  gsize idx;

  if (self->radius == 0)
    return 0;

  idx = point->idx;
  t = point->t;

  if (self->ccw)
    {
      idx = 5 - idx;
      t = 1 - t;
    }

  return M_PI_2 * self->radius * (idx - 1 + t);
}

static gboolean
sit_circle_contour_equal (const SitContour *contour1,
                          const SitContour *contour2)
{
  const SitCircleContour *c1 = (const SitCircleContour *) contour1;
  const SitCircleContour *c2 = (const SitCircleContour *) contour2;

  return c1->radius == c2->radius &&
         c1->center.x == c2->center.x &&
         c1->center.y == c2->center.y &&
         c1->ccw == c2->ccw;
}

static const SitContourClass SIT_CIRCLE_CONTOUR_CLASS =
{
  sizeof (SitCircleContour),
  "SitCircleContour",
  sit_circle_contour_copy,
  sit_contour_get_size_default,
  sit_circle_contour_get_flags,
  sit_circle_contour_print,
  sit_circle_contour_get_bounds,
  sit_circle_contour_get_bounds,
  sit_circle_contour_get_stroke_bounds,
  sit_circle_contour_foreach,
  sit_circle_contour_reverse,
  sit_circle_contour_get_winding,
  sit_circle_contour_get_n_ops,
  sit_circle_contour_get_closest_point,
  sit_circle_contour_get_position,
  sit_circle_contour_get_tangent,
  sit_circle_contour_get_curvature,
  sit_circle_contour_add_segment,
  sit_circle_contour_init_measure,
  sit_circle_contour_free_measure,
  sit_circle_contour_get_point,
  sit_circle_contour_get_distance,
  sit_circle_contour_equal,
};

SitContour *
sit_circle_contour_new (const graphene_point_t *center,
                        float                   radius)
{
  SitCircleContour *self;

  g_assert (radius >= 0);

  self = g_new0 (SitCircleContour, 1);

  self->contour.klass = &SIT_CIRCLE_CONTOUR_CLASS;

  self->center = *center;
  self->radius = radius;
  self->ccw = FALSE;

  return (SitContour *) self;
}

gboolean
sit_contour_get_circle (const SitContour *contour,
                        graphene_point_t *center,
                        float            *radius,
                        gboolean         *ccw)
{
  const SitCircleContour *self = (const SitCircleContour *) contour;

  if (contour->klass != &SIT_CIRCLE_CONTOUR_CLASS)
    return FALSE;

  *center = self->center;
  *radius = self->radius;
  *ccw = self->ccw;

  return TRUE;
}

/* }}} */
/* {{{ Rectangle */

typedef struct _SitRectContour SitRectContour;
struct _SitRectContour
{
  SitContour contour;

  float x;
  float y;
  float width;
  float height;

  gsize n_ops;
};

static void
sit_rect_contour_copy (const SitContour *contour,
                       SitContour       *dest)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  SitRectContour *target = (SitRectContour *) dest;

  *target = *self;
}

static SitPathFlags
sit_rect_contour_get_flags (const SitContour *contour)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  return SIT_PATH_FLAT |
         SIT_PATH_CLOSED |
         (self->width == 0 && self->height == 0 ? SIT_PATH_ZERO_LENGTH : 0);
}

static void
sit_rect_contour_print (const SitContour *contour,
                        GString          *string)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  _g_string_append_point (string, "M ", &GRAPHENE_POINT_INIT (self->x, self->y));
  _g_string_append_float (string, " h ", self->width);
  _g_string_append_float (string, " v ", self->height);
  _g_string_append_float (string, " h ", - self->width);
  g_string_append (string, " z");
}

static gboolean
sit_rect_contour_get_bounds (const SitContour *contour,
                             SitBoundingBox   *bounds)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  sit_bounding_box_init (bounds,
                         &GRAPHENE_POINT_INIT (self->x, self->y),
                         &GRAPHENE_POINT_INIT (self->x + self->width, self->y + self->height));

  return TRUE;
}

static gboolean
sit_rect_contour_get_stroke_bounds (const SitContour *contour,
                                    const SitStroke  *stroke,
                                    SitBoundingBox   *bounds)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  graphene_rect_t rect;

  graphene_rect_init (&rect, self->x, self->y, self->width, self->height);
  graphene_rect_inset (&rect, - 0.5 * stroke->line_width, - 0.5 * stroke->line_width);
  sit_bounding_box_init_from_rect (bounds, &rect);

  return TRUE;
}

static gboolean
sit_rect_contour_foreach (const SitContour   *contour,
                          SitPathForeachFunc  func,
                          gpointer            user_data)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  graphene_point_t pts[] = {
    GRAPHENE_POINT_INIT (self->x,               self->y),
    GRAPHENE_POINT_INIT (self->x + self->width, self->y),
    GRAPHENE_POINT_INIT (self->x + self->width, self->y + self->height),
    GRAPHENE_POINT_INIT (self->x,               self->y + self->height),
    GRAPHENE_POINT_INIT (self->x,               self->y)
  };

  return func (SIT_PATH_MOVE, &pts[0], 1, 0.f, user_data) &&
         maybe_emit_line (&pts[0], func, user_data) &&
         maybe_emit_line (&pts[1], func, user_data) &&
         maybe_emit_line (&pts[2], func, user_data) &&
         func (SIT_PATH_CLOSE, &pts[3], 2, 0.f, user_data);
}

static SitContour *
sit_rect_contour_reverse (const SitContour *contour)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  return sit_rect_contour_new (&GRAPHENE_RECT_INIT (self->x + self->width,
                                                    self->y,
                                                    - self->width,
                                                    self->height));
}

static int
sit_rect_contour_get_winding (const SitContour       *contour,
                              const graphene_point_t *point)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  graphene_rect_t rect;

  graphene_rect_init (&rect, self->x, self->y, self->width, self->height);

  if (graphene_rect_contains_point (&rect, point))
    {
      if ((self->width < 0) != (self->height < 0))
        return -1;
      else
        return 1;
    }

  return 0;
}

static gsize
sit_rect_contour_get_n_ops (const SitContour *contour)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  return self->n_ops;
}

static gboolean
sit_rect_contour_get_closest_point (const SitContour       *contour,
                                    const graphene_point_t *point,
                                    float                   threshold,
                                    SitPathPoint           *result,
                                    float                  *out_dist)
{
  return contour_get_closest_point (contour, point, threshold, result, out_dist);
}

static void
sit_rect_contour_get_position (const SitContour   *contour,
                               const SitPathPoint *point,
                               graphene_point_t   *position)
{
  SitCurve curve;

  contour_init_curve (contour, point->idx, &curve);
  sit_curve_get_point (&curve, point->t, position);
}

static void
sit_rect_contour_get_tangent (const SitContour   *contour,
                              const SitPathPoint *point,
                              SitPathDirection    direction,
                              graphene_vec2_t    *tangent)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  gsize idx = point->idx;
  float t = point->t;
  SitCurve curve;

  apply_corner_direction (direction, &idx, &t, self->n_ops);
  contour_init_curve (contour, idx, &curve);
  sit_curve_get_tangent (&curve, t, tangent);
  if (direction == SIT_PATH_TO_START || direction == SIT_PATH_FROM_END)
    graphene_vec2_negate (tangent, tangent);
}

static float
sit_rect_contour_get_curvature (const SitContour   *contour,
                                const SitPathPoint *point,
                                SitPathDirection    direction,
                                graphene_point_t   *center)
{
  return 0;
}

static void
sit_rect_contour_add_segment (const SitContour   *contour,
                              SitPathBuilder     *builder,
                              gboolean            emit_move_to,
                              const SitPathPoint *start,
                              const SitPathPoint *end)
{
  contour_add_segment (contour, builder, emit_move_to, start, end);
}

static gpointer
sit_rect_contour_init_measure (const SitContour *contour,
                               float             tolerance,
                               float            *out_length)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  *out_length = 2 * (fabsf (self->width) + fabsf (self->height));

  return NULL;
}

static void
sit_rect_contour_free_measure (const SitContour *contour,
                               gpointer          data)
{
}

static inline int
rect_contour_get_sides (const SitRectContour *self,
                        float                 sides[5])
{
  int n_sides = 0;

  sides[n_sides++] = 0;

  if (self->width != 0)
    sides[n_sides++] = fabsf (self->width);
  if (self->height != 0)
    sides[n_sides++] = fabsf (self->height);
  if (self->width != 0)
    sides[n_sides++] = fabsf (self->width);

  sides[n_sides++] = fabsf (self->height);

  return n_sides;
}

static void
sit_rect_contour_get_point (const SitContour *contour,
                            gpointer          measure_data,
                            float             distance,
                            SitPathPoint     *result)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  float sides[5];
  int n_sides = 0;

  if (distance == 0)
    {
      result->idx = 1;
      result->t  = 0;
      return;
    }

  n_sides = rect_contour_get_sides (self, sides);

  for (int i = 0; i < n_sides; i++)
    {
      if (distance <= sides[i])
        {
          result->idx = i;
          result->t = distance / sides[i];
          return;
        }

      distance -= sides[i];
    }

  result->idx = n_sides - 1;
  result->t = 1;
}

static float
sit_rect_contour_get_distance (const SitContour   *contour,
                               const SitPathPoint *point,
                               gpointer            measure_data)
{
  const SitRectContour *self = (const SitRectContour *) contour;
  float sides[5];
  int n_sides G_GNUC_UNUSED;
  float distance;

  n_sides = rect_contour_get_sides (self, sides);

  g_assert (point->idx < n_sides);

  distance = 0;

  for (int i = 0; i < point->idx; i++)
    distance += sides[i];

  distance += point->t * sides[point->idx];

  return distance;
}

static gboolean
sit_rect_contour_equal (const SitContour *contour1,
                        const SitContour *contour2)
{
  const SitRectContour *c1 = (const SitRectContour *) contour1;
  const SitRectContour *c2 = (const SitRectContour *) contour2;

  return c1->x == c2->x &&
         c1->y == c2->y &&
         c1->width == c2->width &&
         c1->height == c2->height;
}

static const SitContourClass SIT_RECT_CONTOUR_CLASS =
{
  sizeof (SitRectContour),
  "SitRectContour",
  sit_rect_contour_copy,
  sit_contour_get_size_default,
  sit_rect_contour_get_flags,
  sit_rect_contour_print,
  sit_rect_contour_get_bounds,
  sit_rect_contour_get_bounds,
  sit_rect_contour_get_stroke_bounds,
  sit_rect_contour_foreach,
  sit_rect_contour_reverse,
  sit_rect_contour_get_winding,
  sit_rect_contour_get_n_ops,
  sit_rect_contour_get_closest_point,
  sit_rect_contour_get_position,
  sit_rect_contour_get_tangent,
  sit_rect_contour_get_curvature,
  sit_rect_contour_add_segment,
  sit_rect_contour_init_measure,
  sit_rect_contour_free_measure,
  sit_rect_contour_get_point,
  sit_rect_contour_get_distance,
  sit_rect_contour_equal,
};

SitContour *
sit_rect_contour_new (const graphene_rect_t *rect)
{
  SitRectContour *self;
  gsize n_ops[] = { 2, 3, 5 };

  self = g_new0 (SitRectContour, 1);

  self->contour.klass = &SIT_RECT_CONTOUR_CLASS;

  self->x = rect->origin.x;
  self->y = rect->origin.y;
  self->width = rect->size.width;
  self->height = rect->size.height;
  self->n_ops = n_ops[(self->width != 0) + (self->height != 0)];

  return (SitContour *) self;
}

gboolean
sit_contour_get_rect (const SitContour *contour,
                      graphene_rect_t  *rect)
{
  const SitRectContour *self = (const SitRectContour *) contour;

  if (contour->klass != &SIT_RECT_CONTOUR_CLASS)
    return FALSE;

  rect->origin.x = self->x;
  rect->origin.y = self->y;
  rect->size.width = self->width;
  rect->size.height = self->height;

  return TRUE;
}

/* }}} */
/* {{{ Rounded Rectangle */

typedef struct _SitRoundedRectContour SitRoundedRectContour;
struct _SitRoundedRectContour
{
  SitContour contour;

  SitRoundedRect rect;
  gboolean ccw;
  gsize n_ops;
};

static void
sit_rounded_rect_contour_copy (const SitContour *contour,
                               SitContour       *dest)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  SitRoundedRectContour *target = (SitRoundedRectContour *) dest;

  *target = *self;
}

static SitPathFlags
sit_rounded_rect_contour_get_flags (const SitContour *contour)
{
  return SIT_PATH_CLOSED;
}

static gboolean
sit_rounded_rect_contour_get_bounds (const SitContour *contour,
                                     SitBoundingBox   *bounds)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;

  sit_bounding_box_init_from_rect (bounds, &self->rect.bounds);

  return TRUE;
}

static gboolean
sit_rounded_rect_contour_get_tight_bounds (const SitContour *contour,
                                           SitBoundingBox   *bounds)
{
  SitPath *path;
  graphene_rect_t b;
  gboolean ret;

  path = convert_to_standard_contour (contour);
  ret = sit_path_get_tight_bounds (path, &b);
  sit_bounding_box_init_from_rect (bounds, &b);
  sit_path_unref (path);

  return ret;
}
static gboolean
sit_rounded_rect_contour_get_stroke_bounds (const SitContour *contour,
                                            const SitStroke  *stroke,
                                            SitBoundingBox   *bounds)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  SitBoundingBox b;

  sit_bounding_box_init_from_rect (&b, &self->rect.bounds);
  sit_bounding_box_init (bounds,
                         &GRAPHENE_POINT_INIT (b.min.x - stroke->line_width,
                                               b.min.y - stroke->line_width),
                         &GRAPHENE_POINT_INIT (b.max.x + stroke->line_width,
                                               b.max.y + stroke->line_width));

  return TRUE;
}

static void
get_rounded_rect_points (const SitRoundedRect *rect,
                         graphene_point_t     *pts)
{
  pts[0] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->corner[SIT_RECT_CORNER_TOP_LEFT].width, rect->bounds.origin.y);
  pts[1] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width - rect->corner[SIT_RECT_CORNER_TOP_RIGHT].width, rect->bounds.origin.y);
  pts[2] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width, rect->bounds.origin.y);
  pts[3] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width, rect->bounds.origin.y + rect->corner[SIT_RECT_CORNER_TOP_RIGHT].height);
  pts[4] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width, rect->bounds.origin.y + rect->bounds.size.height - rect->corner[SIT_RECT_CORNER_BOTTOM_RIGHT].height);
  pts[5] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width, rect->bounds.origin.y + rect->bounds.size.height);
  pts[6] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->bounds.size.width - rect->corner[SIT_RECT_CORNER_BOTTOM_RIGHT].width, rect->bounds.origin.y + rect->bounds.size.height);
  pts[7] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->corner[SIT_RECT_CORNER_BOTTOM_LEFT].width, rect->bounds.origin.y + rect->bounds.size.height);
  pts[8] = GRAPHENE_POINT_INIT (rect->bounds.origin.x, rect->bounds.origin.y + rect->bounds.size.height);
  pts[9] = GRAPHENE_POINT_INIT (rect->bounds.origin.x, rect->bounds.origin.y + rect->bounds.size.height - rect->corner[SIT_RECT_CORNER_BOTTOM_LEFT].height);
  pts[10] = GRAPHENE_POINT_INIT (rect->bounds.origin.x, rect->bounds.origin.y + rect->corner[SIT_RECT_CORNER_TOP_LEFT].height);
  pts[11] = GRAPHENE_POINT_INIT (rect->bounds.origin.x, rect->bounds.origin.y);
  pts[12] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->corner[SIT_RECT_CORNER_TOP_LEFT].width, rect->bounds.origin.y);
  pts[13] = GRAPHENE_POINT_INIT (rect->bounds.origin.x + rect->corner[SIT_RECT_CORNER_TOP_LEFT].width, rect->bounds.origin.y);
}

static gboolean
sit_rounded_rect_contour_foreach (const SitContour   *contour,
                                  SitPathForeachFunc  func,
                                  gpointer            user_data)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  graphene_point_t pts[14];

  get_rounded_rect_points (&self->rect, pts);
  if (self->ccw)
    {
      graphene_point_t p;
#define SWAP(a,b,c) a = b; b = c; c = a;
      SWAP (p, pts[1], pts[11]);
      SWAP (p, pts[2], pts[10]);
      SWAP (p, pts[3], pts[9]);
      SWAP (p, pts[4], pts[8]);
      SWAP (p, pts[5], pts[7]);
#undef SWAP

      return func (SIT_PATH_MOVE, &pts[0], 1, 0.f, user_data) &&
             maybe_emit_conic (&pts[0], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[2], func, user_data) &&
             maybe_emit_conic (&pts[3], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[5], func, user_data) &&
             maybe_emit_conic (&pts[6], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[8], func, user_data) &&
             maybe_emit_conic (&pts[9], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[11], func, user_data) &&
             func (SIT_PATH_CLOSE, &pts[12], 2, 0.f, user_data);
    }
  else
    {
      return func (SIT_PATH_MOVE, &pts[0], 1, 0.f, user_data) &&
             maybe_emit_line (&pts[0], func, user_data) &&
             maybe_emit_conic (&pts[1], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[3], func, user_data) &&
             maybe_emit_conic (&pts[4], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[6], func, user_data) &&
             maybe_emit_conic (&pts[7], M_SQRT1_2, func, user_data) &&
             maybe_emit_line (&pts[9], func, user_data) &&
             maybe_emit_conic (&pts[10], M_SQRT1_2, func, user_data) &&
             func (SIT_PATH_CLOSE, &pts[12], 2, 0.f, user_data);
    }
}

static SitContour *
sit_rounded_rect_contour_reverse (const SitContour *contour)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  SitRoundedRectContour *copy;

  copy = g_new0 (SitRoundedRectContour, 1);
  sit_rounded_rect_contour_copy (contour, (SitContour *)copy);
  copy->ccw = !self->ccw;

  return (SitContour *)copy;
}

static int
sit_rounded_rect_contour_get_winding (const SitContour       *contour,
                                      const graphene_point_t *point)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;

  if (sit_rounded_rect_contains_point (&self->rect, point))
    return self->ccw ? -1 : 1;

  return 0;
}

static gsize
sit_rounded_rect_contour_get_n_ops (const SitContour *contour)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;

  return self->n_ops;
}

static gboolean
sit_rounded_rect_contour_get_closest_point (const SitContour       *contour,
                                            const graphene_point_t *point,
                                            float                   threshold,
                                            SitPathPoint           *result,
                                            float                  *out_dist)
{
  return contour_get_closest_point (contour, point, threshold, result, out_dist);
}

static void
sit_rounded_rect_contour_get_position (const SitContour   *contour,
                                       const SitPathPoint *point,
                                       graphene_point_t   *position)
{
  SitCurve curve;

  contour_init_curve (contour, point->idx, &curve);
  sit_curve_get_point (&curve, point->t, position);
}

static void
sit_rounded_rect_contour_get_tangent (const SitContour   *contour,
                                      const SitPathPoint *point,
                                      SitPathDirection    direction,
                                      graphene_vec2_t    *tangent)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  gsize idx = point->idx;
  float t = point->t;
  SitCurve curve;

  /* Avoid the z, since it has length 0 and won't give us a tangent */
  if (idx == self->n_ops - 1)
    {
      idx = self->n_ops - 2;
      t = 1;
    }

  apply_corner_direction (direction, &idx, &t, self->n_ops - 1);
  contour_init_curve (contour, idx, &curve);
  sit_curve_get_tangent (&curve, t, tangent);
  if (direction == SIT_PATH_TO_START || direction == SIT_PATH_FROM_END)
    graphene_vec2_negate (tangent, tangent);
}

static float
sit_rounded_rect_contour_get_curvature (const SitContour   *contour,
                                        const SitPathPoint *point,
                                        SitPathDirection    direction,
                                        graphene_point_t   *center)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;
  SitCurve curve;
  gsize idx = point->idx;
  float t = point->t;

  /* Avoid the z, since it has length 0 and won't give us curvature */
  if (idx == self->n_ops - 1)
    {
      idx = self->n_ops - 2;
      t = 1;
    }

  apply_corner_direction (direction, &idx, &t, self->n_ops - 1);
  contour_init_curve (contour, idx, &curve);
  return sit_curve_get_curvature (&curve, t, center);
}

static void
sit_rounded_rect_contour_add_segment (const SitContour   *contour,
                                      SitPathBuilder     *builder,
                                      gboolean            emit_move_to,
                                      const SitPathPoint *start,
                                      const SitPathPoint *end)
{
  contour_add_segment (contour, builder, emit_move_to, start, end);
}

typedef struct
{
  SitContour *contour;
  gpointer measure_data;
} RoundedRectMeasureData;

static gpointer
sit_rounded_rect_contour_init_measure (const SitContour *contour,
                                       float             tolerance,
                                       float            *out_length)
{
  RoundedRectMeasureData *data;
  SitPath *path;

  path = convert_to_standard_contour (contour);
  data = g_new (RoundedRectMeasureData, 1);
  data->contour = sit_contour_dup (sit_path_get_contour (path, 0));
  data->measure_data = sit_standard_contour_init_measure (data->contour, tolerance, out_length);
  sit_path_unref (path);

  return data;
}

static void
sit_rounded_rect_contour_free_measure (const SitContour *contour,
                                       gpointer          measure_data)
{
  RoundedRectMeasureData *data = measure_data;

  sit_standard_contour_free_measure (data->contour, data->measure_data);
  g_free (data->contour);
  g_free (data);
}

static void
sit_rounded_rect_contour_get_point (const SitContour *contour,
                                    gpointer          measure_data,
                                    float             distance,
                                    SitPathPoint     *result)
{
  RoundedRectMeasureData *data = measure_data;

  sit_standard_contour_get_point (data->contour, data->measure_data, distance, result);
}

static float
sit_rounded_rect_contour_get_distance (const SitContour   *contour,
                                       const SitPathPoint *point,
                                       gpointer            measure_data)
{
  RoundedRectMeasureData *data = measure_data;

  return sit_standard_contour_get_distance (data->contour, point, data->measure_data);
}

static gboolean
sit_rounded_rect_contour_equal (const SitContour *contour1,
                                const SitContour *contour2)
{
  const SitRoundedRectContour *c1 = (const SitRoundedRectContour *) contour1;
  const SitRoundedRectContour *c2 = (const SitRoundedRectContour *) contour2;

  return sit_rounded_rect_equal (&c1->rect, &c2->rect) && c1->ccw == c2->ccw;
}

static const SitContourClass SIT_ROUNDED_RECT_CONTOUR_CLASS =
{
  sizeof (SitRoundedRectContour),
  "SitRoundedRectContour",
  sit_rounded_rect_contour_copy,
  sit_contour_get_size_default,
  sit_rounded_rect_contour_get_flags,
  sit_contour_print_default,
  sit_rounded_rect_contour_get_bounds,
  sit_rounded_rect_contour_get_tight_bounds,
  sit_rounded_rect_contour_get_stroke_bounds,
  sit_rounded_rect_contour_foreach,
  sit_rounded_rect_contour_reverse,
  sit_rounded_rect_contour_get_winding,
  sit_rounded_rect_contour_get_n_ops,
  sit_rounded_rect_contour_get_closest_point,
  sit_rounded_rect_contour_get_position,
  sit_rounded_rect_contour_get_tangent,
  sit_rounded_rect_contour_get_curvature,
  sit_rounded_rect_contour_add_segment,
  sit_rounded_rect_contour_init_measure,
  sit_rounded_rect_contour_free_measure,
  sit_rounded_rect_contour_get_point,
  sit_rounded_rect_contour_get_distance,
  sit_rounded_rect_contour_equal,
};

static gsize
rounded_rect_compute_n_ops (const SitRoundedRect *rect)
{
  graphene_point_t pts[14];
  gsize n_ops;

  get_rounded_rect_points (rect, pts);

  n_ops = 2;

  if (!graphene_point_equal (&pts[0], &pts[1]))
    n_ops++;

  if (!graphene_point_equal (&pts[1], &pts[2]) ||
      !graphene_point_equal (&pts[2], &pts[3]))
    n_ops++;

  if (!graphene_point_equal (&pts[3], &pts[4]))
    n_ops++;

  if (!graphene_point_equal (&pts[4], &pts[5]) ||
      !graphene_point_equal (&pts[5], &pts[6]))
    n_ops++;

  if (!graphene_point_equal (&pts[6], &pts[7]))
    n_ops++;

  if (!graphene_point_equal (&pts[7], &pts[8]) ||
      !graphene_point_equal (&pts[8], &pts[9]))
    n_ops++;

  if (!graphene_point_equal (&pts[9], &pts[10]))
    n_ops++;

  if (!graphene_point_equal (&pts[10], &pts[11]) ||
      !graphene_point_equal (&pts[11], &pts[12]))
    n_ops++;

  return n_ops;
}

SitContour *
sit_rounded_rect_contour_new (const SitRoundedRect *rect)
{
  SitRoundedRectContour *self;

  self = g_new0 (SitRoundedRectContour, 1);

  self->contour.klass = &SIT_ROUNDED_RECT_CONTOUR_CLASS;

  self->rect = *rect;
  sit_rounded_rect_normalize (&self->rect);

  self->n_ops = rounded_rect_compute_n_ops (&self->rect);

  return (SitContour *) self;
}

gboolean
sit_contour_get_rounded_rect (const SitContour *contour,
                              SitRoundedRect   *rect)
{
  const SitRoundedRectContour *self = (const SitRoundedRectContour *) contour;

  if (contour->klass != &SIT_ROUNDED_RECT_CONTOUR_CLASS)
    return FALSE;

  *rect = self->rect;

  return TRUE;
}

/* }}} */
/* {{{ API */

const char *
sit_contour_get_type_name (const SitContour *self)
{
  return self->klass->type_name;
}

gsize
sit_contour_get_size (const SitContour *self)
{
  return self->klass->get_size (self);
}

void
sit_contour_copy (SitContour       *dest,
                  const SitContour *src)
{
  src->klass->copy (src, dest);
}

SitContour *
sit_contour_dup (const SitContour *src)
{
  SitContour *copy;

  copy = g_malloc0 (sit_contour_get_size (src));
  sit_contour_copy (copy, src);

  return copy;
}

SitContour *
sit_contour_reverse (const SitContour *src)
{
  return src->klass->reverse (src);
}

SitPathFlags
sit_contour_get_flags (const SitContour *self)
{
  return self->klass->get_flags (self);
}

void
sit_contour_print (const SitContour *self,
                   GString          *string)
{
  self->klass->print (self, string);
}

gboolean
sit_contour_get_bounds (const SitContour *self,
                        SitBoundingBox   *bounds)
{
  return self->klass->get_bounds (self, bounds);
}

gboolean
sit_contour_get_tight_bounds (const SitContour *self,
                              SitBoundingBox   *bounds)
{
  return self->klass->get_tight_bounds (self, bounds);
}

gboolean
sit_contour_get_stroke_bounds (const SitContour *self,
                               const SitStroke  *stroke,
                               SitBoundingBox   *bounds)
{
  return self->klass->get_stroke_bounds (self, stroke, bounds);
}

gboolean
sit_contour_foreach (const SitContour   *self,
                     SitPathForeachFunc  func,
                     gpointer            user_data)
{
  return self->klass->foreach (self, func, user_data);
}

int
sit_contour_get_winding (const SitContour       *self,
                         const graphene_point_t *point)
{
  return self->klass->get_winding (self, point);
}

gboolean
sit_contour_get_closest_point (const SitContour       *self,
                               const graphene_point_t *point,
                               float                   threshold,
                               SitPathPoint           *result,
                               float                  *out_dist)
{
  return self->klass->get_closest_point (self, point, threshold, result, out_dist);
}

/* Not related to how many curves foreach produces.
 *
 * SitPath assumes that the start- and endpoints
 * of a contour are { x, 1, 0 } and { x, n_ops - 1, 1 }.
 *
 * While the standard and rounded rect contours use
 * one point per op, the circle contour uses a single
 * 'segment' in path points, with a t that ranges
 * from 0 to 1 to cover the angles from 0 to 360 (or
 * 360 to 0 in the ccw case).
 */
gsize
sit_contour_get_n_ops (const SitContour *self)
{
  return self->klass->get_n_ops (self);
}

void
sit_contour_get_position (const SitContour   *self,
                          const SitPathPoint *point,
                          graphene_point_t   *pos)
{
  self->klass->get_position (self, point, pos);
}

void
sit_contour_get_tangent (const SitContour   *self,
                         const SitPathPoint *point,
                         SitPathDirection    direction,
                         graphene_vec2_t    *tangent)
{
  self->klass->get_tangent (self, point, direction, tangent);
}

float
sit_contour_get_curvature (const SitContour   *self,
                           const SitPathPoint *point,
                           SitPathDirection    direction,
                           graphene_point_t   *center)
{
  return self->klass->get_curvature (self, point, direction, center);
}

void
sit_contour_add_segment (const SitContour   *self,
                         SitPathBuilder     *builder,
                         gboolean            emit_move_to,
                         const SitPathPoint *start,
                         const SitPathPoint *end)
{
  self->klass->add_segment (self, builder, emit_move_to, start, end);
}

gpointer
sit_contour_init_measure (const SitContour *self,
                          float             tolerance,
                          float            *out_length)
{
  return self->klass->init_measure (self, tolerance, out_length);
}

void
sit_contour_free_measure (const SitContour *self,
                          gpointer          data)
{
  self->klass->free_measure (self, data);
}

void
sit_contour_get_point (const SitContour *self,
                       gpointer          measure_data,
                       float             distance,
                       SitPathPoint     *result)
{
  self->klass->get_point (self, measure_data, distance, result);
}

float
sit_contour_get_distance (const SitContour   *self,
                          const SitPathPoint *point,
                          gpointer            measure_data)
{
  return self->klass->get_distance (self, point, measure_data);
}

gboolean
sit_contour_equal (const SitContour *contour1,
                   const SitContour *contour2)
{
  if (contour1->klass != contour2->klass)
    return FALSE;

  return contour1->klass->equal (contour1, contour2);
}

/* }}} */

/* vim:set foldmethod=marker: */
