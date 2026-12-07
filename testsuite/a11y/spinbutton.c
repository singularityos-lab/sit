#include <sit/sit.h>

static void
spinbutton_role (void)
{
  SitWidget *widget = sit_spin_button_new_with_range (0, 100, 1);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_SPIN_BUTTON);

  g_object_unref (widget);
}

static void
spinbutton_properties (void)
{
  SitWidget *widget = sit_spin_button_new_with_range (0, 100, 1);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 100.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);

  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), 50.);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 100.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 50.0);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/spinbutton/role", spinbutton_role);
  g_test_add_func ("/a11y/spinbutton/properties", spinbutton_properties);

  return g_test_run ();
}
