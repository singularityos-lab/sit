#include <sit/sit.h>

/* Some of the accessible attributes are general enough
 * that SIT maintains them for every widget. These tests
 * are checking them.
 */

static void
test_hidden (void)
{
  SitWidget *window;
  SitWidget *widget;

  window = sit_window_new ();
  widget = sit_button_new ();
  sit_window_set_child (SIT_WINDOW (window), widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_HIDDEN, TRUE);

  sit_window_present (SIT_WINDOW (window));

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_HIDDEN, FALSE);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_disabled (void)
{
  SitWidget *widget;

  widget = sit_expander_new ("");
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, FALSE);

  sit_widget_set_sensitive (widget, FALSE);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, TRUE);

  g_object_unref (widget);
}

static void
test_orientation (void)
{
  SitWidget *widget;

  widget = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, NULL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_HORIZONTAL);

  sit_orientable_set_orientation (SIT_ORIENTABLE (widget), SIT_ORIENTATION_VERTICAL);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);

  g_object_unref (widget);
}

static void
test_labelled_by (void)
{
  SitWidget *widget;
  SitWidget *label;

  widget = sit_switch_new ();
  g_object_ref_sink (widget);

  sit_test_accessible_assert_relation (widget, SIT_ACCESSIBLE_RELATION_LABELLED_BY, NULL);

  label = sit_label_new ("Switch");
  g_object_ref_sink (label);
  sit_widget_add_mnemonic_label (widget, label);

  sit_test_accessible_assert_relation (widget, SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL);

  g_object_unref (widget);
  g_object_unref (label);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/general/hidden", test_hidden);
  g_test_add_func ("/a11y/general/disabled", test_disabled);
  g_test_add_func ("/a11y/general/orientation", test_orientation);
  g_test_add_func ("/a11y/general/labelled-by", test_labelled_by);

  return g_test_run ();
}
