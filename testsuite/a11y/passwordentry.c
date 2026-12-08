#include <sit/sit.h>

static void
password_entry_role (void)
{
  SitWidget *widget = sit_password_entry_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_TEXT_BOX);

  g_object_unref (widget);
}

static void
password_entry_properties (void)
{
  SitWidget *widget = sit_password_entry_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, NULL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_READ_ONLY, FALSE);

  g_object_set (widget, "placeholder-text", "Hello", NULL);
  sit_editable_set_editable (SIT_EDITABLE (widget), FALSE);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, "Hello");
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_READ_ONLY, TRUE);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/passwordentry/role", password_entry_role);
  g_test_add_func ("/a11y/passwordentry/properties", password_entry_properties);

  return g_test_run ();
}
