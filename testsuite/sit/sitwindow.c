#include <sit/sitextras.h>
#include <math.h>
#include "sit/display/sitsurfaceprivate.h"

static SitWidget *
new_window (SitWidget *child)
{
  SitWidget *window = sit_window_new ();
  SitWidget *titlebar = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_visible (titlebar, FALSE);
  sit_window_set_titlebar (SIT_WINDOW (window), titlebar);
  sit_window_set_default_size (SIT_WINDOW (window), 360, 260);
  sit_window_set_child (SIT_WINDOW (window), child);
  return window;
}

static void
binding_lifecycle (void)
{
  for (int i = 0; i < 32; i++)
    {
      SitWidget *frame = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      SitWidget *window = new_window (frame);
      SitWidget *other = sit_label_new ("other");
      SitWidget *second = new_window (other);
      gpointer weak = frame;

      g_object_add_weak_pointer (G_OBJECT (frame), &weak);
      g_assert_false (sit_window_set_border_widget (SIT_WINDOW (window), window));
      g_assert_false (sit_window_set_border_widget (SIT_WINDOW (window), other));
      g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), frame));
      g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), frame));
      if (i % 2 == 0)
        {
          sit_window_set_child (SIT_WINDOW (window), NULL);
          g_assert_null (weak);
        }
      sit_window_destroy (SIT_WINDOW (window));
      sit_window_destroy (SIT_WINDOW (second));
      g_assert_null (weak);
    }
}

static void
check_geometry (SitWidget *window,
                SitWidget *frame)
{
  SitRoundedRect shape, actual;
  graphene_matrix_t matrix;
  double xx, yx, xy, yy, dx, dy;
  unsigned flip;

  sit_widget_get_border_box (frame, &shape);
  sit_widget_get_border_box (window, &actual);
  g_assert_true (sit_widget_compute_transform (frame, window, &matrix));
  g_assert_true (graphene_matrix_to_2d (&matrix, &xx, &yx, &xy, &yy, &dx, &dy));
  double x = shape.bounds.origin.x * xx + dx;
  double y = shape.bounds.origin.y * yy + dy;
  double width = shape.bounds.size.width * xx;
  double height = shape.bounds.size.height * yy;
  g_assert_cmpfloat_with_epsilon (actual.bounds.origin.x, MIN (x, x + width), .001);
  g_assert_cmpfloat_with_epsilon (actual.bounds.origin.y, MIN (y, y + height), .001);
  g_assert_cmpfloat_with_epsilon (actual.bounds.size.width, fabs (width), .001);
  g_assert_cmpfloat_with_epsilon (actual.bounds.size.height, fabs (height), .001);
  flip = (xx < 0 ? 1 : 0) ^ (yy < 0 ? 3 : 0);
  for (unsigned i = 0; i < 4; i++)
    {
      g_assert_cmpfloat_with_epsilon (actual.corner[i].width, shape.corner[i ^ flip].width * fabs (xx), .001);
      g_assert_cmpfloat_with_epsilon (actual.corner[i].height, shape.corner[i ^ flip].height * fabs (yy), .001);
    }
  cairo_region_t *a = sit_widget_create_border_region (window, NULL, NULL);
  cairo_region_t *b = sit_widget_create_border_region (frame, NULL, NULL);
  g_assert_nonnull (a);
  g_assert_nonnull (b);
  g_assert_true (cairo_region_equal (a, b));
  SitSurface *surface = sit_native_get_surface (SIT_NATIVE (window));
  double offset_x, offset_y;
  sit_native_get_surface_transform (SIT_NATIVE (window), &offset_x, &offset_y);
  g_assert_nonnull (surface->input_region);
  for (int y = 0; y < sit_surface_get_height (surface); y++)
    for (int x = 0; x < sit_surface_get_width (surface); x++)
      {
        graphene_point_t local = GRAPHENE_POINT_INIT ((x + 0.5 - offset_x - dx) / xx,
                                                       (y + 0.5 - offset_y - dy) / yy);
        gboolean expected = x + 0.5 >= actual.bounds.origin.x + offset_x &&
                            x + 0.5 < actual.bounds.origin.x + actual.bounds.size.width + offset_x &&
                            y + 0.5 >= actual.bounds.origin.y + offset_y &&
                            y + 0.5 < actual.bounds.origin.y + actual.bounds.size.height + offset_y &&
                            sit_rounded_rect_contains_point (&shape, &local);
        g_assert_cmpint (cairo_region_contains_point (surface->input_region, x, y), ==, expected);
      }
  cairo_region_destroy (a);
  cairo_region_destroy (b);
}

static void
border_geometry (void)
{
  SitWidget *fixed = sit_fixed_new ();
  SitWidget *frame = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  SitWidget *window = new_window (fixed);
  sit_window_set_resizable (SIT_WINDOW (window), FALSE);
  SitCssProvider *css = sit_css_provider_new ();
  graphene_point_t point = GRAPHENE_POINT_INIT (210.25, 130.75);
  SitTransform *transforms[] = {
    NULL,
    sit_transform_translate (NULL, &point),
    sit_transform_scale (NULL, .75, 1.25),
    sit_transform_scale (sit_transform_translate (NULL, &point), -1, 1),
    sit_transform_scale (sit_transform_translate (NULL, &point), 1, -1),
    sit_transform_scale (sit_transform_translate (NULL, &point), -1, -1),
  };

  sit_widget_add_css_class (frame, "test-border");
  sit_css_provider_load_from_string (css,
    ".test-border { border: 2px solid black; padding: 3px; border-radius: 44px 12px 26px 6px; border-top-left-radius: 44px 18px; transition: none; }");
  sit_style_context_add_provider_for_display (sit_display_get_default (), SIT_STYLE_PROVIDER (css), SIT_STYLE_PROVIDER_PRIORITY_USER);
  sit_widget_set_size_request (frame, 200, 100);
  sit_fixed_put (SIT_FIXED (fixed), frame, 20, 30);
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), frame));
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);

  for (unsigned i = 0; i < G_N_ELEMENTS (transforms); i++)
    {
      sit_fixed_set_child_transform (SIT_FIXED (fixed), frame, transforms[i]);
      sit_test_widget_wait_for_draw (window);
      check_geometry (window, frame);
      sit_transform_unref (transforms[i]);
    }

  sit_fixed_set_child_transform (SIT_FIXED (fixed), frame, NULL);
  sit_test_widget_wait_for_draw (window);
  SitRoundedRect original, fallback;
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), NULL));
  sit_widget_get_border_box (window, &original);
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), frame));
  SitTransform *rotation = sit_transform_rotate (NULL, 15);
  sit_fixed_set_child_transform (SIT_FIXED (fixed), frame, rotation);
  sit_transform_unref (rotation);
  sit_test_widget_wait_for_draw (window);
  sit_widget_get_border_box (window, &fallback);
  g_assert_true (graphene_rect_equal (&original.bounds, &fallback.bounds));
  for (int i = 0; i < 4; i++)
    g_assert_true (graphene_size_equal (&original.corner[i], &fallback.corner[i]));

  sit_window_destroy (SIT_WINDOW (window));
  sit_style_context_remove_provider_for_display (sit_display_get_default (), SIT_STYLE_PROVIDER (css));
  g_object_unref (css);
}

static void
source_unparented (void)
{
  SitWidget *frame = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  SitWidget *window = new_window (frame);
  SitRoundedRect own, fallback;
  sit_window_set_resizable (SIT_WINDOW (window), FALSE);
  g_object_ref (frame);
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);
  sit_widget_get_border_box (window, &own);
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), frame));
  sit_widget_set_visible (frame, FALSE);
  sit_test_widget_wait_for_draw (window);
  sit_widget_get_border_box (window, &fallback);
  g_assert_true (graphene_rect_equal (&own.bounds, &fallback.bounds));
  sit_widget_set_visible (frame, TRUE);
  sit_test_widget_wait_for_draw (window);
  check_geometry (window, frame);
  sit_window_set_child (SIT_WINDOW (window), NULL);
  sit_test_widget_wait_for_draw (window);
  sit_widget_get_border_box (window, &fallback);
  g_assert_true (graphene_rect_equal (&own.bounds, &fallback.bounds));
  for (int i = 0; i < 4; i++)
    g_assert_true (graphene_size_equal (&own.corner[i], &fallback.corner[i]));
  g_object_unref (frame);
  sit_test_widget_wait_for_draw (window);
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), NULL));
  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char **argv)
{
  sit_test_init (&argc, &argv, NULL);
  g_test_add_func ("/sit/window/binding-lifecycle", binding_lifecycle);
  g_test_add_func ("/sit/window/border-geometry", border_geometry);
  g_test_add_func ("/sit/window/source-unparented", source_unparented);
  return g_test_run ();
}
