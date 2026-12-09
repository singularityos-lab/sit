#include <sit/sit.h>

static void
test_basic (void)
{
  SitDisplayManager *manager;
  SitDisplay *d, *d2;
  GSList *list;

  manager = sit_display_manager_get ();
  g_assert_nonnull (manager);

  d = sit_display_manager_get_default_display (manager);
  g_assert_nonnull (d);
  g_object_get (manager, "default-display", &d2, NULL);
  g_assert_true (d == d2);
  g_object_unref (d2);

  list = sit_display_manager_list_displays (manager);
  g_assert_nonnull (g_slist_find (list, d));
  g_slist_free (list);
}

static void
test_set_default (void)
{
  SitDisplayManager *manager;
  SitDisplay *d, *d2;
  const char *name;

  manager = sit_display_manager_get ();
  g_assert_nonnull (manager);

  d = sit_display_manager_get_default_display (manager);
  name = sit_display_get_name (d);
  d2 = sit_display_manager_open_display (manager, name);
  g_assert_true (d != d2);

  g_object_set (manager, "default-display", d2, NULL);

  d = sit_display_manager_get_default_display (manager);
  g_assert_true (d == d2);
}

static void
test_display_basic (void)
{
  SitDisplay *d = sit_display_get_default ();

  g_assert_false (sit_display_is_closed (d));
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);

  /* Open default display */
  sit_init ();

  g_test_add_func ("/display/basic", test_display_basic);
  g_test_add_func ("/displaymanager/basic", test_basic);
  g_test_add_func ("/displaymanager/set-default", test_set_default);

  return g_test_run ();
}
