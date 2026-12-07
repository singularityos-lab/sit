#include <sit/sit.h>

static void
switch_role (void)
{
  SitWidget *widget = sit_switch_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_SWITCH);

  g_object_unref (widget);
}

static void
switch_state (void)
{
  SitWidget *widget = sit_switch_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_CHECKED, FALSE);

  sit_switch_set_active (SIT_SWITCH (widget), TRUE);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_CHECKED, TRUE);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/switch/role", switch_role);
  g_test_add_func ("/a11y/switch/state", switch_state);

  return g_test_run ();
}
