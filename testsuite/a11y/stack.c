#include <sit/sit.h>

static void
stack_role (void)
{
  SitWidget *stack = sit_stack_new ();
  SitWidget *child1 = sit_label_new ("a");
  SitWidget *child2 = sit_label_new ("b");
  SitWidget *switcher = sit_stack_switcher_new ();
  SitWidget *child;
  SitStackPage *page;

  g_object_ref_sink (stack);
  g_object_ref_sink (switcher);

  sit_stack_add_named (SIT_STACK (stack), child1, "a");
  sit_stack_add_named (SIT_STACK (stack), child2, "b");

  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  sit_test_accessible_assert_role (SIT_ACCESSIBLE (stack), SIT_ACCESSIBLE_ROLE_GROUP);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (switcher), SIT_ACCESSIBLE_ROLE_TAB_LIST);

  child = sit_widget_get_first_child (switcher);
  page = sit_stack_get_page (SIT_STACK (stack), child1);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_ROLE_TAB);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (page), SIT_ACCESSIBLE_ROLE_TAB_PANEL);

  child = sit_widget_get_last_child (switcher);
  page = sit_stack_get_page (SIT_STACK (stack), child2);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_ROLE_TAB);
  sit_test_accessible_assert_role (SIT_ACCESSIBLE (page), SIT_ACCESSIBLE_ROLE_TAB_PANEL);

  g_object_unref (stack);
  g_object_unref (switcher);
}

static void
stack_state (void)
{
  SitWidget *stack = sit_stack_new ();
  SitWidget *child1 = sit_label_new ("a");
  SitWidget *child2 = sit_label_new ("b");
  SitWidget *switcher = sit_stack_switcher_new ();
  SitWidget *child;

  g_object_ref_sink (stack);
  g_object_ref_sink (switcher);

  sit_stack_add_named (SIT_STACK (stack), child1, "a");
  sit_stack_add_named (SIT_STACK (stack), child2, "b");

  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  child = sit_widget_get_first_child (switcher);
  sit_test_accessible_assert_state (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_STATE_SELECTED, TRUE);

  child = sit_widget_get_last_child (switcher);
  sit_test_accessible_assert_state (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_STATE_SELECTED, FALSE);

  g_object_unref (stack);
  g_object_unref (switcher);
}

static void
stack_relations (void)
{
  SitWidget *stack = sit_stack_new ();
  SitWidget *child1 = sit_label_new ("a");
  SitWidget *child2 = sit_label_new ("b");
  SitWidget *switcher = sit_stack_switcher_new ();
  SitWidget *child;
  SitStackPage *page;

  g_object_ref_sink (stack);
  g_object_ref_sink (switcher);

  sit_stack_add_named (SIT_STACK (stack), child1, "a");
  sit_stack_add_named (SIT_STACK (stack), child2, "b");

  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  child = sit_widget_get_first_child (switcher);
  page = sit_stack_get_page (SIT_STACK (stack), child1);
  sit_test_accessible_assert_relation (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_RELATION_CONTROLS, page, NULL);

  child = sit_widget_get_last_child (switcher);
  page = sit_stack_get_page (SIT_STACK (stack), child2);
  sit_test_accessible_assert_relation (SIT_ACCESSIBLE (child), SIT_ACCESSIBLE_RELATION_CONTROLS, page, NULL);

  g_object_unref (stack);
  g_object_unref (switcher);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/a11y/stack/role", stack_role);
  g_test_add_func ("/a11y/stack/state", stack_state);
  g_test_add_func ("/a11y/stack/relations", stack_relations);

  return g_test_run ();
}

