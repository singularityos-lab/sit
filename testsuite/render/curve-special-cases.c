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

#include <sit/sit.h>

#include "sit/render/sitcurveprivate.h"

static void
test_curve_tangents (void)
{
  SitCurve c;
  SitAlignedPoint p[4];
  graphene_vec2_t t;

  graphene_point_init (&p[0].pt, 0, 0);
  graphene_point_init (&p[1].pt, 100, 0);
  sit_curve_init (&c, sit_pathop_encode (SIT_PATH_LINE, p));

  sit_curve_get_start_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));
  sit_curve_get_end_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));

  graphene_point_init (&p[0].pt, 0, 0);
  graphene_point_init (&p[1].pt, 0, 100);
  sit_curve_init (&c, sit_pathop_encode (SIT_PATH_LINE, p));

  sit_curve_get_start_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_y_axis (), 0.0001));
  sit_curve_get_end_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_y_axis (), 0.0001));

  graphene_point_init (&p[0].pt, 0, 0);
  graphene_point_init (&p[1].pt, 50, 0);
  graphene_point_init (&p[2].pt, 100, 50);
  graphene_point_init (&p[3].pt, 100, 100);
  sit_curve_init (&c, sit_pathop_encode (SIT_PATH_CUBIC, p));

  sit_curve_get_start_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));
  sit_curve_get_end_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_y_axis (), 0.0001));
}

static void
test_curve_degenerate_tangents (void)
{
  SitCurve c;
  SitAlignedPoint p[4];
  graphene_vec2_t t;

  graphene_point_init (&p[0].pt, 0, 0);
  graphene_point_init (&p[1].pt, 0, 0);
  graphene_point_init (&p[2].pt, 100, 0);
  graphene_point_init (&p[3].pt, 100, 0);
  sit_curve_init (&c, sit_pathop_encode (SIT_PATH_CUBIC, p));

  sit_curve_get_start_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));
  sit_curve_get_end_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));

  graphene_point_init (&p[0].pt, 0, 0);
  graphene_point_init (&p[1].pt, 50, 0);
  graphene_point_init (&p[2].pt, 50, 0);
  graphene_point_init (&p[3].pt, 100, 0);
  sit_curve_init (&c, sit_pathop_encode (SIT_PATH_CUBIC, p));

  sit_curve_get_start_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));
  sit_curve_get_end_tangent (&c, &t);
  g_assert_true (graphene_vec2_near (&t, graphene_vec2_x_axis (), 0.0001));
}

static gboolean
pathop_cb (SitPathOperation        op,
           const graphene_point_t *pts,
           gsize                   n_pts,
           float                   weight,
           gpointer                user_data)
{
  SitCurve *curve = user_data;

  g_assert_true (op != SIT_PATH_CLOSE);

  if (op == SIT_PATH_MOVE)
    return TRUE;

  sit_curve_init_foreach (curve, op, pts, n_pts, weight);
  return FALSE;
}

static void
parse_curve (SitCurve   *c,
             const char *str)
{
  SitPath *path = sit_path_parse (str);

  sit_path_foreach (path, -1, pathop_cb, c);

  sit_path_unref (path);
}

static void
test_curve_crossing (void)
{
  struct {
    const char *c;
    const graphene_point_t p;
    int crossing;
  } tests[] = {
    { "M 0 0 L 200 200", { 200, 100 }, 0 },
    { "M 0 0 L 200 200", { 0, 100 }, 1 },
    { "M 0 200 L 200 0", { 0, 100 }, -1 },
    { "M 0 0 C 100 100 200 200 300 300", { 200, 100 }, 0 },
    { "M 0 0 C 100 100 200 200 300 300", { 0, 100 }, 1 },
    { "M 0 300 C 100 200 200 100 300 0", { 0, 100 }, -1 },
    { "M 0 0 C 100 600 200 -300 300 300", { 0, 150 }, 1 },
    { "M 0 0 C 100 600 200 -300 300 300", { 100, 150 }, 0 },
    { "M 0 0 C 100 600 200 -300 300 300", { 200, 150 }, 1 },
  };

  for (unsigned int i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      SitCurve c;

      parse_curve (&c, tests[i].c);

      g_assert_true (sit_curve_get_crossing (&c, &tests[i].p) == tests[i].crossing);
    }
}

static void
test_circle (void)
{
  SitCurve c;
  graphene_vec2_t tangent, tangent2;

  parse_curve (&c, "M 1 0 O 1 1 0 1 0.707107");

  g_assert_true (c.op == SIT_PATH_CONIC);

  g_assert_true (graphene_point_equal (sit_curve_get_start_point (&c), &GRAPHENE_POINT_INIT (1, 0)));
  g_assert_true (graphene_point_equal (sit_curve_get_end_point (&c), &GRAPHENE_POINT_INIT (0, 1)));

  sit_curve_get_start_tangent (&c, &tangent);
  g_assert_true (graphene_vec2_equal (&tangent, graphene_vec2_init (&tangent2, 0, 1)));

  sit_curve_get_end_tangent (&c, &tangent);
  g_assert_true (graphene_vec2_equal (&tangent, graphene_vec2_init (&tangent2, -1, 0)));

  g_assert_cmpfloat_with_epsilon (sit_curve_get_length (&c), M_PI_2, 0.001);

  for (int i = 1; i < 10; i++)
    {
      float t = i / 10.f;
      float dist, t_out;

      sit_curve_get_closest_point (&c,
                                   &GRAPHENE_POINT_INIT (cos (t * M_PI_2),
                                                         sin (t * M_PI_2)),
                                   INFINITY,
                                   &dist,
                                   &t_out);
      g_assert_true (dist < 0.001);
    }
}

static void
test_curve_length (void)
{
  SitCurve c, c1, c2;
  float l, l1, l2, l1a;

  /* This curve is a bad case for our sampling, since it has
   * a very sharp turn. sitcontour.c handles these better, by
   * splitting at the curvature extrema.
   *
   * Here, we just bump our epsilon up high enough.
   */
  parse_curve (&c, "M 1462.632080 -1593.118896 C 751.533630 -74.179169 -914.280090 956.537720 -83.091866 207.213776");

  sit_curve_split (&c, 0.5, &c1, &c2);

  l = sit_curve_get_length (&c);
  l1a = sit_curve_get_length_to (&c, 0.5);
  l1 = sit_curve_get_length (&c1);
  l2 = sit_curve_get_length (&c2);

  g_assert_cmpfloat_with_epsilon (l1, l1a, 0.1);
  g_assert_cmpfloat_with_epsilon (l, l1 + l2, 0.62);
}

static void
test_curve_cusp (void)
{
  SitCurve c;
  float t[2];
  int n;

  /* These coefficients were read out of the
   * diagram in https://pomax.github.io/bezierinfo/#canonical
   */
  sit_curve_init_foreach (&c, SIT_PATH_CUBIC,
                          (graphene_point_t []) {
                            { 0, 0 },
                            { 0, 100 },
                            { 100, 100 },
                            { -100, 0 }
                          },
                          4, 0);

  n = sit_curve_get_cusps (&c, t);
  g_assert_cmpint (n, ==, 1);

  sit_curve_init_foreach (&c, SIT_PATH_CUBIC,
                          (graphene_point_t []) {
                            { 0, 0 },
                            { 0, 100 },
                            { 100, 100 },
                            { -200, -125 }
                          },
                          4, 0);

  n = sit_curve_get_cusps (&c, t);
  g_assert_cmpint (n, ==, 1);

  sit_curve_init_foreach (&c, SIT_PATH_CUBIC,
                          (graphene_point_t []) {
                            { 0, 0 },
                            { 0, 100 },
                            { 100, 100 },
                            { -90, 0 }
                          },
                          4, 0);

  n = sit_curve_get_cusps (&c, t);
  g_assert_cmpint (n, ==, 0);

  sit_curve_init_foreach (&c, SIT_PATH_CUBIC,
                          (graphene_point_t []) {
                            { 0, 0 },
                            { 0, 100 },
                            { 100, 100 },
                            { -110, 0 }
                          },
                          4, 0);

  n = sit_curve_get_cusps (&c, t);
  g_assert_cmpint (n, ==, 0);
}

int
main (int   argc,
      char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/curve/special/tangents", test_curve_tangents);
  g_test_add_func ("/curve/special/degenerate-tangents", test_curve_degenerate_tangents);
  g_test_add_func ("/curve/special/crossing", test_curve_crossing);
  g_test_add_func ("/curve/special/circle", test_circle);
  g_test_add_func ("/curve/special/length", test_curve_length);
  g_test_add_func ("/curve/special/cusp", test_curve_cusp);

  return g_test_run ();
}
