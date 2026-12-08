#include <sit/sit.h>

static void
scale_role (void)
{
  SitWidget *widget = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, NULL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_SLIDER);

  g_object_unref (widget);
}

static void
scale_state (void)
{
  SitWidget *widget = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, NULL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, FALSE);

  sit_widget_set_sensitive (widget, FALSE);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, TRUE);

  g_object_unref (widget);
}

static void
scale_properties (void)
{
  SitAdjustment *adj = sit_adjustment_new (0.0, 0.0, 100.0, 1.0, 10.0, 10.0);
  SitWidget *widget = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, adj);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_HORIZONTAL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 90.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);

  sit_orientable_set_orientation (SIT_ORIENTABLE (widget), SIT_ORIENTATION_VERTICAL);
  sit_adjustment_set_value (adj, 50.);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 90.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 50.);

  sit_range_set_fill_level (SIT_RANGE (widget), 25.);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 25.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 25.);

  sit_range_set_restrict_to_fill_level (SIT_RANGE (widget), FALSE);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 90.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 25.);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/scale/role", scale_role);
  g_test_add_func ("/a11y/scale/state", scale_state);
  g_test_add_func ("/a11y/scale/properties", scale_properties);

  return g_test_run ();
}
