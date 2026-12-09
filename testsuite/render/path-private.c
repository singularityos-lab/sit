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

#include <sit/sit.h>
#include "sit/render/sitpathprivate.h"
#include "sit/render/sitcontourprivate.h"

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
convert_to_standard_contour (SitPath *path)
{
  SitPathBuilder *builder;

  builder = sit_path_builder_new ();
  sit_path_foreach (path, -1, add_segment, builder);
  return sit_path_builder_free_to_path (builder);
}

static void
test_circle_roundtrip (void)
{
  SitPathBuilder *builder;
  SitPath *path, *path1;
  const SitContour *contour, *contour1;
  char *s;

  builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, &GRAPHENE_POINT_INIT (100, 100), 33);
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  g_assert_cmpstr (sit_contour_get_type_name (contour), ==, "SitCircleContour");

  s = sit_path_to_string (path);
  path1 = sit_path_parse (s);
  contour1 = sit_path_get_contour (path1, 0);
  g_free (s);

  g_assert_cmpstr (sit_contour_get_type_name (contour1), ==, "SitCircleContour");

  sit_path_unref (path1);
  sit_path_unref (path);
}

static void
test_circle_winding (void)
{
  SitPathBuilder *builder;
  SitPath *path, *path1, *path2;
  const SitContour *contour, *contour1, *contour2;

  builder = sit_path_builder_new ();
  sit_path_builder_add_circle (builder, &GRAPHENE_POINT_INIT (100, 100), 33);
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  path1 = convert_to_standard_contour (path);
  contour1 = sit_path_get_contour (path1, 0);

  builder = sit_path_builder_new ();
  sit_path_builder_add_reverse_path (builder, path);
  path2 = sit_path_builder_free_to_path (builder);
  contour2 = sit_path_get_contour (path2, 0);

  g_assert_true (sit_contour_get_winding (contour, &GRAPHENE_POINT_INIT (100, 100)) == 1);
  g_assert_true (sit_contour_get_winding (contour1, &GRAPHENE_POINT_INIT (100, 100)) == 1);
  g_assert_true (sit_contour_get_winding (contour2, &GRAPHENE_POINT_INIT (100, 100)) == -1);

  sit_path_unref (path2);
  sit_path_unref (path1);
  sit_path_unref (path);
}

static void
test_rounded_rect_roundtrip (void)
{
  SitRoundedRect rr;
  SitPathBuilder *builder;
  SitPath *path, *path2;
  const SitContour *contour;
  char *s;

  /* our parser only recognizes 'complete' rounded rects
   * (i.e. no empty curves omitted).
   */
  rr.bounds = GRAPHENE_RECT_INIT (100, 100, 200, 150);
  rr.corner[SIT_RECT_CORNER_TOP_LEFT] = GRAPHENE_SIZE_INIT (10, 10);
  rr.corner[SIT_RECT_CORNER_TOP_RIGHT] = GRAPHENE_SIZE_INIT (20, 10);
  rr.corner[SIT_RECT_CORNER_BOTTOM_RIGHT] = GRAPHENE_SIZE_INIT (20, 20);
  rr.corner[SIT_RECT_CORNER_BOTTOM_LEFT] = GRAPHENE_SIZE_INIT (5, 10);

  builder = sit_path_builder_new ();
  sit_path_builder_add_rounded_rect (builder, &rr);
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  g_assert_cmpstr (sit_contour_get_type_name (contour), ==, "SitRoundedRectContour");

  s = sit_path_to_string (path);
  path2 = sit_path_parse (s);
  contour = sit_path_get_contour (path2, 0);

  g_assert_cmpstr (sit_contour_get_type_name (contour), ==, "SitRoundedRectContour");

  g_free (s);
  sit_path_unref (path2);
  sit_path_unref (path);
}

static void
test_rounded_rect_winding (void)
{
  SitRoundedRect rr;
  SitPathBuilder *builder;
  SitPath *path, *path1, *path2;
  const SitContour *contour, *contour1, *contour2;

  rr.bounds = GRAPHENE_RECT_INIT (100, 100, 200, 150);
  rr.corner[SIT_RECT_CORNER_TOP_LEFT] = GRAPHENE_SIZE_INIT (10, 10);
  rr.corner[SIT_RECT_CORNER_TOP_RIGHT] = GRAPHENE_SIZE_INIT (20, 10);
  rr.corner[SIT_RECT_CORNER_BOTTOM_RIGHT] = GRAPHENE_SIZE_INIT (20, 0);
  rr.corner[SIT_RECT_CORNER_BOTTOM_LEFT] = GRAPHENE_SIZE_INIT (0, 0);

  builder = sit_path_builder_new ();
  sit_path_builder_add_rounded_rect (builder, &rr);
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  path1 = convert_to_standard_contour (path);
  contour1 = sit_path_get_contour (path1, 0);

  builder = sit_path_builder_new ();
  sit_path_builder_add_reverse_path (builder, path);
  path2 = sit_path_builder_free_to_path (builder);
  contour2 = sit_path_get_contour (path2, 0);

  g_assert_true (sit_contour_get_winding (contour, &GRAPHENE_POINT_INIT (150, 150)) == 1);
  g_assert_true (sit_contour_get_winding (contour1, &GRAPHENE_POINT_INIT (150, 150)) == 1);
  g_assert_true (sit_contour_get_winding (contour2, &GRAPHENE_POINT_INIT (150, 150)) == -1);

  sit_path_unref (path2);
  sit_path_unref (path1);
}

static void
test_rect_roundtrip (void)
{
  graphene_rect_t rect;
  SitPathBuilder *builder;
  SitPath *path, *path2;
  const SitContour *contour;
  char *s;

  rect = GRAPHENE_RECT_INIT (100, 100, 200, 150);

  builder = sit_path_builder_new ();
  sit_path_builder_add_rect (builder, &rect);
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  g_assert_cmpstr (sit_contour_get_type_name (contour), ==, "SitRectContour");

  s = sit_path_to_string (path);
  path2 = sit_path_parse (s);
  contour = sit_path_get_contour (path2, 0);

  g_assert_cmpstr (sit_contour_get_type_name (contour), ==, "SitRectContour");

  g_free (s);
  sit_path_unref (path2);
  sit_path_unref (path);
}

static void
test_rect_winding (void)
{
  SitPathBuilder *builder;
  SitPath *path, *path1, *path2, *path3;
  const SitContour *contour, *contour1, *contour2, *contour3;

  builder = sit_path_builder_new ();
  sit_path_builder_add_rect (builder, &GRAPHENE_RECT_INIT (100, 100, 200, 150));
  path = sit_path_builder_free_to_path (builder);
  contour = sit_path_get_contour (path, 0);

  path1 = convert_to_standard_contour (path);
  contour1 = sit_path_get_contour (path1, 0);

  builder = sit_path_builder_new ();
  sit_path_builder_add_reverse_path (builder, path);
  path2 = sit_path_builder_free_to_path (builder);
  contour2 = sit_path_get_contour (path2, 0);

  path3 = convert_to_standard_contour (path2);
  contour3 = sit_path_get_contour (path3, 0);

  g_assert_true (sit_contour_get_winding (contour, &GRAPHENE_POINT_INIT (150, 150)) == 1);
  g_assert_true (sit_contour_get_winding (contour1, &GRAPHENE_POINT_INIT (150, 150)) == 1);
  g_assert_true (sit_contour_get_winding (contour2, &GRAPHENE_POINT_INIT (150, 150)) == -1);
  g_assert_true (sit_contour_get_winding (contour3, &GRAPHENE_POINT_INIT (150, 150)) == -1);

  sit_path_unref (path3);
  sit_path_unref (path2);
  sit_path_unref (path1);
}

static void
test_zero_length (void)
{
  SitPath *path;
  const SitContour *contour;
  SitStroke *stroke;
  graphene_rect_t bounds;
  gboolean ret;

  stroke = sit_stroke_new (10);
  sit_stroke_set_line_cap (stroke, SIT_LINE_CAP_ROUND);

  path = sit_path_parse ("M10,10z");
  g_assert_true (sit_path_get_n_contours (path) == 1);
  contour = sit_path_get_contour (path, 0);
  g_assert_true (sit_contour_get_flags (contour) & SIT_PATH_ZERO_LENGTH);
  ret = sit_path_get_stroke_bounds (path, stroke, &bounds);
  g_assert_true (ret);
  g_assert_true (bounds.size.width >= 10 && bounds.size.height >= 10);
  sit_path_unref (path);

  path = sit_path_parse ("M10,10L10,10");
  g_assert_true (sit_path_get_n_contours (path) == 1);
  contour = sit_path_get_contour (path, 0);
  g_assert_true (sit_contour_get_flags (contour) & SIT_PATH_ZERO_LENGTH);
  ret = sit_path_get_stroke_bounds (path, stroke, &bounds);
  g_assert_true (ret);
  g_assert_true (bounds.size.width >= 10 && bounds.size.height >= 10);
  sit_path_unref (path);

  path = sit_path_parse ("M10,10L12,12");
  g_assert_true (sit_path_get_n_contours (path) == 1);
  contour = sit_path_get_contour (path, 0);
  g_assert_false (sit_contour_get_flags (contour) & SIT_PATH_ZERO_LENGTH);
  ret = sit_path_get_stroke_bounds (path, stroke, &bounds);
  g_assert_true (ret);
  g_assert_true (bounds.size.width >= 10 && bounds.size.height >= 10);
  sit_path_unref (path);

  sit_stroke_free (stroke);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/path/circle/roundtrip", test_circle_roundtrip);
  g_test_add_func ("/path/circle/winding", test_circle_winding);
  g_test_add_func ("/path/rounded-rect/roundtrip", test_rounded_rect_roundtrip);
  g_test_add_func ("/path/rounded-rect/winding", test_rounded_rect_winding);
  g_test_add_func ("/path/rect/roundtrip", test_rect_roundtrip);
  g_test_add_func ("/path/rect/winding", test_rect_winding);
  g_test_add_func ("/path/zero-length", test_zero_length);

  return g_test_run ();
}
