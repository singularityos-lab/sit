#include <sit/sit.h>

static void
value_set_unset (void)
{
  SitAdjustment *adjustment = sit_adjustment_new (0, 0, 100, 1, 10, 10);
  SitWidget *scrollbar = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, adjustment);

  g_object_ref_sink (scrollbar);

  sit_test_accessible_assert_property (scrollbar, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);

  sit_adjustment_set_value (adjustment, 10);

  sit_test_accessible_assert_property (scrollbar, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 10.);

  sit_adjustment_set_value (adjustment, 0);

  sit_test_accessible_assert_property (scrollbar, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);

  g_object_unref (scrollbar);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/value/set-unset", value_set_unset);

  return g_test_run ();
}
