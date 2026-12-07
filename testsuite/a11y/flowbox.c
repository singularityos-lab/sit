#include <sit/sit.h>

static void
flowbox_role (void)
{
  SitWidget *widget = sit_flow_box_new ();

  g_object_ref_sink (widget);

  sit_flow_box_insert (SIT_FLOW_BOX (widget), sit_label_new ("a"), 0);

  sit_test_accessible_assert_role (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_ROLE_GRID);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_ROLE_GRID_CELL);

  g_object_unref (widget);
}

static void
flowbox_state (void)
{
  SitWidget *window = sit_window_new ();
  SitWidget *widget = sit_flow_box_new ();

  sit_window_set_child (SIT_WINDOW (window), widget);

  sit_flow_box_insert (SIT_FLOW_BOX (widget), sit_label_new ("a"), 0);

  sit_test_accessible_assert_state (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_STATE_SELECTED, FALSE);

  sit_flow_box_select_child (SIT_FLOW_BOX (widget),
                             SIT_FLOW_BOX_CHILD (sit_widget_get_first_child (widget)));

  sit_test_accessible_assert_state (SIT_ACCESSIBLE (sit_widget_get_first_child (widget)), SIT_ACCESSIBLE_STATE_SELECTED, TRUE);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
flowbox_properties (void)
{
  SitWidget *widget = sit_flow_box_new ();

  g_object_ref_sink (widget);

  sit_flow_box_insert (SIT_FLOW_BOX (widget), sit_label_new ("a"), 0);

  sit_test_accessible_assert_property (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, FALSE);

  sit_flow_box_set_selection_mode (SIT_FLOW_BOX (widget), SIT_SELECTION_MULTIPLE);

  sit_test_accessible_assert_property (SIT_ACCESSIBLE (widget), SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, TRUE);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/flowbox/role", flowbox_role);
  g_test_add_func ("/a11y/flowbox/state", flowbox_state);
  g_test_add_func ("/a11y/flowbox/properties", flowbox_properties);

  return g_test_run ();
}
