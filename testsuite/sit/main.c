#include <sit/sit.h>
#include <locale.h>

static void
test_init (void)
{
  gboolean ret;

  g_assert_false (sit_is_initialized ());
  ret = sit_init_check ();
  g_assert_true (ret);
  g_assert_true (sit_is_initialized ());
}

static void
test_version (void)
{
  g_assert_cmpuint (sit_get_major_version (), ==, SIT_MAJOR_VERSION);
  g_assert_cmpuint (sit_get_minor_version (), ==, SIT_MINOR_VERSION);
  g_assert_cmpuint (sit_get_micro_version (), ==, SIT_MICRO_VERSION);
  g_assert_cmpuint (sit_get_binary_age (), ==, SIT_BINARY_AGE);
  g_assert_cmpuint (sit_get_interface_age (), ==, SIT_INTERFACE_AGE);

 g_assert_null (sit_check_version (SIT_MAJOR_VERSION, SIT_MINOR_VERSION, SIT_MICRO_VERSION));
 g_assert_nonnull (sit_check_version (5, 0, 0));
 g_assert_nonnull (sit_check_version (1, 0, 0));
 g_assert_nonnull (sit_check_version (3, 1000, 10));
}

int
main (int argc, char *argv[])
{
  /* Don't use sit_test_init here because it implicitly initializes SIT. */
  (g_test_init) (&argc, &argv, NULL);
  sit_disable_setlocale();
  setlocale (LC_ALL, "C");

  g_test_add_func ("/main/init", test_init);
  g_test_add_func ("/main/version", test_version);

  return g_test_run ();
}
