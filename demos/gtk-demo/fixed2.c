/* Fixed Layout / Transformations
 * #Keywords: SitLayoutManager
 *
 * SitFixed is a container that allows placing and transforming
 * widgets manually.
 *
 * This demo shows how to rotate and scale a child widget using
 * a transform.
 */

#include <sit/sit.h>

static SitWidget *demo_window = NULL;
static gint64 start_time = 0;

static gboolean
tick_cb (SitWidget     *widget,
         GdkFrameClock *frame_clock,
         gpointer       user_data)
{
  SitFixed *fixed = SIT_FIXED (widget);
  SitWidget *child = user_data;
  gint64 now = g_get_monotonic_time ();
  double duration;
  double angle;
  double width, height;
  double child_width, child_height;
  GskTransform *transform;
  double scale;

  duration = (now - start_time) / (double) G_TIME_SPAN_SECOND;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);

  child_width = sit_widget_get_width (child);
  child_height = sit_widget_get_height (child);

  angle = duration * 90;
  scale = 2 + sin (duration * M_PI);

  transform = gsk_transform_translate (
      gsk_transform_scale (
          gsk_transform_rotate (
              gsk_transform_translate (NULL,
                  &GRAPHENE_POINT_INIT (width / 2, height / 2)),
              angle),
          scale, scale),
      &GRAPHENE_POINT_INIT (- child_width / 2,  - child_height / 2));

  sit_fixed_set_child_transform (fixed, child, transform);

  gsk_transform_unref (transform);

  return G_SOURCE_CONTINUE;
}

static SitWidget *
create_demo_window (SitWidget *do_widget)
{
  SitWidget *window, *sw, *fixed, *child;

  window = sit_window_new ();
  sit_window_set_display (SIT_WINDOW (window),  sit_widget_get_display (do_widget));
  sit_window_set_title (SIT_WINDOW (window), "Fixed Layout ‐ Transformations");
  sit_window_set_default_size (SIT_WINDOW (window), 400, 300);

  sw = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sw);

  fixed = sit_fixed_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), fixed);

  child = sit_label_new ("All fixed?");
  sit_fixed_put (SIT_FIXED (fixed), child, 0, 0);
  sit_widget_set_overflow (fixed, SIT_OVERFLOW_VISIBLE);

  sit_widget_add_tick_callback (fixed, tick_cb, child, NULL);

  return window;
}

SitWidget*
do_fixed2 (SitWidget *do_widget)
{
  if (demo_window == NULL)
    demo_window = create_demo_window (do_widget);

  start_time = g_get_monotonic_time ();

  if (!sit_widget_get_visible (demo_window))
    sit_widget_set_visible (demo_window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (demo_window));

  return demo_window;
}
