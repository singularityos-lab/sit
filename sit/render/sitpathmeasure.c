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

#include "sitpathmeasure.h"

#include "sitpathbuilder.h"
#include "sitpathpointprivate.h"
#include "sitcontourprivate.h"
#include "sitpathprivate.h"

/**
 * SitPathMeasure:
 *
 * Performs measurements on paths such as determining the length of the path.
 *
 * Many measuring operations require sampling the path length
 * at intermediate points. Therefore, a `SitPathMeasure` has
 * a tolerance that determines what precision is required
 * for such approximations.
 *
 * A `SitPathMeasure` struct is a reference counted struct
 * and should be treated as opaque.
 *
 * Since: 4.14
 */

typedef struct _SitContourMeasure SitContourMeasure;

struct _SitContourMeasure
{
  float length;
  gpointer contour_data;
};

struct _SitPathMeasure
{
  /*< private >*/
  guint ref_count;

  SitPath *path;
  float tolerance;

  float length;
  gsize n_contours;
  SitContourMeasure measures[];
};

G_DEFINE_BOXED_TYPE (SitPathMeasure, sit_path_measure,
                     sit_path_measure_ref,
                     sit_path_measure_unref)

/**
 * sit_path_measure_new:
 * @path: the path to measure
 *
 * Creates a measure object for the given @path with the
 * default tolerance.
 *
 * Returns: a new `SitPathMeasure` representing @path
 *
 * Since: 4.14
 */
SitPathMeasure *
sit_path_measure_new (SitPath *path)
{
  return sit_path_measure_new_with_tolerance (path, SIT_PATH_TOLERANCE_DEFAULT);
}

/**
 * sit_path_measure_new_with_tolerance:
 * @path: the path to measure
 * @tolerance: the tolerance for measuring operations
 *
 * Creates a measure object for the given @path and @tolerance.
 *
 * Returns: a new `SitPathMeasure` representing @path
 *
 * Since: 4.14
 */
SitPathMeasure *
sit_path_measure_new_with_tolerance (SitPath *path,
                                     float    tolerance)
{
  SitPathMeasure *self;
  gsize i, n_contours;

  g_return_val_if_fail (path != NULL, NULL);
  g_return_val_if_fail (tolerance > 0, NULL);

  n_contours = sit_path_get_n_contours (path);

  self = g_malloc0 (sizeof (SitPathMeasure) + n_contours * sizeof (SitContourMeasure));

  self->ref_count = 1;
  self->path = sit_path_ref (path);
  self->tolerance = tolerance;
  self->n_contours = n_contours;

  for (i = 0; i < n_contours; i++)
    {
      self->measures[i].contour_data = sit_contour_init_measure (sit_path_get_contour (path, i),
                                                                 self->tolerance,
                                                                 &self->measures[i].length);
      self->length += self->measures[i].length;
    }

  return self;
}

/**
 * sit_path_measure_ref:
 * @self: a path measure
 *
 * Increases the reference count of a `SitPathMeasure` by one.
 *
 * Returns: the passed in `SitPathMeasure`.
 *
 * Since: 4.14
 */
SitPathMeasure *
sit_path_measure_ref (SitPathMeasure *self)
{
  g_return_val_if_fail (self != NULL, NULL);

  self->ref_count++;

  return self;
}

/**
 * sit_path_measure_unref:
 * @self: a path measure
 *
 * Decreases the reference count of a `SitPathMeasure` by one.
 *
 * If the resulting reference count is zero, frees the object.
 *
 * Since: 4.14
 */
void
sit_path_measure_unref (SitPathMeasure *self)
{
  gsize i;

  g_return_if_fail (self != NULL);
  g_return_if_fail (self->ref_count > 0);

  self->ref_count--;
  if (self->ref_count > 0)
    return;

  for (i = 0; i < self->n_contours; i++)
    {
      sit_contour_free_measure (sit_path_get_contour (self->path, i),
                                self->measures[i].contour_data);
    }

  sit_path_unref (self->path);
  g_free (self);
}

/**
 * sit_path_measure_get_path:
 * @self: a path measure
 *
 * Returns the path that the measure was created for.
 *
 * Returns: (transfer none): the path of @self
 *
 * Since: 4.14
 */
SitPath *
sit_path_measure_get_path (SitPathMeasure *self)
{
  return self->path;
}

/**
 * sit_path_measure_get_tolerance:
 * @self: a path measure
 *
 * Returns the tolerance that the measure was created with.
 *
 * Returns: the tolerance of @self
 *
 * Since: 4.14
 */
float
sit_path_measure_get_tolerance (SitPathMeasure *self)
{
  return self->tolerance;
}

/**
 * sit_path_measure_get_length:
 * @self: a path measure
 *
 * Gets the length of the path being measured.
 *
 * The length is cached, so this function does not do any work.
 *
 * Returns: the length of the path measured by @self
 *
 * Since: 4.14
 */
float
sit_path_measure_get_length (SitPathMeasure *self)
{
  g_return_val_if_fail (self != NULL, 0);

  return self->length;
}

static float
sit_path_measure_clamp_distance (SitPathMeasure *self,
                                 float           distance)
{
  if (isnan (distance))
    return 0;

  return CLAMP (distance, 0, self->length);
}

/**
 * sit_path_measure_get_point:
 * @self: a path measure
 * @distance: the distance
 * @result: (out caller-allocates): return location for the point
 *
 * Gets the point at the given distance into the path.
 *
 * An empty path has no points, so false is returned in that case.
 *
 * Returns: true if @result was set
 *
 * Since: 4.14
 */
gboolean
sit_path_measure_get_point (SitPathMeasure *self,
                            float           distance,
                            SitPathPoint   *result)
{
  gsize i;
  const SitContour *contour;

  g_return_val_if_fail (self != NULL, FALSE);
  g_return_val_if_fail (result != NULL, FALSE);

  if (self->n_contours == 0)
    return FALSE;

  distance = sit_path_measure_clamp_distance (self, distance);

  for (i = 0; i < self->n_contours - 1; i++)
    {
      if (distance < self->measures[i].length)
        break;

      distance -= self->measures[i].length;
    }

  g_assert (0 <= i && i < self->n_contours);

  distance = CLAMP (distance, 0, self->measures[i].length);

  contour = sit_path_get_contour (self->path, i);

  sit_contour_get_point (contour, self->measures[i].contour_data, distance, result);

  g_assert (0 <= result->t && result->t <= 1);

  result->contour = i;

  return TRUE;
}

/**
 * sit_path_point_get_distance:
 * @point: a point on the path
 * @measure: a path measure for the path
 *
 * Returns the distance from the beginning of the path
 * to the point.
 *
 * Returns: the distance of @point
 *
 * Since: 4.14
 */
float
sit_path_point_get_distance (const SitPathPoint *point,
                             SitPathMeasure     *measure)
{
  float contour_offset = 0;

  g_return_val_if_fail (measure != NULL, 0);
  g_return_val_if_fail (sit_path_point_valid (point, measure->path), 0);

  for (gsize i = 0; i < measure->n_contours; i++)
    {
      if (i == point->contour)
        return contour_offset + sit_contour_get_distance (sit_path_get_contour (measure->path, i),
                                                          point,
                                                          measure->measures[i].contour_data);

      contour_offset += measure->measures[i].length;
    }

  g_return_val_if_reached (0);
}
