#include <sit/sitextras.h>
#include "sit/display/sitsurfaceprivate.h"
#include <math.h>

typedef struct
{
  SitWidget parent;
  unsigned measures;
  unsigned allocations;
  unsigned snapshots;
} CounterWidget;

typedef SitWidgetClass CounterWidgetClass;
G_DEFINE_TYPE (CounterWidget, counter_widget, SIT_TYPE_WIDGET)

static void
counter_measure (SitWidget      *widget,
                 SitOrientation orientation,
                 int            for_size,
                 int           *minimum,
                 int           *natural,
                 int           *minimum_baseline,
                 int           *natural_baseline)
{
  CounterWidget *self = (CounterWidget *) widget;

  self->measures++;
  *minimum = *natural = orientation == SIT_ORIENTATION_HORIZONTAL ? 120 : 60;
  *minimum_baseline = *natural_baseline = -1;
}

static void
counter_allocate (SitWidget *widget,
                  int        width,
                  int        height,
                  int        baseline)
{
  ((CounterWidget *) widget)->allocations++;
}

static void
counter_snapshot (SitWidget   *widget,
                  SitSnapshot *snapshot)
{
  SitRGBA color = { .red = 1, .green = 0, .blue = 0, .alpha = 1 };
  graphene_rect_t rect = GRAPHENE_RECT_INIT (0, 0, sit_widget_get_width (widget), sit_widget_get_height (widget));

  ((CounterWidget *) widget)->snapshots++;
  sit_snapshot_append_color (snapshot, &color, &rect);
}

static void
counter_widget_class_init (CounterWidgetClass *klass)
{
  klass->measure = counter_measure;
  klass->size_allocate = counter_allocate;
  klass->snapshot = counter_snapshot;
}

static void
counter_widget_init (CounterWidget *self)
{
}

static void
retained_transform (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *fixed = sit_fixed_new ();
  SitWidget *widget = g_object_new (counter_widget_get_type (), NULL);
  CounterWidget *counter = (CounterWidget *) widget;
  unsigned measures, allocations, snapshots;

  sit_window_set_default_size (SIT_WINDOW (window), 440, 260);
  sit_window_set_child (SIT_WINDOW (window), fixed);
  sit_fixed_put (SIT_FIXED (fixed), widget, 40, 50);
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);
  measures = counter->measures;
  allocations = counter->allocations;
  snapshots = counter->snapshots;
  g_assert_cmpuint (snapshots, >, 0);

  for (int i = 0; i < 20; i++)
    {
      graphene_point_t offset = GRAPHENE_POINT_INIT (100 + i, 20);
      SitTransform *transform = sit_transform_translate (NULL, &offset);
      graphene_point_t center = GRAPHENE_POINT_INIT (60, 30);
      graphene_point_t actual;

      g_assert_true (sit_widget_set_visual_transform (widget, transform));
      g_assert_true (sit_transform_equal (sit_widget_get_visual_transform (widget), transform));
      sit_transform_unref (transform);
      sit_test_widget_wait_for_draw (window);
      g_assert_true (sit_widget_compute_point (widget, window, &center, &actual));
      g_assert_cmpfloat_with_epsilon (actual.x, 200 + i, .001);
      g_assert_cmpfloat_with_epsilon (actual.y, 100, .001);
      g_assert_true (sit_widget_pick (window, actual.x, actual.y, SIT_PICK_DEFAULT) == widget);
    }

  g_assert_cmpuint (counter->measures, ==, measures);
  g_assert_cmpuint (counter->allocations, ==, allocations);
  g_assert_cmpuint (counter->snapshots, ==, snapshots);
  g_assert_true (sit_widget_set_visual_transform (widget, NULL));
  sit_test_widget_wait_for_draw (window);
  g_assert_null (sit_widget_get_visual_transform (widget));
  g_assert_true (sit_widget_pick (window, 100, 80, SIT_PICK_DEFAULT) == widget);
  g_assert_true (sit_widget_pick (window, 250, 100, SIT_PICK_DEFAULT) != widget);
  g_assert_false (sit_widget_set_visual_transform (window, NULL));
  sit_window_destroy (SIT_WINDOW (window));
}

static unsigned
capture_alpha (SitPaintable *paintable,
               SitWidget    *window,
               int           x,
               int           y)
{
  SitSnapshot *snapshot = sit_snapshot_new ();
  graphene_rect_t viewport = GRAPHENE_RECT_INIT (0, 0, 120, 60);
  SitRenderNode *node;
  SitTexture *texture;
  guchar pixels[120 * 60 * 4];
  unsigned alpha;

  while (g_main_context_pending (NULL))
    g_main_context_iteration (NULL, FALSE);
  sit_paintable_snapshot (paintable, SIT_SNAPSHOT_BASE (snapshot), 120, 60);
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return 0;
  texture = sit_renderer_render_texture (sit_native_get_renderer (SIT_NATIVE (window)), node, &viewport);
  g_assert_nonnull (texture);
  sit_texture_download (texture, pixels, 120 * 4);
  alpha = pixels[(y * 120 + x) * 4 + 3];
  g_object_unref (texture);
  sit_render_node_unref (node);
  return alpha;
}

static void
retained_opacity_clip (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *fixed = sit_fixed_new ();
  SitWidget *widget = g_object_new (counter_widget_get_type (), NULL);
  CounterWidget *counter = (CounterWidget *) widget;
  SitPaintable *paintable;
  SitRoundedRect clip;
  graphene_rect_t bounds = GRAPHENE_RECT_INIT (20, 10, 60, 40);
  unsigned snapshots, allocations, measures;

  sit_window_set_default_size (SIT_WINDOW (window), 440, 260);
  sit_window_set_child (SIT_WINDOW (window), fixed);
  sit_fixed_put (SIT_FIXED (fixed), widget, 40, 50);
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);
  paintable = sit_widget_paintable_new (widget);
  g_assert_cmpuint (capture_alpha (paintable, window, 40, 30), ==, 255);
  g_assert_true (sit_widget_set_visual_opacity (widget, .5));
  sit_test_widget_wait_for_draw (window);
  snapshots = counter->snapshots;
  allocations = counter->allocations;
  measures = counter->measures;

  for (int i = 0; i < 12; i++)
    {
      double opacity = i == 10 ? 0 : i == 11 ? 1 : i % 2 ? .25 : .75;
      unsigned expected = (unsigned) round (opacity * 255);

      sit_widget_set_opacity (widget, opacity);
      sit_rounded_rect_init_from_rect (&clip, &bounds, i % 2 ? 15 : 0);
      g_assert_true (sit_widget_set_visual_clip (widget, &clip));
      sit_test_widget_wait_for_draw (window);
      g_assert_cmpuint (capture_alpha (paintable, window, 40, 30), ==, expected);
      g_assert_cmpuint (capture_alpha (paintable, window, 5, 5), ==, 0);
      g_assert_cmpuint (capture_alpha (paintable, window, 20, 10), ==, i % 2 ? 0 : expected);
      g_assert_true (sit_widget_pick (window, 100, 80, SIT_PICK_DEFAULT) == widget);
      g_assert_true (sit_widget_pick (window, 45, 55, SIT_PICK_DEFAULT) != widget);
      g_assert_cmpint (sit_widget_contains (widget, 22, 12), ==, i % 2 == 0);
    }

  g_assert_cmpuint (counter->snapshots, ==, snapshots);
  g_assert_cmpuint (counter->allocations, ==, allocations);
  g_assert_cmpuint (counter->measures, ==, measures);
  g_assert_true (sit_widget_set_visual_clip (widget, NULL));
  sit_widget_set_opacity (widget, 1);
  sit_test_widget_wait_for_draw (window);
  g_assert_cmpuint (capture_alpha (paintable, window, 5, 5), ==, 255);
  g_assert_false (sit_widget_set_visual_opacity (widget, NAN));
  g_assert_false (sit_widget_set_visual_clip (window, &clip));
  clip.corner[0].width = NAN;
  g_assert_false (sit_widget_set_visual_clip (widget, &clip));
  g_object_unref (paintable);
  sit_window_destroy (SIT_WINDOW (window));
}

static void
visual_lifecycle (void)
{
  for (int i = 0; i < 16; i++)
    {
      SitWidget *window = sit_window_new ();
      SitWidget *fixed = sit_fixed_new ();
      SitWidget *widget = g_object_new (counter_widget_get_type (), NULL);
      graphene_point_t offset = GRAPHENE_POINT_INIT (60, 10);
      SitTransform *transform = sit_transform_translate (NULL, &offset);
      gpointer weak = widget;

      sit_window_set_child (SIT_WINDOW (window), fixed);
      sit_fixed_put (SIT_FIXED (fixed), widget, 40, 50);
      g_object_add_weak_pointer (G_OBJECT (widget), &weak);
      g_object_ref (widget);
      g_assert_true (sit_widget_set_visual_transform (widget, transform));
      g_assert_true (sit_widget_set_visual_opacity (widget, .5));
      sit_transform_unref (transform);
      sit_window_present (SIT_WINDOW (window));
      sit_test_widget_wait_for_draw (window);
      sit_widget_set_visible (widget, FALSE);
      sit_widget_set_visible (widget, TRUE);
      sit_test_widget_wait_for_draw (window);
      sit_fixed_remove (SIT_FIXED (fixed), widget);
      sit_fixed_put (SIT_FIXED (fixed), widget, 80, 50);
      sit_test_widget_wait_for_draw (window);
      g_assert_true (sit_widget_pick (window, 200, 90, SIT_PICK_DEFAULT) == widget);
      sit_window_destroy (SIT_WINDOW (window));
      g_object_unref (widget);
      g_assert_null (weak);
    }
}

static void
visual_region (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *fixed = sit_fixed_new ();
  SitWidget *widget = g_object_new (counter_widget_get_type (), NULL);
  graphene_rect_t bounds = GRAPHENE_RECT_INIT (20, 10, 60, 40);
  graphene_rect_t parent_bounds = GRAPHENE_RECT_INIT (55, 65, 45, 20);
  SitRoundedRect clip, parent_clip;
  cairo_region_t *region;
  double offset_x, offset_y;
  unsigned mismatch = 0;

  sit_window_set_decorated (SIT_WINDOW (window), FALSE);
  sit_window_set_default_size (SIT_WINDOW (window), 240, 180);
  sit_window_set_child (SIT_WINDOW (window), fixed);
  sit_fixed_put (SIT_FIXED (fixed), widget, 40, 50);
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);
  sit_rounded_rect_init_from_rect (&clip, &bounds, 12);
  sit_rounded_rect_init_from_rect (&parent_clip, &parent_bounds, 8);
  g_assert_true (sit_widget_set_visual_clip (widget, &clip));
  g_assert_true (sit_widget_set_visual_clip (fixed, &parent_clip));
  for (int stage = 0; stage < 5; stage++)
    {
      SitTransform *visual = NULL;
      graphene_point_t offset = GRAPHENE_POINT_INIT (20, 5);

      mismatch = 0;
      if (stage == 1)
        visual = sit_transform_translate (NULL, &offset);
      else if (stage >= 2)
        {
          offset.x = 120;
          offset.y = 0;
          visual = sit_transform_scale (sit_transform_translate (NULL, &offset), -1, 1);
        }
      g_assert_true (sit_widget_set_visual_transform (widget, visual));
      sit_transform_unref (visual);
      if (stage == 2)
        {
          offset.x = 15;
          offset.y = 8;
          visual = sit_transform_scale (sit_transform_translate (NULL, &offset), 1.1, .8);
          g_assert_true (sit_widget_set_visual_transform (fixed, visual));
          sit_transform_unref (visual);
        }
      if (stage == 3)
        g_assert_true (sit_widget_set_visual_clip (fixed, NULL));
      if (stage == 4)
        g_assert_true (sit_widget_set_visual_clip (widget, NULL));
      sit_test_widget_wait_for_draw (window);
      region = sit_widget_create_border_region (widget, NULL, NULL);
      g_assert_nonnull (region);
      sit_native_get_surface_transform (SIT_NATIVE (window), &offset_x, &offset_y);

      for (int y = 0; y < 180; y++)
        for (int x = 0; x < 240; x++)
          {
            graphene_point_t surface = GRAPHENE_POINT_INIT (x + .5 - offset_x, y + .5 - offset_y);
            graphene_point_t local, parent;
            gboolean expected;

            g_assert_true (sit_widget_compute_point (window, widget, &surface, &local));
            g_assert_true (sit_widget_compute_point (window, fixed, &surface, &parent));
            expected = local.x >= 0 && local.x < 120 && local.y >= 0 && local.y < 60 &&
                       (stage >= 4 || sit_rounded_rect_contains_point (&clip, &local)) &&
                       (stage >= 3 || sit_rounded_rect_contains_point (&parent_clip, &parent));
            if (cairo_region_contains_point (region, x, y) != expected)
              mismatch++;
          }

      g_test_message ("Native region differs at %u pixel centers", mismatch);
      g_assert_cmpuint (mismatch, ==, 0);
      cairo_region_destroy (region);
    }
  SitTransform *collapsed = sit_transform_scale (NULL, 0, 1);
  g_assert_true (sit_widget_set_visual_transform (widget, collapsed));
  sit_transform_unref (collapsed);
  region = sit_widget_create_border_region (widget, NULL, NULL);
  g_assert_nonnull (region);
  g_assert_true (cairo_region_is_empty (region));
  cairo_region_destroy (region);
  sit_window_destroy (SIT_WINDOW (window));
}

static void
bound_visual_clip (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *fixed = sit_fixed_new ();
  SitWidget *widget = g_object_new (counter_widget_get_type (), NULL);
  graphene_rect_t bounds = GRAPHENE_RECT_INIT (20, 10, 60, 40);
  SitRoundedRect clip;
  SitSurface *surface;

  sit_window_set_decorated (SIT_WINDOW (window), FALSE);
  sit_window_set_resizable (SIT_WINDOW (window), FALSE);
  sit_window_set_default_size (SIT_WINDOW (window), 240, 180);
  sit_window_set_child (SIT_WINDOW (window), fixed);
  sit_fixed_put (SIT_FIXED (fixed), widget, 40, 50);
  g_assert_true (sit_window_set_border_widget (SIT_WINDOW (window), widget));
  sit_window_present (SIT_WINDOW (window));
  sit_test_widget_wait_for_draw (window);
  surface = sit_native_get_surface (SIT_NATIVE (window));

  for (int stage = 0; stage < 7; stage++)
    {
      cairo_region_t *expected;

      if (stage == 1)
        {
          sit_rounded_rect_init_from_rect (&clip, &bounds, 12);
          g_assert_true (sit_widget_set_visual_clip (widget, &clip));
        }
      if (stage == 2)
        {
          bounds = GRAPHENE_RECT_INIT (0, 0, 100, 50);
          sit_rounded_rect_init_from_rect (&clip, &bounds, 20);
          g_assert_true (sit_widget_set_visual_clip (fixed, &clip));
        }
      if (stage == 3)
        {
          g_assert_true (sit_widget_set_visual_clip (fixed, NULL));
          g_assert_true (sit_widget_set_visual_clip (widget, NULL));
        }
      if (stage == 4)
        {
          bounds = GRAPHENE_RECT_INIT (20, 10, 60, 40);
          sit_rounded_rect_init_from_rect (&clip, &bounds, 12);
          g_assert_true (sit_widget_set_visual_clip (widget, &clip));
        }
      if (stage == 5)
        {
          SitTransform *reflection = sit_transform_translate (NULL, &GRAPHENE_POINT_INIT (sit_widget_get_width (widget), 0));

          reflection = sit_transform_scale (reflection, -1, 1);
          g_assert_true (sit_widget_set_visual_transform (widget, reflection));
          sit_transform_unref (reflection);
        }
      if (stage == 6)
        g_assert_true (sit_widget_set_visual_transform (widget, NULL));
      sit_test_widget_wait_for_draw (window);
      expected = sit_widget_create_border_region (widget, NULL, NULL);
      g_assert_nonnull (expected);
      g_test_message ("Bound clip stage %d", stage);
      g_assert_true (cairo_region_equal (surface->input_region, expected));
      cairo_region_destroy (expected);
    }

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char **argv)
{
  sit_test_init (&argc, &argv, NULL);
  g_test_add_func ("/sit/widget/retained-transform", retained_transform);
  g_test_add_func ("/sit/widget/retained-opacity-clip", retained_opacity_clip);
  g_test_add_func ("/sit/widget/visual-lifecycle", visual_lifecycle);
  g_test_add_func ("/sit/widget/visual-region", visual_region);
  g_test_add_func ("/sit/widget/bound-visual-clip", bound_visual_clip);
  return g_test_run ();
}
