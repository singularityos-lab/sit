#include <sit/sit.h>

static void
window_role (void)
{
  SitWidget *window = sit_window_new ();

  sit_test_accessible_assert_role (window, SIT_ACCESSIBLE_ROLE_WINDOW);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
window_state (void)
{
  SitWidget *window = sit_window_new ();

  sit_window_present (SIT_WINDOW (window));

  sit_test_accessible_assert_state (window, SIT_ACCESSIBLE_STATE_HIDDEN, FALSE);

  sit_widget_set_visible (window, FALSE);

  sit_test_accessible_assert_state (window, SIT_ACCESSIBLE_STATE_HIDDEN, TRUE);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
window_properties (void)
{
  SitWidget *window = sit_window_new ();

  sit_window_set_modal (SIT_WINDOW (window), TRUE);

  sit_test_accessible_assert_property (window, SIT_ACCESSIBLE_PROPERTY_MODAL, TRUE);
  sit_window_set_modal (SIT_WINDOW (window), FALSE);

  sit_test_accessible_assert_property (window, SIT_ACCESSIBLE_PROPERTY_MODAL, FALSE);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/window/role", window_role);
  g_test_add_func ("/a11y/window/state", window_state);
  g_test_add_func ("/a11y/window/properties", window_properties);

  return g_test_run ();
}
