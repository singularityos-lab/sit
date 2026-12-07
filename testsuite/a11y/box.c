#include <sit/sit.h>

static void
box_role (void)
{
  SitWidget *widget = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_GENERIC);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/box/role", box_role);

  return g_test_run ();
}
