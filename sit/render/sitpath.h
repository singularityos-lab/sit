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


#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

/**
 * SitPathForeachFlags:
 * @SIT_PATH_FOREACH_ALLOW_ONLY_LINES: The default behavior, only allow lines.
 * @SIT_PATH_FOREACH_ALLOW_QUAD: Allow emission of `SIT_PATH_QUAD` operations
 * @SIT_PATH_FOREACH_ALLOW_CUBIC: Allow emission of `SIT_PATH_CUBIC` operations.
 * @SIT_PATH_FOREACH_ALLOW_CONIC: Allow emission of `SIT_PATH_CONIC` operations.
 *
 * Flags that can be passed to sit_path_foreach() to influence what
 * kinds of operations the path is decomposed into.
 *
 * By default, [method@Sit.Path.foreach] will only emit a path with all
 * operations flattened to straight lines to allow for maximum compatibility.
 * The only operations emitted will be `SIT_PATH_MOVE`, `SIT_PATH_LINE` and
 * `SIT_PATH_CLOSE`.
 *
 * Since: 4.14
 */
typedef enum
{ /*< prefix=SIT_PATH_FOREACH >*/
  SIT_PATH_FOREACH_ALLOW_ONLY_LINES = 0,
  SIT_PATH_FOREACH_ALLOW_QUAD       = (1 << 0),
  SIT_PATH_FOREACH_ALLOW_CUBIC      = (1 << 1),
  SIT_PATH_FOREACH_ALLOW_CONIC      = (1 << 2),
} SitPathForeachFlags;

/**
 * SitPathForeachFunc:
 * @op: The operation
 * @pts: (array length=n_pts): The points of the operation
 * @n_pts: The number of points
 * @weight: The weight for conic curves, or unused if not a conic curve
 * @user_data: The user data provided with the function
 *
 * Type of the callback to iterate through the operations of a path.
 *
 * For each operation, the callback is given the @op itself, the points
 * that the operation is applied to in @pts, and a @weight for conic
 * curves. The @n_pts argument is somewhat redundant, since the number
 * of points can be inferred from the operation.
 *
 * Each contour of the path starts with a @SIT_PATH_MOVE operation.
 * Closed contours end with a @SIT_PATH_CLOSE operation.
 *
 * Returns: %TRUE to continue iterating the path, %FALSE to
 *   immediately abort and not call the function again.
 */
typedef gboolean (* SitPathForeachFunc) (SitPathOperation        op,
                                         const graphene_point_t *pts,
                                         gsize                   n_pts,
                                         float                   weight,
                                         gpointer                user_data);

#define SIT_TYPE_PATH (sit_path_get_type ())

SIT_AVAILABLE_IN_4_14
GType                   sit_path_get_type                       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_14
SitPath *               sit_path_ref                            (SitPath                *self);
SIT_AVAILABLE_IN_4_14
void                    sit_path_unref                          (SitPath                *self);

SIT_AVAILABLE_IN_4_14
void                    sit_path_print                          (SitPath                *self,
                                                                 GString                *string);
SIT_AVAILABLE_IN_4_14
char *                  sit_path_to_string                      (SitPath                *self);

SIT_AVAILABLE_IN_4_14
SitPath *               sit_path_parse                          (const char             *string);

SIT_AVAILABLE_IN_4_14
void                    sit_path_to_cairo                       (SitPath                *self,
                                                                 cairo_t                *cr);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_is_empty                       (SitPath                *self);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_is_closed                      (SitPath                *self);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_get_bounds                     (SitPath                *self,
                                                                 graphene_rect_t        *bounds) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_4_22
gboolean                sit_path_get_tight_bounds               (SitPath                *self,
                                                                 graphene_rect_t        *bounds) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_get_stroke_bounds              (SitPath                *self,
                                                                 const SitStroke        *stroke,
                                                                 graphene_rect_t        *bounds);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_in_fill                        (SitPath                *self,
                                                                 const graphene_point_t *point,
                                                                 SitFillRule             fill_rule);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_get_start_point                (SitPath                *self,
                                                                 SitPathPoint           *result);
SIT_AVAILABLE_IN_4_14
gboolean                sit_path_get_end_point                  (SitPath                *self,
                                                                 SitPathPoint           *result);

SIT_AVAILABLE_IN_4_22
gboolean                sit_path_get_next                       (SitPath                *self,
                                                                 SitPathPoint           *point);
SIT_AVAILABLE_IN_4_22
gboolean                sit_path_get_previous                   (SitPath                *self,
                                                                 SitPathPoint           *point);
SIT_AVAILABLE_IN_4_14
gboolean                sit_path_get_closest_point              (SitPath                *self,
                                                                 const graphene_point_t *point,
                                                                 float                   threshold,
                                                                 SitPathPoint           *result,
                                                                 float                  *distance);

SIT_AVAILABLE_IN_4_14
gboolean                sit_path_foreach                        (SitPath                *self,
                                                                 SitPathForeachFlags     flags,
                                                                 SitPathForeachFunc      func,
                                                                 gpointer                user_data);

SIT_AVAILABLE_IN_4_22
gboolean                sit_path_equal                          (const SitPath          *path1,
                                                                 const SitPath          *path2);
/**
 * SitPathIntersection:
 * @SIT_PATH_INTERSECTION_NONE: No intersection
 * @SIT_PATH_INTERSECTION_NORMAL: A normal intersection, where the two paths
 *   cross each other
 * @SIT_PATH_INTERSECTION_START: The start of a segment where the two paths coincide
 * @SIT_PATH_INTERSECTION_END: The end of a segment where the two paths coincide
 *
 * The values of this enumeration classify intersections
 * between paths.
 *
 * Since: 4.20
 */
typedef enum
{
  SIT_PATH_INTERSECTION_NONE,
  SIT_PATH_INTERSECTION_NORMAL,
  SIT_PATH_INTERSECTION_START,
  SIT_PATH_INTERSECTION_END,
} SitPathIntersection;

/**
 * SitPathIntersectionFunc:
 * @path1: the first path
 * @point1: the intersection as point on @path1
 * @path2: the second path
 * @point2: the intersection as point on @path2
 * @kind: the nature of the intersection
 * @user_data: user data
 *
 * Prototype of the callback to iterate through the
 * intersections of two paths.
 *
 * Returns: true to continue iterating, false to
 *   stop the iteration and not call the function again
 *
 * Since: 4.20
 */
typedef gboolean (* SitPathIntersectionFunc)                    (SitPath                *path1,
                                                                 const SitPathPoint     *point1,
                                                                 SitPath                *path2,
                                                                 const SitPathPoint     *point2,
                                                                 SitPathIntersection     kind,
                                                                 gpointer                user_data);

SIT_AVAILABLE_IN_4_20
gboolean                sit_path_foreach_intersection           (SitPath                *path1,
                                                                 SitPath                *path2,
                                                                 SitPathIntersectionFunc func,
                                                                 gpointer                user_data);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPath, sit_path_unref)

G_END_DECLS
