#include <sit/sit.h>

SitWidget *label;


static void
change_label_button (GSimpleAction *action,
                     GVariant      *parameter,
                     gpointer       user_data)
{
  sit_label_set_label (SIT_LABEL (label), "Text set from button");
}

static void
normal_menu_item (GSimpleAction *action,
                  GVariant      *parameter,
                  gpointer       user_data)
{
  sit_label_set_label (SIT_LABEL (label), "Text set from normal menu item");
}

static void
toggle_menu_item (GSimpleAction *action,
                  GVariant      *parameter,
                  gpointer       user_data)
{
  GVariant *state = g_action_get_state (G_ACTION (action));

  sit_label_set_label (SIT_LABEL (label), "Text set from toggle menu item");

  g_simple_action_set_state (action, g_variant_new_boolean (!g_variant_get_boolean (state)));

  g_variant_unref (state);
}

static void
submenu_item (GSimpleAction *action,
              GVariant      *parameter,
              gpointer       user_data)
{
  sit_label_set_label (SIT_LABEL (label), "Text set from submenu item");
}

static void
radio (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  char *str;

  str = g_strdup_printf ("From Radio menu item %s",
                         g_variant_get_string (parameter, NULL));

  sit_label_set_label (SIT_LABEL (label), str);

  g_free (str);

  g_simple_action_set_state (action, parameter);
}



static const GActionEntry win_actions[] = {
  { "change-label-button", change_label_button, NULL, NULL, NULL },
  { "normal-menu-item",    normal_menu_item,    NULL, NULL, NULL },
  { "toggle-menu-item",    toggle_menu_item,    NULL, "true", NULL },
  { "submenu-item",        submenu_item,        NULL, NULL, NULL },
  { "radio",               radio,               "s", "'1'", NULL },
};


static const char *menu_data =
  "<interface>"
  "  <menu id=\"menu_model\">"
  "    <section>"
  "      <item>"
  "        <attribute name=\"label\">Normal Menu Item</attribute>"
  "        <attribute name=\"action\">win.normal-menu-item</attribute>"
  "      </item>"
  "      <submenu>"
  "        <attribute name=\"label\">Submenu</attribute>"
  "        <item>"
  "          <attribute name=\"label\">Submenu Item</attribute>"
  "          <attribute name=\"action\">win.submenu-item</attribute>"
  "        </item>"
  "      </submenu>"
  "      <item>"
  "        <attribute name=\"label\">Toggle Menu Item</attribute>"
  "        <attribute name=\"action\">win.toggle-menu-item</attribute>"
  "      </item>"
  "    </section>"
  "    <section>"
  "      <item>"
  "        <attribute name=\"label\">Radio 1</attribute>"
  "        <attribute name=\"action\">win.radio</attribute>"
  "        <attribute name=\"target\">1</attribute>"
  "      </item>"
  "      <item>"
  "        <attribute name=\"label\">Radio 2</attribute>"
  "        <attribute name=\"action\">win.radio</attribute>"
  "        <attribute name=\"target\">2</attribute>"
  "      </item>"
  "      <item>"
  "        <attribute name=\"label\">Radio 3</attribute>"
  "        <attribute name=\"action\">win.radio</attribute>"
  "        <attribute name=\"target\">3</attribute>"
  "      </item>"
  "    </section>"
  "  </menu>"
  "</interface>"
;


int main (int argc, char **argv)
{
  sit_init ();
  SitWidget *window = sit_window_new ();
  SitWidget *box = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  SitWidget *menubutton = sit_menu_button_new ();
  SitWidget *button1 = sit_button_new_with_label ("Change Label Text");
  SitWidget *menu;
  GSimpleActionGroup *action_group;
  SitWidget *box1;


  action_group = g_simple_action_group_new ();
  g_action_map_add_action_entries (G_ACTION_MAP (action_group),
                                   win_actions,
                                   G_N_ELEMENTS (win_actions),
                                   NULL);

  sit_widget_insert_action_group (window, "win", G_ACTION_GROUP (action_group));


  label = sit_label_new ("Initial Text");
  sit_widget_set_margin_top (label, 12);
  sit_widget_set_margin_bottom (label, 12);
  sit_box_append (SIT_BOX (box), label);
  sit_widget_set_halign (menubutton, SIT_ALIGN_CENTER);
  {
    GMenuModel *menu_model;
    SitBuilder *builder = sit_builder_new_from_string (menu_data, -1);
    menu_model = G_MENU_MODEL (sit_builder_get_object (builder, "menu_model"));

    menu = sit_popover_menu_new_from_model (menu_model);

  }
  sit_menu_button_set_popover (SIT_MENU_BUTTON (menubutton), menu);
  sit_box_append (SIT_BOX (box), menubutton);
  sit_widget_set_halign (button1, SIT_ALIGN_CENTER);
  sit_actionable_set_action_name (SIT_ACTIONABLE (button1), "win.change-label-button");
  sit_box_append (SIT_BOX (box), button1);

  box1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  button1 = sit_toggle_button_new_with_label ("Toggle");
  sit_actionable_set_action_name (SIT_ACTIONABLE (button1), "win.toggle-menu-item");
  sit_box_append (SIT_BOX (box1), button1);

  button1 = sit_check_button_new_with_label ("Check");
  sit_actionable_set_action_name (SIT_ACTIONABLE (button1), "win.toggle-menu-item");
  sit_box_append (SIT_BOX (box1), button1);

  sit_box_append (SIT_BOX (box), box1);

  box1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  button1 = sit_toggle_button_new_with_label ("Radio 1");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::1");
  sit_box_append (SIT_BOX (box1), button1);

  button1 = sit_toggle_button_new_with_label ("Radio 2");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::2");
  sit_box_append (SIT_BOX (box1), button1);

  button1 = sit_toggle_button_new_with_label ("Radio 3");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::3");
  sit_box_append (SIT_BOX (box1), button1);

  sit_box_append (SIT_BOX (box), box1);

  box1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);

  button1 = sit_check_button_new_with_label ("Radio 1");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::1");
  sit_box_append (SIT_BOX (box1), button1);

  button1 = sit_check_button_new_with_label ("Radio 2");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::2");
  sit_box_append (SIT_BOX (box1), button1);

  button1 = sit_check_button_new_with_label ("Radio 3");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button1), "win.radio::3");
  sit_box_append (SIT_BOX (box1), button1);

  sit_box_append (SIT_BOX (box), box1);

  sit_window_set_child (SIT_WINDOW (window), box);

  sit_window_present (SIT_WINDOW (window));
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);
  return 0;
}
