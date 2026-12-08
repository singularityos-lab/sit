#include <stdlib.h>
#include <sit/sit.h>

typedef struct
{
  SitApplication parent_instance;

  guint quit_inhibit;
  GMenu *time;
  guint timeout;
} BloatPad;

typedef SitApplicationClass BloatPadClass;

GType bloat_pad_get_type (void);
G_DEFINE_TYPE (BloatPad, bloat_pad, SIT_TYPE_APPLICATION)

static void
activate_toggle (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  GVariant *state;

  state = g_action_get_state (G_ACTION (action));
  g_action_change_state (G_ACTION (action), g_variant_new_boolean (!g_variant_get_boolean (state)));
  g_variant_unref (state);
}

static void
activate_radio (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  g_action_change_state (G_ACTION (action), parameter);
}

static void
change_fullscreen_state (GSimpleAction *action,
                         GVariant      *state,
                         gpointer       user_data)
{
  if (g_variant_get_boolean (state))
    sit_window_fullscreen (user_data);
  else
    sit_window_unfullscreen (user_data);

  g_simple_action_set_state (action, state);
}

static void
change_busy_state (GSimpleAction *action,
                   GVariant      *state,
                   gpointer       user_data)
{
  SitWindow *window = user_data;
  GApplication *application = G_APPLICATION (sit_window_get_application (window));

  /* do this twice to test multiple busy counter increases */
  if (g_variant_get_boolean (state))
    {
      g_application_mark_busy (application);
      g_application_mark_busy (application);
    }
  else
    {
      g_application_unmark_busy (application);
      g_application_unmark_busy (application);
    }

  g_simple_action_set_state (action, state);
}

static void
change_justify_state (GSimpleAction *action,
                      GVariant      *state,
                      gpointer       user_data)
{
  SitTextView *text = g_object_get_data (user_data, "bloatpad-text");
  const char *str;

  str = g_variant_get_string (state, NULL);

  if (g_str_equal (str, "left"))
    sit_text_view_set_justification (text, SIT_JUSTIFY_LEFT);
  else if (g_str_equal (str, "center"))
    sit_text_view_set_justification (text, SIT_JUSTIFY_CENTER);
  else if (g_str_equal (str, "right"))
    sit_text_view_set_justification (text, SIT_JUSTIFY_RIGHT);
  else
    /* ignore this attempted change */
    return;

  g_simple_action_set_state (action, state);
}

static void
window_copy (GSimpleAction *action,
             GVariant      *parameter,
             gpointer       user_data)
{
  SitWindow *window = SIT_WINDOW (user_data);
  SitTextView *text = g_object_get_data ((GObject*)window, "bloatpad-text");

  sit_text_buffer_copy_clipboard (sit_text_view_get_buffer (text),
                                  sit_widget_get_clipboard (SIT_WIDGET (text)));
}

static void
window_paste (GSimpleAction *action,
              GVariant      *parameter,
              gpointer       user_data)
{
  SitWindow *window = SIT_WINDOW (user_data);
  SitTextView *text = g_object_get_data ((GObject*)window, "bloatpad-text");
  
  sit_text_buffer_paste_clipboard (sit_text_view_get_buffer (text),
                                   sit_widget_get_clipboard (SIT_WIDGET (text)),
                                   NULL,
                                   TRUE);

}

static void
activate_clear (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitWindow *window = SIT_WINDOW (user_data);
  SitTextView *text = g_object_get_data ((GObject*)window, "bloatpad-text");

  sit_text_buffer_set_text (sit_text_view_get_buffer (text), "", -1);
}

static void
activate_clear_all (GSimpleAction *action,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  SitApplication *app = SIT_APPLICATION (user_data);
  GList *iter;

  for (iter = sit_application_get_windows (app); iter; iter = iter->next)
    g_action_group_activate_action (iter->data, "clear", NULL);
}

static void
text_buffer_changed_cb (SitTextBuffer *buffer,
                        gpointer       user_data)
{
  SitWindow *window = user_data;
  BloatPad *app;
  int old_n, n;

  app = (BloatPad *) sit_window_get_application (window);

  n = sit_text_buffer_get_char_count (buffer);
  if (n > 0)
    {
      if (!app->quit_inhibit)
        app->quit_inhibit = sit_application_inhibit (SIT_APPLICATION (app),
                                                     sit_application_get_active_window (SIT_APPLICATION (app)),
                                                     SIT_APPLICATION_INHIBIT_LOGOUT,
                                                     "bloatpad can't save, so you can't logout; erase your text");
    }
  else
    {
      if (app->quit_inhibit)
        {
          sit_application_uninhibit (SIT_APPLICATION (app), app->quit_inhibit);
          app->quit_inhibit = 0;
        }
    }

  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (window), "clear")), n > 0);

  if (n > 0)
    {
      GSimpleAction *spellcheck;
      spellcheck = g_simple_action_new ("spell-check", NULL);
      g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (spellcheck));
    }
  else
    g_action_map_remove_action (G_ACTION_MAP (window), "spell-check");

  old_n = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (buffer), "line-count"));
  n = sit_text_buffer_get_line_count (buffer);
  g_object_set_data (G_OBJECT (buffer), "line-count", GINT_TO_POINTER (n));

  if (old_n < 3 && n == 3)
    {
      GNotification *notification = g_notification_new ("Three lines of text");
      g_notification_set_body (notification, "Keep up the good work!");
      g_notification_add_button (notification, "Start over", "app.clear-all");
      g_application_send_notification (G_APPLICATION (app), "three-lines", notification);
      g_object_unref (notification);
    }
}

static void
fullscreen_changed (GObject    *object,
                    GParamSpec *pspec,
                    gpointer    user_data)
{
  if (sit_window_is_fullscreen (SIT_WINDOW (object)))
    sit_button_set_icon_name (SIT_BUTTON (user_data), "view-restore-symbolic");
  else
    sit_button_set_icon_name (SIT_BUTTON (user_data), "view-fullscreen-symbolic");
}

static GActionEntry win_entries[] = {
  { "copy", window_copy, NULL, NULL, NULL },
  { "paste", window_paste, NULL, NULL, NULL },
  { "fullscreen", activate_toggle, NULL, "false", change_fullscreen_state },
  { "busy", activate_toggle, NULL, "false", change_busy_state },
  { "justify", activate_radio, "s", "'left'", change_justify_state },
  { "clear", activate_clear, NULL, NULL, NULL }

};

static void
new_window (GApplication *app,
            GFile        *file)
{
  SitWidget *window, *grid, *scrolled, *view;
  SitWidget *toolbar;
  SitWidget *button;

  window = sit_application_window_new (SIT_APPLICATION (app));
  sit_window_set_default_size ((SitWindow*)window, 640, 480);
  g_action_map_add_action_entries (G_ACTION_MAP (window), win_entries, G_N_ELEMENTS (win_entries), window);
  sit_window_set_title (SIT_WINDOW (window), "Bloatpad");
  sit_application_window_set_show_menubar (SIT_APPLICATION_WINDOW (window), TRUE);

  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);

  toolbar = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (toolbar, "toolbar");
  button = sit_toggle_button_new ();
  sit_button_set_icon_name (SIT_BUTTON (button), "format-justify-left");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button), "win.justify::left");
  sit_box_append (SIT_BOX (toolbar), button);

  button = sit_toggle_button_new ();
  sit_button_set_icon_name (SIT_BUTTON (button), "format-justify-center");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button), "win.justify::center");
  sit_box_append (SIT_BOX (toolbar), button);

  button = sit_toggle_button_new ();
  sit_button_set_icon_name (SIT_BUTTON (button), "format-justify-right");
  sit_actionable_set_detailed_action_name (SIT_ACTIONABLE (button), "win.justify::right");
  sit_box_append (SIT_BOX (toolbar), button);

  button = sit_toggle_button_new ();
  sit_button_set_icon_name (SIT_BUTTON (button), "view-fullscreen-symbolic");
  sit_actionable_set_action_name (SIT_ACTIONABLE (button), "win.fullscreen");
  sit_box_append (SIT_BOX (toolbar), button);
  g_signal_connect (window, "notify::fullscreened", G_CALLBACK (fullscreen_changed), button);

  sit_grid_attach (SIT_GRID (grid), toolbar, 0, 0, 1, 1);

  scrolled = sit_scrolled_window_new ();
  sit_widget_set_hexpand (scrolled, TRUE);
  sit_widget_set_vexpand (scrolled, TRUE);
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled), TRUE);
  view = sit_text_view_new ();

  g_object_set_data ((GObject*)window, "bloatpad-text", view);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), view);

  sit_grid_attach (SIT_GRID (grid), scrolled, 0, 1, 1, 1);

  if (file != NULL)
    {
      char *contents;
      gsize length;

      if (g_file_load_contents (file, NULL, &contents, &length, NULL, NULL))
        {
          SitTextBuffer *buffer;

          buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (view));
          sit_text_buffer_set_text (buffer, contents, length);
          g_free (contents);
        }
    }
  g_signal_connect (sit_text_view_get_buffer (SIT_TEXT_VIEW (view)), "changed",
                    G_CALLBACK (text_buffer_changed_cb), window);
  text_buffer_changed_cb (sit_text_view_get_buffer (SIT_TEXT_VIEW (view)), window);

  sit_window_present (SIT_WINDOW (window));
}

static void
bloat_pad_activate (GApplication *application)
{
  new_window (application, NULL);
}

static void
bloat_pad_open (GApplication  *application,
                GFile        **files,
                int            n_files,
                const char    *hint)
{
  int i;

  for (i = 0; i < n_files; i++)
    new_window (application, files[i]);
}

static void
bloat_pad_finalize (GObject *object)
{
  G_OBJECT_CLASS (bloat_pad_parent_class)->finalize (object);
}

static void
new_activated (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  GApplication *app = user_data;

  g_application_activate (app);
}

static void
about_activated (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  sit_show_about_dialog (NULL,
                         "program-name", "Bloatpad",
                         "title", "About Bloatpad",
                         "comments", "Not much to say, really.",
                         NULL);
}

static void
quit_activated (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  GApplication *app = user_data;

  g_application_quit (app);
}

static void
combo_changed (SitDropDown *combo,
               GParamSpec  *pspec,
               gpointer     user_data)
{
  SitEntry *entry = g_object_get_data (user_data, "entry");
  SitWidget *set_button = g_object_get_data (user_data, "set-button");
  const char *action;
  char **accels;
  char *str;

  action = sit_string_object_get_string (SIT_STRING_OBJECT (sit_drop_down_get_selected_item (combo)));

  if (!action)
    return;

  accels = sit_application_get_accels_for_action (sit_window_get_application (user_data), action);
  str = g_strjoinv (",", accels);
  g_strfreev (accels);

  sit_editable_set_text (SIT_EDITABLE (entry), str);
  sit_widget_set_sensitive (set_button, FALSE);
}

static void
entry_changed (SitEntry   *entry,
               GParamSpec *pspec,
               gpointer    user_data)
{
  SitWidget *set_button = g_object_get_data (user_data, "set-button");

  sit_widget_set_sensitive (set_button, TRUE);
}

static void
close_clicked (SitButton *button,
               gpointer   user_data)
{
  sit_window_destroy (SIT_WINDOW (user_data));
}

static void
set_clicked (SitButton *button,
             gpointer   user_data)
{
  SitEntry *entry = g_object_get_data (user_data, "entry");
  SitDropDown *combo = g_object_get_data (user_data, "combo");
  const char *action;
  const char *str;
  char **accels;

  action = sit_string_object_get_string (SIT_STRING_OBJECT (sit_drop_down_get_selected_item (combo)));

  if (!action)
    return;

  str = sit_editable_get_text (SIT_EDITABLE (entry));
  accels = g_strsplit (str, ",", 0);

  sit_application_set_accels_for_action (sit_window_get_application (user_data), action, (const char **) accels);
  g_strfreev (accels);

  sit_widget_set_sensitive (SIT_WIDGET (button), FALSE);
}

static void
edit_accels (GSimpleAction *action,
             GVariant      *parameter,
             gpointer       user_data)
{
  SitApplication *app = user_data;
  SitWidget *combo;
  SitWidget *entry;
  SitWidget *header;
  SitWidget *close_button;
  SitWidget *set_button;
  SitWidget *box;
  char **actions;
  SitWidget *dialog;
  int i;
  SitStringList *strings;

  dialog = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (dialog), "Accelerators");
  sit_window_set_application (SIT_WINDOW (dialog), app);
  actions = sit_application_list_action_descriptions (app);

  header = sit_header_bar_new ();
  sit_header_bar_set_show_title_buttons (SIT_HEADER_BAR (header), FALSE);
  close_button = sit_button_new_with_label ("Close");
  g_signal_connect (close_button, "clicked", G_CALLBACK (close_clicked), dialog);
  sit_header_bar_pack_start (SIT_HEADER_BAR (header), close_button);
  set_button = sit_button_new_with_label ("Set");
  g_signal_connect (set_button, "clicked", G_CALLBACK (set_clicked), dialog);
  sit_header_bar_pack_end (SIT_HEADER_BAR (header), set_button);

  sit_window_set_titlebar (SIT_WINDOW (dialog), header);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  g_object_set (box,
                "margin-top", 10,
                "margin-bottom", 10,
                "margin-start", 10,
                "margin-end", 10,
                NULL);
  sit_window_set_child (SIT_WINDOW (dialog), box);

  strings = sit_string_list_new (NULL);
  combo = sit_drop_down_new (G_LIST_MODEL (strings), NULL);

  sit_box_append (SIT_BOX (box), combo);

  for (i = 0; actions[i]; i++)
    sit_string_list_append (strings, actions[i]);
  g_signal_connect (combo, "notify::selected", G_CALLBACK (combo_changed), dialog);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  g_signal_connect (entry, "notify::text", G_CALLBACK (entry_changed), dialog);

  sit_box_append (SIT_BOX (box), entry);
  g_object_set_data (G_OBJECT (dialog), "combo", combo);
  g_object_set_data (G_OBJECT (dialog), "entry", entry);
  g_object_set_data (G_OBJECT (dialog), "set-button", set_button);

  sit_drop_down_set_selected (SIT_DROP_DOWN (combo), 0);

  sit_window_present (SIT_WINDOW (dialog));
}

static gboolean
update_time (gpointer user_data)
{
  BloatPad *bloatpad = user_data;
  GDateTime *now;
  char *time;

  while (g_menu_model_get_n_items (G_MENU_MODEL (bloatpad->time)))
    g_menu_remove (bloatpad->time, 0);

  g_message ("Updating the time menu (which should be open now)...");

  now = g_date_time_new_now_local ();
  time = g_date_time_format (now, "%c");
  g_menu_append (bloatpad->time, time, NULL);
  g_date_time_unref (now);
  g_free (time);

  return G_SOURCE_CONTINUE;
}

static void
time_active_changed (GSimpleAction *action,
                     GVariant      *state,
                     gpointer       user_data)
{
  BloatPad *bloatpad = user_data;

  if (g_variant_get_boolean (state))
    {
      if (!bloatpad->timeout)
        {
          bloatpad->timeout = g_timeout_add (1000, update_time, bloatpad);
          update_time (bloatpad);
        }
    }
  else
    {
      if (bloatpad->timeout)
        {
          g_source_remove (bloatpad->timeout);
          bloatpad->timeout = 0;
        }
    }

  g_simple_action_set_state (action, state);
}

static GActionEntry app_entries[] = {
  { "new", new_activated, NULL, NULL, NULL },
  { "about", about_activated, NULL, NULL, NULL },
  { "quit", quit_activated, NULL, NULL, NULL },
  { "edit-accels", edit_accels },
  { "time-active", NULL, NULL, "false", time_active_changed },
  { "clear-all", activate_clear_all }
};

static void
dump_accels (SitApplication *app)
{
  char **actions;
  int i;

  actions = sit_application_list_action_descriptions (app);
  for (i = 0; actions[i]; i++)
    {
      char **accels;
      char *str;

      accels = sit_application_get_accels_for_action (app, actions[i]);

      str = g_strjoinv (",", accels);
      g_print ("%s -> %s\n", actions[i], str);
      g_strfreev (accels);
      g_free (str);
    }
  g_strfreev (actions);
}

static void
bloat_pad_startup (GApplication *application)
{
  BloatPad *bloatpad = (BloatPad*) application;
  SitApplication *app = SIT_APPLICATION (application);
  GMenu *menu;
  GMenuItem *item;
  GBytes *bytes;
  GIcon *icon;
  GIcon *icon2;
  GEmblem *emblem;
  GFile *file;
  int i;
  struct {
    const char *action_and_target;
    const char *accelerators[2];
  } accels[] = {
    { "app.new", { "<Control>n", NULL } },
    { "app.quit", { "<Control>q", NULL } },
    { "win.copy", { "<Control>c", NULL } },
    { "win.paste", { "<Control>p", NULL } },
    { "win.justify::left", { "<Control>l", NULL } },
    { "win.justify::center", { "<Control>m", NULL } },
    { "win.justify::right", { "<Control>r", NULL } }
  };

  G_APPLICATION_CLASS (bloat_pad_parent_class)
    ->startup (application);

  g_action_map_add_action_entries (G_ACTION_MAP (application), app_entries, G_N_ELEMENTS (app_entries), application);

  for (i = 0; i < G_N_ELEMENTS (accels); i++)
    sit_application_set_accels_for_action (app, accels[i].action_and_target, accels[i].accelerators);

  menu = sit_application_get_menu_by_id (SIT_APPLICATION (application), "icon-menu");

  file = g_file_new_for_uri ("resource:///org/sinty/sit/icons/16x16/actions/insert-image.png");
  icon = g_file_icon_new (file);
  item = g_menu_item_new ("File Icon", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);
  g_object_unref (file);

  icon = g_themed_icon_new ("edit-find");
  item = g_menu_item_new ("Themed Icon", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);

  bytes = g_resources_lookup_data ("/org/sinty/sit/icons/16x16/actions/media-eject.png", 0, NULL);
  icon = g_bytes_icon_new (bytes);
  item = g_menu_item_new ("Bytes Icon", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);
  g_bytes_unref (bytes);

  icon = G_ICON (sit_texture_new_from_resource ("/org/sinty/sit/icons/16x16/actions/folder-new.png"));
  item = g_menu_item_new ("Texture", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);

  file = g_file_new_for_uri ("resource:///org/sinty/sit/icons/16x16/actions/bookmark-new.png");
  icon = g_file_icon_new (file);
  emblem = g_emblem_new (icon);
  g_object_unref (icon);
  g_object_unref (file);
  file = g_file_new_for_uri ("resource:///org/sinty/sit/icons/16x16/actions/dialog-warning.png");
  icon2 = g_file_icon_new (file);
  icon = g_emblemed_icon_new (icon2, emblem);
  item = g_menu_item_new ("Emblemed Icon", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);
  g_object_unref (icon2);
  g_object_unref (file);
  g_object_unref (emblem);

  icon = g_themed_icon_new ("weather-severe-alert-symbolic");
  item = g_menu_item_new ("Symbolic Icon", NULL);
  g_menu_item_set_icon (item, icon);
  g_menu_append_item (menu, item);
  g_object_unref (item);
  g_object_unref (icon);

  const char *new_accels[] = { "<Control>n", "<Control>t", NULL };
  sit_application_set_accels_for_action (SIT_APPLICATION (application), "app.new", new_accels);

  dump_accels (SIT_APPLICATION (application));
  //sit_application_set_menubar (SIT_APPLICATION (application), G_MENU_MODEL (sit_builder_get_object (builder, "app-menu")));
  bloatpad->time = sit_application_get_menu_by_id (SIT_APPLICATION (application), "time-menu");
}

static void
bloat_pad_shutdown (GApplication *application)
{
  BloatPad *bloatpad = (BloatPad *) application;

  if (bloatpad->timeout)
    {
      g_source_remove (bloatpad->timeout);
      bloatpad->timeout = 0;
    }

  G_APPLICATION_CLASS (bloat_pad_parent_class)
    ->shutdown (application);
}

static void
bloat_pad_init (BloatPad *app)
{
}

static void
bloat_pad_class_init (BloatPadClass *class)
{
  GApplicationClass *application_class = G_APPLICATION_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  application_class->startup = bloat_pad_startup;
  application_class->shutdown = bloat_pad_shutdown;
  application_class->activate = bloat_pad_activate;
  application_class->open = bloat_pad_open;

  object_class->finalize = bloat_pad_finalize;

}

static BloatPad *
bloat_pad_new (void)
{
  BloatPad *bloat_pad;

  g_set_application_name ("Bloatpad");

  bloat_pad = g_object_new (bloat_pad_get_type (),
                            "application-id", "org.sinty.sit.bloatpad",
                            "flags", G_APPLICATION_HANDLES_OPEN,
                            "inactivity-timeout", 30000,
                            "register-session", TRUE,
                            NULL);

  return bloat_pad;
}

int
main (int argc, char **argv)
{
  BloatPad *bloat_pad;
  int status;
  const char *accels[] = { "F11", NULL };

  sit_init ();

  bloat_pad = bloat_pad_new ();

  sit_application_set_accels_for_action (SIT_APPLICATION (bloat_pad),
                                         "win.fullscreen", accels);

  status = g_application_run (G_APPLICATION (bloat_pad), argc, argv);

  g_object_unref (bloat_pad);

  return status;
}
