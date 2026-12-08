#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
dialog_role (void)
{
  SitWidget *dialog = sit_dialog_new ();

  sit_test_accessible_assert_role (dialog, SIT_ACCESSIBLE_ROLE_DIALOG);

  sit_window_destroy (SIT_WINDOW (dialog));
}

static void
dialog_state (void)
{
  SitWidget *dialog = sit_dialog_new ();

  sit_window_present (SIT_WINDOW (dialog));

  sit_test_accessible_assert_state (dialog, SIT_ACCESSIBLE_STATE_HIDDEN, FALSE);

  sit_widget_hide (dialog);

  sit_test_accessible_assert_state (dialog, SIT_ACCESSIBLE_STATE_HIDDEN, TRUE);

  sit_window_destroy (SIT_WINDOW (dialog));
}

static void
dialog_properties (void)
{
  SitWidget *dialog = sit_dialog_new ();

  sit_window_set_modal (SIT_WINDOW (dialog), TRUE);

  sit_test_accessible_assert_property (dialog, SIT_ACCESSIBLE_PROPERTY_MODAL, TRUE);
  sit_window_set_modal (SIT_WINDOW (dialog), FALSE);

  sit_test_accessible_assert_property (dialog, SIT_ACCESSIBLE_PROPERTY_MODAL, FALSE);

  sit_window_destroy (SIT_WINDOW (dialog));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/dialog/role", dialog_role);
  g_test_add_func ("/a11y/dialog/state", dialog_state);
  g_test_add_func ("/a11y/dialog/properties", dialog_properties);

  return g_test_run ();
}
