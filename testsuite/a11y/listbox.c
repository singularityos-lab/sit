#include <sit/sit.h>

static void
listbox_role (void)
{
  SitWidget *widget = sit_list_box_new ();

  g_object_ref_sink (widget);

  sit_list_box_append (SIT_LIST_BOX (widget), sit_label_new ("a"));

  sit_test_accessible_assert_role (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_ROLE_LIST);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_ROLE_LIST_ITEM);

  g_object_unref (widget);
}

static void
listbox_state (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *widget = sit_list_box_new ();

  sit_window_set_child (SIT_WINDOW (window), widget);

  sit_list_box_append (SIT_LIST_BOX (widget), sit_label_new ("a"));

  sit_test_accessible_assert_state (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_STATE_SELECTED, FALSE);

  sit_list_box_select_row (SIT_LIST_BOX (widget),
                           SIT_LIST_BOX_ROW (sit_widget_get_first_child (widget)));

  sit_test_accessible_assert_state (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_STATE_SELECTED, TRUE);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
listbox_properties (void)
{
  SitWidget *widget = sit_list_box_new ();

  g_object_ref_sink (widget);

  sit_list_box_append (SIT_LIST_BOX (widget), sit_label_new ("a"));

  sit_test_accessible_assert_property (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, FALSE);

  sit_list_box_set_selection_mode (SIT_LIST_BOX (widget), SIT_SELECTION_MULTIPLE);

  sit_test_accessible_assert_property (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, TRUE);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/listbox/role", listbox_role);
  g_test_add_func ("/a11y/listbox/state", listbox_state);
  g_test_add_func ("/a11y/listbox/properties", listbox_properties);

  return g_test_run ();
}
