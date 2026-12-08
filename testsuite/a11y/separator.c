#include <sit/sit.h>

static void
separator_role (void)
{
  SitWidget *widget = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_SEPARATOR);

  g_object_unref (widget);
}

static void
separator_properties (void)
{
  SitWidget *widget = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_HORIZONTAL);

  sit_orientable_set_orientation (SIT_ORIENTABLE (widget), SIT_ORIENTATION_VERTICAL);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/separator/role", separator_role);
  g_test_add_func ("/a11y/separator/properties", separator_properties);

  return g_test_run ();
}
