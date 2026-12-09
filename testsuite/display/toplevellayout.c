#include <stdlib.h>
#include <sit/sit.h>

static void
test_toplevel_layout_basic (void)
{
  SitToplevelLayout *layout;
  SitToplevelLayout *layout2;
  gboolean max;
  gboolean full;
  SitMonitor *monitor;

  layout = sit_toplevel_layout_new ();

  g_assert_false (sit_toplevel_layout_get_maximized (layout, &max));
  g_assert_false (sit_toplevel_layout_get_fullscreen (layout, &full));

  sit_toplevel_layout_set_maximized (layout, TRUE);
  g_assert_true (sit_toplevel_layout_get_maximized (layout, &max));
  g_assert_true (max);

  layout2 = sit_toplevel_layout_copy (layout);
  sit_toplevel_layout_ref (layout2);
  g_assert_true (sit_toplevel_layout_equal (layout, layout2));
  sit_toplevel_layout_unref (layout2);

  sit_toplevel_layout_set_maximized (layout, FALSE);
  g_assert_false (sit_toplevel_layout_equal (layout, layout2));

  monitor = g_list_model_get_item (sit_display_get_monitors (sit_display_get_default ()), 0);
  sit_toplevel_layout_set_fullscreen (layout, TRUE, monitor);

  g_assert_true (sit_toplevel_layout_get_fullscreen (layout, &full));
  g_assert_true (full);
  g_assert_true (monitor == sit_toplevel_layout_get_fullscreen_monitor (layout));

  g_object_unref (monitor);

  sit_toplevel_layout_unref (layout2);
  sit_toplevel_layout_unref (layout);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);

  sit_init ();

  g_test_add_func ("/toplevellayout/basic", test_toplevel_layout_basic);

  return g_test_run ();
}
