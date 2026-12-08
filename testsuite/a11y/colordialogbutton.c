#include <sit/sit.h>

static void
color_dialog_button_role (void)
{
  SitWidget *window, *widget;

  widget = sit_color_dialog_button_new (NULL);
  window = sit_window_new ();
  sit_window_set_child (SIT_WINDOW (window), widget);
  sit_window_present (SIT_WINDOW (window));

  while (!sit_widget_get_realized (widget))
    g_main_context_iteration (NULL, FALSE);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_GROUP);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/color-dialog-button/role", color_dialog_button_role);

  return g_test_run ();
}
