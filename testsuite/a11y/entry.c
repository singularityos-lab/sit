#include <sit/sit.h>

static void
entry_role (void)
{
  SitWidget *widget = sit_entry_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_TEXT_BOX);

  g_object_unref (widget);
}

static void
entry_properties (void)
{
  SitWidget *widget = sit_entry_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, NULL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_READ_ONLY, FALSE);

  sit_entry_set_placeholder_text (SIT_ENTRY (widget), "Hello");
  sit_editable_set_editable (SIT_EDITABLE (widget), FALSE);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_PLACEHOLDER, "Hello");
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_READ_ONLY, TRUE);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/entry/role", entry_role);
  g_test_add_func ("/a11y/entry/properties", entry_properties);

  return g_test_run ();
}
