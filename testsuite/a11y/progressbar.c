#include <sit/sit.h>

static void
progress_bar_role (void)
{
  SitWidget *widget = sit_progress_bar_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_PROGRESS_BAR);

  g_object_unref (widget);
}

static void
progress_bar_state (void)
{
  SitWidget *widget = sit_progress_bar_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_BUSY, FALSE);

  sit_progress_bar_pulse (SIT_PROGRESS_BAR (widget));

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_BUSY, TRUE);

  g_object_unref (widget);
}

static void
progress_bar_properties (void)
{
  SitWidget *widget = sit_progress_bar_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 1.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT, NULL);

  sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (widget), 0.5);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 1.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.5);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT, NULL);
  g_assert_false (sit_test_accessible_has_property (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT));

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/progressbar/role", progress_bar_role);
  g_test_add_func ("/a11y/progressbar/state", progress_bar_state);
  g_test_add_func ("/a11y/progressbar/properties", progress_bar_properties);

  return g_test_run ();
}
