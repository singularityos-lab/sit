#include <sit/sit.h>

static void
expander_role (void)
{
  SitWidget *widget = sit_expander_new ("Hello");
  g_object_ref_sink (widget);

  sit_test_accessible_assert_role (widget, SIT_ACCESSIBLE_ROLE_BUTTON);

  g_object_unref (widget);
}

static void
expander_state (void)
{
  SitWidget *widget = sit_expander_new ("Hello");
  g_object_ref_sink (widget);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_EXPANDED, FALSE);

  sit_expander_set_expanded (SIT_EXPANDER (widget), TRUE);

  sit_test_accessible_assert_state (widget, SIT_ACCESSIBLE_STATE_EXPANDED, TRUE);

  g_object_unref (widget);
}

static void
expander_relations (void)
{
  SitWidget *widget = sit_expander_new ("Hello");
  SitWidget *child = sit_label_new ("Child");

  g_object_ref_sink (widget);

  sit_expander_set_child (SIT_EXPANDER (widget), child);

  sit_expander_set_expanded (SIT_EXPANDER (widget), TRUE);

  sit_test_accessible_assert_relation (widget, SIT_ACCESSIBLE_RELATION_CONTROLS, child, NULL);

  g_object_unref (widget);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/expander/role", expander_role);
  g_test_add_func ("/a11y/expander/state", expander_state);
  g_test_add_func ("/a11y/expander/relations", expander_relations);

  return g_test_run ();
}
