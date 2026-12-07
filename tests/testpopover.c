#include <sit/sit.h>
#include <glib/gstdio.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
activate (GSimpleAction *action,
          GVariant      *parameter,
          gpointer       user_data)
{
  g_print ("%s activated\n", g_action_get_name (G_ACTION (action)));
}

static GActionEntry entries[] = {
  { "cut", activate, NULL, NULL, NULL },
  { "copy", activate, NULL, NULL, NULL },
  { "paste", activate, NULL, NULL, NULL },
  { "bold", NULL, NULL, "false", NULL },
  { "italic", NULL, NULL, "false", NULL },
  { "strikethrough", NULL, NULL, "false", NULL },
  { "underline", NULL, NULL, "false", NULL },
  { "set-view", NULL, "s", "'list'", NULL },
  { "action1", activate, NULL, NULL, NULL },
  { "action2", NULL, NULL, "true", NULL },
  { "action2a", NULL, NULL, "false", NULL },
  { "action3", NULL, "s", "'three'", NULL },
  { "action4", activate, NULL, NULL, NULL },
  { "action5", activate, NULL, NULL, NULL },
  { "action6", activate, NULL, NULL, NULL },
  { "action7", activate, NULL, NULL, NULL },
  { "action8", activate, NULL, NULL, NULL },
  { "action9", activate, NULL, NULL, NULL },
  { "action10", activate, NULL, NULL, NULL }
};

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *win;
  SitWidget *box;
  SitWidget *button;
  SitWidget *button1;
  SitWidget *button2;
  SitBuilder *builder;
  GMenuModel *model;
  GSimpleActionGroup *actions;
  SitWidget *overlay;
  SitWidget *grid;
  SitWidget *popover;
  SitWidget *popover1;
  SitWidget *popover2;
  SitWidget *label;
  SitWidget *check;
  SitWidget *combo;
  SitWidget *header_bar;
  gboolean done = FALSE;

#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  sit_init ();

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 600);
  header_bar = sit_header_bar_new ();
  sit_window_set_titlebar (SIT_WINDOW (win), header_bar);
  sit_window_set_title (SIT_WINDOW (win), "Test SitPopover");
  actions = g_simple_action_group_new ();
  g_action_map_add_action_entries (G_ACTION_MAP (actions), entries, G_N_ELEMENTS (entries), NULL);

  sit_widget_insert_action_group (win, "top", G_ACTION_GROUP (actions));

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (win), overlay);

  grid = sit_grid_new ();
  sit_widget_set_halign (grid, SIT_ALIGN_FILL);
  sit_widget_set_valign (grid, SIT_ALIGN_FILL);
  sit_grid_set_row_spacing (SIT_GRID (grid), 10);
  sit_grid_set_column_spacing (SIT_GRID (grid), 10);
  sit_overlay_set_child (SIT_OVERLAY (overlay), grid);

  label = sit_label_new ("");
  sit_widget_set_hexpand (label, TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  label = sit_label_new ("");
  sit_widget_set_hexpand (label, TRUE);
  sit_widget_set_vexpand (label, TRUE);
  sit_grid_attach (SIT_GRID (grid), label, 3, 7, 1, 1);

  builder = sit_builder_new_from_file ("popover.ui");
  model = (GMenuModel *)sit_builder_get_object (builder, "menu");

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  button = sit_menu_button_new ();
  sit_box_append (SIT_BOX (box), button);
  button1 = sit_menu_button_new ();
  sit_box_append (SIT_BOX (box), button1);
  button2 = sit_menu_button_new ();
  sit_box_append (SIT_BOX (box), button2);

  sit_menu_button_set_menu_model (SIT_MENU_BUTTON (button), model);
  popover = SIT_WIDGET (sit_menu_button_get_popover (SIT_MENU_BUTTON (button)));

  popover1 = sit_popover_menu_new_from_model_full (model, SIT_POPOVER_MENU_NESTED);
  sit_menu_button_set_popover (SIT_MENU_BUTTON (button1), popover1);

  g_object_unref (builder);
  builder = sit_builder_new_from_file ("popover2.ui");
  popover2 = (SitWidget *)sit_builder_get_object (builder, "popover");
  sit_menu_button_set_popover (SIT_MENU_BUTTON (button2), popover2);

  sit_widget_set_margin_start (box, 10);
  sit_widget_set_margin_end (box, 10);
  sit_widget_set_margin_top (box, 10);
  sit_widget_set_margin_bottom (box, 10);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), box);

  label = sit_label_new ("Popover hexpand");
  check = sit_check_button_new ();
  g_object_bind_property (check, "active", popover, "hexpand", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover1, "hexpand", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover2, "hexpand", G_BINDING_SYNC_CREATE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), check, 2, 1, 1, 1);

  label = sit_label_new ("Popover vexpand");
  check = sit_check_button_new ();
  g_object_bind_property (check, "active", popover, "vexpand", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover1, "vexpand", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover2, "vexpand", G_BINDING_SYNC_CREATE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), check, 2, 2, 1, 1);


  label = sit_label_new ("Autohide");
  check = sit_check_button_new ();
  g_object_bind_property (check, "active", popover, "autohide", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover1, "autohide", G_BINDING_SYNC_CREATE);
  g_object_bind_property (check, "active", popover2, "autohide", G_BINDING_SYNC_CREATE);
  sit_check_button_set_active (SIT_CHECK_BUTTON (check), TRUE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 3, 1, 1);
  sit_grid_attach (SIT_GRID (grid), check, 2, 3, 1, 1);

  label = sit_label_new ("Button direction");
  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "up", "Up");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "down", "Down");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "left", "Left");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "right", "Right");
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 1);
  g_object_bind_property (combo, "active", button, "direction", G_BINDING_SYNC_CREATE);
  g_object_bind_property (combo, "active", button1, "direction", G_BINDING_SYNC_CREATE);
  g_object_bind_property (combo, "active", button2, "direction", G_BINDING_SYNC_CREATE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 4, 1, 1);
  sit_grid_attach (SIT_GRID (grid), combo, 2, 4, 1, 1);

  label = sit_label_new ("Button halign");
  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "fill", "Fill");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "start", "Start");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "end", "End");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "center", "Center");
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 2);
  g_object_bind_property (combo, "active", box, "halign", G_BINDING_SYNC_CREATE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 5, 1, 1);
  sit_grid_attach (SIT_GRID (grid), combo, 2, 5, 1, 1);

  label = sit_label_new ("Button valign");
  combo = sit_combo_box_text_new ();
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "fill", "Fill");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "start", "Start");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "end", "End");
  sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "center", "Center");
  sit_combo_box_set_active (SIT_COMBO_BOX (combo), 1);
  g_object_bind_property (combo, "active", box, "valign", G_BINDING_SYNC_CREATE);
  sit_grid_attach (SIT_GRID (grid), label , 1, 6, 1, 1);
  sit_grid_attach (SIT_GRID (grid), combo, 2, 6, 1, 1);
  g_object_unref (builder);


  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (win));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
