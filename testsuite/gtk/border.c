#include <sit/sit.h>

static void
test_border_basic (void)
{
  SitBorder *border;
  SitBorder *border2;

  border = sit_border_new ();
  *border = (SitBorder) { 5, 6, 666, 777 };
  border2 = sit_border_copy (border);

  g_assert_true (memcmp (border, border2, sizeof (SitBorder)) == 0);

  sit_border_free (border);
  sit_border_free (border2);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/border/basic", test_border_basic);

  return g_test_run ();
}
