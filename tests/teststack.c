#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

SitWidget *stack;
SitWidget *switcher;
SitWidget *sidebar;
SitWidget *w1;

static void
set_visible_child (SitWidget *button, gpointer data)
{
  sit_stack_set_visible_child (SIT_STACK (stack), SIT_WIDGET (data));
}

static void
set_visible_child_name (SitWidget *button, gpointer data)
{
  sit_stack_set_visible_child_name (SIT_STACK (stack), (const char *)data);
}

static void
toggle_hhomogeneous (SitWidget *button, gpointer data)
{
  gboolean active = sit_check_button_get_active (SIT_CHECK_BUTTON (button));
  sit_stack_set_hhomogeneous (SIT_STACK (stack), active);
}

static void
toggle_vhomogeneous (SitWidget *button, gpointer data)
{
  gboolean active = sit_check_button_get_active (SIT_CHECK_BUTTON (button));
  sit_stack_set_vhomogeneous (SIT_STACK (stack), active);
}

static void
toggle_icon_name (SitWidget *button, gpointer data)
{
  gboolean active = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button));
  SitStackPage *page;

  page = sit_stack_get_page (SIT_STACK (stack), w1);
  g_object_set (page, "icon-name", active ? "edit-find-symbolic" : NULL, NULL);
}

static void
toggle_transitions (SitWidget *combo, gpointer data)
{
  int id = sit_combo_box_get_active (SIT_COMBO_BOX (combo));
  sit_stack_set_transition_type (SIT_STACK (stack), id);
}

static void
on_back_button_clicked (SitButton *button, gpointer user_data)
{
  const char *seq[] = { "1", "2", "3" };
  const char *vis;
  int i;

  vis = sit_stack_get_visible_child_name (SIT_STACK (stack));

  for (i = 1; i < G_N_ELEMENTS (seq); i++)
    {
      if (g_strcmp0 (vis, seq[i]) == 0)
        {
          sit_stack_set_visible_child_full (SIT_STACK (stack), seq[i - 1], SIT_STACK_TRANSITION_TYPE_SLIDE_RIGHT);
          break;
        }
    }
}

static void
on_forward_button_clicked (SitButton *button, gpointer user_data)
{
  const char *seq[] = { "1", "2", "3" };
  const char *vis;
  int i;

  vis = sit_stack_get_visible_child_name (SIT_STACK (stack));

  for (i = 0; i < G_N_ELEMENTS (seq) - 1; i++)
    {
      if (g_strcmp0 (vis, seq[i]) == 0)
        {
          sit_stack_set_visible_child_full (SIT_STACK (stack), seq[i + 1], SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT);
          break;
        }
    }
}

static void
update_back_button_sensitivity (SitStack *_stack, GParamSpec *pspec, SitWidget *button)
{
  const char *vis;

  vis = sit_stack_get_visible_child_name (SIT_STACK (stack));
  sit_widget_set_sensitive (button, g_strcmp0 (vis, "1") != 0);
}

static void
update_forward_button_sensitivity (SitStack *_stack, GParamSpec *pspec, SitWidget *button)
{
  const char *vis;

  vis = sit_stack_get_visible_child_name (SIT_STACK (stack));
  sit_widget_set_sensitive (button, g_strcmp0 (vis, "3") != 0);
}

int
main (int argc,
      char ** argv)
{
  SitWidget *window, *box, *button, *hbox, *combo, *layout;
  SitWidget *w2, *w3;
  SitListStore* store;
  SitWidget *tree_view;
  SitTreeViewColumn *column;
  SitCellRenderer *renderer;
  SitWidget *scrolled_win;
  int i;
  SitTreeIter iter;
  GEnumClass *class;
  SitStackPage *page;

  sit_init ();

  window = sit_window_new ();
  sit_widget_set_size_request (window, 300, 300);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);

  switcher = sit_stack_switcher_new ();
  sit_box_append (SIT_BOX (box), switcher);

  stack = sit_stack_new ();

  /* Make transitions longer so we can see that they work */
  sit_stack_set_transition_duration (SIT_STACK (stack), 1500);

  sit_widget_set_halign (stack, SIT_ALIGN_START);
  sit_widget_set_vexpand (stack, TRUE);

  /* Add sidebar before stack */
  sidebar = sit_stack_sidebar_new ();
  sit_stack_sidebar_set_stack (SIT_STACK_SIDEBAR (sidebar), SIT_STACK (stack));
  layout = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (layout), sidebar);
  sit_widget_set_hexpand (stack, TRUE);
  sit_box_append (SIT_BOX (layout), stack);

  sit_box_append (SIT_BOX (box), layout);

  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));

  w1 = sit_text_view_new ();
  sit_text_buffer_set_text (sit_text_view_get_buffer (SIT_TEXT_VIEW (w1)),
			    "This is a\nTest\nBalh!", -1);

  sit_stack_add_titled (SIT_STACK (stack), w1, "1", "1");

  w2 = sit_button_new_with_label ("Gazoooooooooooooooonk");
  sit_stack_add_titled (SIT_STACK (stack), w2, "2", "2");
  page = sit_stack_get_page (SIT_STACK (stack), w2);
  g_object_set (page, "needs-attention", TRUE, NULL);


  scrolled_win = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_win),
				  SIT_POLICY_AUTOMATIC,
				  SIT_POLICY_AUTOMATIC);
  sit_widget_set_size_request (scrolled_win, 100, 200);


  store = sit_list_store_new (1, G_TYPE_STRING);

  for (i = 0; i < 40; i++)
    sit_list_store_insert_with_values (store, &iter, i, 0,  "Testvalule", -1);

  tree_view = sit_tree_view_new_with_model (SIT_TREE_MODEL (store));

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_win), tree_view);
  w3 = scrolled_win;

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Target", renderer,
						     "text", 0, NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  sit_stack_add_titled (SIT_STACK (stack), w3, "3", "3");

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (box), hbox);

  button = sit_button_new_with_label ("1");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child, w1);

  button = sit_button_new_with_label ("2");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child, w2);

  button = sit_button_new_with_label ("3");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child, w3);

  button = sit_button_new_with_label ("1");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child_name, (gpointer) "1");

  button = sit_button_new_with_label ("2");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child_name, (gpointer) "2");

  button = sit_button_new_with_label ("3");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) set_visible_child_name, (gpointer) "3");

  button = sit_check_button_new ();
  sit_check_button_set_active (SIT_CHECK_BUTTON (button),
                               sit_stack_get_hhomogeneous (SIT_STACK (stack)));
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) toggle_hhomogeneous, NULL);

  button = sit_check_button_new_with_label ("homogeneous");
  sit_check_button_set_active (SIT_CHECK_BUTTON (button),
                               sit_stack_get_vhomogeneous (SIT_STACK (stack)));
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) toggle_vhomogeneous, NULL);

  button = sit_toggle_button_new_with_label ("Add icon");
  g_signal_connect (button, "toggled", (GCallback) toggle_icon_name, NULL);
  sit_box_append (SIT_BOX (hbox), button);

  combo = sit_combo_box_text_new ();
  class = g_type_class_ref (SIT_TYPE_STACK_TRANSITION_TYPE);
  for (i = 0; i < class->n_values; i++)
    sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), class->values[i].value_nick);
  g_type_class_unref (class);

  sit_box_append (SIT_BOX (hbox), combo);
  g_signal_connect (combo, "changed", (GCallback) toggle_transitions, NULL);
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 0);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (box), hbox);

  button = sit_button_new_with_label ("<");
  g_signal_connect (button, "clicked", (GCallback) on_back_button_clicked, stack);
  g_signal_connect (stack, "notify::visible-child-name",
                    (GCallback)update_back_button_sensitivity, button);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label (">");
  sit_box_append (SIT_BOX (hbox), button);
  g_signal_connect (button, "clicked", (GCallback) on_forward_button_clicked, stack);
  g_signal_connect (stack, "notify::visible-child-name",
                    (GCallback)update_forward_button_sensitivity, button);


  sit_window_present (SIT_WINDOW (window));
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  sit_window_destroy (SIT_WINDOW (window));

  return 0;
}
