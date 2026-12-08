#include <sit/sit.h>

static void
capture_widget_destroy (void)
{
  SitWidget *searchbar = sit_search_bar_new ();
  SitWidget *button = sit_button_new ();

  g_object_ref_sink (searchbar);
  g_object_ref_sink (button);

  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (searchbar), button);

  g_assert_true (sit_search_bar_get_key_capture_widget (SIT_SEARCH_BAR (searchbar)) == button);

  g_object_unref (button);

  g_assert_null (sit_search_bar_get_key_capture_widget (SIT_SEARCH_BAR (searchbar)));

  g_object_unref (searchbar);
}

static void
capture_widget_unset (void)
{
  SitWidget *searchbar = sit_search_bar_new ();
  SitWidget *button = sit_button_new ();

  g_object_ref_sink (searchbar);
  g_object_ref_sink (button);

  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (searchbar), button);

  g_assert_true (sit_search_bar_get_key_capture_widget (SIT_SEARCH_BAR (searchbar)) == button);

  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (searchbar), NULL);

  g_assert_null (sit_search_bar_get_key_capture_widget (SIT_SEARCH_BAR (searchbar)));

  g_object_unref (searchbar);
  g_object_unref (button);
}

int
main (int   argc,
      char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/searchbar/capture-widget-destroy", capture_widget_destroy);
  g_test_add_func ("/searchbar/capture-widget-unset", capture_widget_unset);

  return g_test_run();
}
