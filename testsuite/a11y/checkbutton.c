#include <sit/sit.h>

static void
check_button_role (void)
{
  SitWidget *button = sit_check_button_new ();
  g_object_ref_sink (button);

  sit_test_accessible_assert_role (button, SIT_ACCESSIBLE_ROLE_CHECKBOX);

  g_object_unref (button);
}

static void
check_button_checked (void)
{
  SitWidget *button = sit_check_button_new ();
  g_object_ref_sink (button);

  sit_test_accessible_assert_state (button, SIT_ACCESSIBLE_STATE_CHECKED, SIT_ACCESSIBLE_TRISTATE_FALSE);

  sit_check_button_set_active (SIT_CHECK_BUTTON (button), TRUE);

  sit_test_accessible_assert_state (button, SIT_ACCESSIBLE_STATE_CHECKED, SIT_ACCESSIBLE_TRISTATE_TRUE);

  sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), TRUE);

  sit_test_accessible_assert_state (button, SIT_ACCESSIBLE_STATE_CHECKED, SIT_ACCESSIBLE_TRISTATE_MIXED);

  g_object_unref (button);
}

static void
check_button_label (void)
{
  SitWidget *button = sit_check_button_new_with_label ("Hello");
  g_object_ref_sink (button);

  sit_test_accessible_assert_property (button, SIT_ACCESSIBLE_PROPERTY_LABEL, "Hello");

  g_object_unref (button);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/checkbutton/role", check_button_role);
  g_test_add_func ("/a11y/checkbutton/checked", check_button_checked);
  g_test_add_func ("/a11y/checkbutton/label", check_button_label);

  return g_test_run ();
}
