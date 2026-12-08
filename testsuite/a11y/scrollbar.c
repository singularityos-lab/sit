#include <sit/sit.h>

static void
scrollbar_role (void)
{
  SitWidget *widget = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, NULL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_SCROLLBAR);

  g_object_unref (widget);
}

static void
scrollbar_state (void)
{
  SitWidget *widget = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, NULL);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, FALSE);

  sit_widget_set_sensitive (widget, FALSE);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_DISABLED, TRUE);

  g_object_unref (widget);
}

static void
scrollbar_properties (void)
{
  SitAdjustment *adj = sit_adjustment_new (0.0, 0.0, 100.0, 1.0, 10.0, 10.0);
  SitWidget *widget = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, adj);
  g_object_ref_sink (widget);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_HORIZONTAL);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 90.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 0.);

  sit_orientable_set_orientation (SIT_ORIENTABLE (widget), SIT_ORIENTATION_VERTICAL);
  sit_adjustment_set_value (adj, 50.0);

  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, 90.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, 0.);
  sit_test_accessible_assert_property (widget, SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, 50.0);

  g_object_unref (widget);
}

static void
scrollbar_relations (void)
{
  SitWidget *sw = sit_scrolled_window_new ();
  SitWidget *hscrollbar;
  SitWidget *vscrollbar;
  SitWidget *child;

  g_object_ref_sink (sw);

  hscrollbar = sit_scrolled_window_get_hscrollbar (SIT_SCROLLED_WINDOW (sw));
  vscrollbar = sit_scrolled_window_get_vscrollbar (SIT_SCROLLED_WINDOW (sw));

  sit_test_accessible_assert_relation (hscrollbar, SIT_ACCESSIBLE_RELATION_CONTROLS, NULL);
  sit_test_accessible_assert_relation (vscrollbar, SIT_ACCESSIBLE_RELATION_CONTROLS, NULL);

  child = sit_text_view_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), child);

  sit_test_accessible_assert_relation (hscrollbar, SIT_ACCESSIBLE_RELATION_CONTROLS, child, NULL);
  sit_test_accessible_assert_relation (vscrollbar, SIT_ACCESSIBLE_RELATION_CONTROLS, child, NULL);

  g_object_unref (sw);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/scrollbar/role", scrollbar_role);
  g_test_add_func ("/a11y/scrollbar/state", scrollbar_state);
  g_test_add_func ("/a11y/scrollbar/properties", scrollbar_properties);
  g_test_add_func ("/a11y/scrollbar/relations", scrollbar_relations);

  return g_test_run ();
}
