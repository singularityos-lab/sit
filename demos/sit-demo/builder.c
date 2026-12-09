/* Builder
 * #Keywords: GMenu, SitPopoverMenuBar, SitBuilder, SitShortcutController, toolbar
 *
 * Demonstrates a traditional interface, loaded from a XML description,
 * and shows how to connect actions to the menu items and toolbar buttons.
 */

#include <sit/sit.h>

static void
quit_activate (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitWidget *window = user_data;

  sit_window_destroy (SIT_WINDOW (window));
}

static void
about_activate (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *about_dlg;

  about_dlg = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "about"));
  sit_window_present (SIT_WINDOW (about_dlg));
}

static void
remove_timeout (gpointer data)
{
  guint id = GPOINTER_TO_UINT (data);

  g_source_remove (id);
}

static int
pop_message (gpointer data)
{
  SitWidget *status = data;

  sit_label_set_label (SIT_LABEL (status), "");
  g_object_set_data (G_OBJECT (status), "timeout", GUINT_TO_POINTER (0));

  return G_SOURCE_REMOVE;
}

static void
status_message (SitWidget  *status,
                const char *text)
{
  guint id;

  id = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (status), "timeout"));
  if (id)
    g_source_remove (id);

  sit_label_set_text (SIT_LABEL (status), text);

  id = g_timeout_add (5000, pop_message, status);

  g_object_set_data_full (G_OBJECT (status), "timeout", GUINT_TO_POINTER (id), remove_timeout);
}

static void
help_activate (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitWidget *status;

  status = SIT_WIDGET (g_object_get_data (G_OBJECT (user_data), "status"));
  status_message (status, "Help not available");
}

static void
not_implemented (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  SitWidget *status;
  char *text;

  text = g_strdup_printf ("Action “%s” not implemented", g_action_get_name (G_ACTION (action)));
  status = SIT_WIDGET (g_object_get_data (G_OBJECT (user_data), "status"));
  status_message (status, text);
  g_free (text);
}

static GActionEntry win_entries[] = {
  { "new", not_implemented, NULL, NULL, NULL },
  { "open", not_implemented, NULL, NULL, NULL },
  { "save", not_implemented, NULL, NULL, NULL },
  { "save-as", not_implemented, NULL, NULL, NULL },
  { "copy", not_implemented, NULL, NULL, NULL },
  { "cut", not_implemented, NULL, NULL, NULL },
  { "paste", not_implemented, NULL, NULL, NULL },
  { "quit", quit_activate, NULL, NULL, NULL },
  { "about", about_activate, NULL, NULL, NULL },
  { "help", help_activate, NULL, NULL, NULL }
};

SitWidget *
do_builder (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  GActionGroup *actions;

  if (!window)
    {
      SitBuilder *builder;
      SitWidget *about;
      SitWidget *status;
      SitEventController *controller;

      builder = sit_builder_new_from_resource ("/builder/demo.ui");

      window = SIT_WIDGET (sit_builder_get_object (builder, "window1"));
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      actions = (GActionGroup*)g_simple_action_group_new ();
      g_action_map_add_action_entries (G_ACTION_MAP (actions),
                                       win_entries, G_N_ELEMENTS (win_entries),
                                       window);
      sit_widget_insert_action_group (window, "win", actions);

      controller = sit_shortcut_controller_new ();
      sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (controller),
                                         SIT_SHORTCUT_SCOPE_GLOBAL);
      sit_widget_add_controller (window, controller);
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_n, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.new")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_o, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.open")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_s, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.save")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_s, SIT_CONTROL_MASK|SIT_SHIFT_MASK),
                             sit_named_action_new ("win.save-as")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_q, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.quit")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_c, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.copy")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_x, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.cut")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_v, SIT_CONTROL_MASK),
                             sit_named_action_new ("win.paste")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_F1, 0),
                             sit_named_action_new ("win.help")));
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
           sit_shortcut_new (sit_keyval_trigger_new (SIT_KEY_F7, 0),
                             sit_named_action_new ("win.about")));

      about = SIT_WIDGET (sit_builder_get_object (builder, "aboutdialog1"));
      sit_window_set_transient_for (SIT_WINDOW (about), SIT_WINDOW (window));
      sit_window_set_hide_on_close (SIT_WINDOW (about), TRUE);
      g_object_set_data_full (G_OBJECT (window), "about",
                              about, (GDestroyNotify)sit_window_destroy);

      status = SIT_WIDGET (sit_builder_get_object (builder, "statusbar1"));
      g_object_set_data (G_OBJECT (window), "status", status);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
