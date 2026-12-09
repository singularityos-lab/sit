#include <sit/sit.h>

static void
activate_cb (SitApplication *app,
             gpointer        user_data)
{
  SitWidget *window;
  SitWidget *search_bar;
  SitWidget *box;
  SitWidget *entry;
  SitWidget *menu_button;

  window = sit_application_window_new (app);
  sit_window_present (SIT_WINDOW (window));

  search_bar = sit_search_bar_new ();
  sit_widget_set_valign (search_bar, SIT_ALIGN_START);
  sit_window_set_child (SIT_WINDOW (window), search_bar);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  sit_search_bar_set_child (SIT_SEARCH_BAR (search_bar), box);

  entry = sit_search_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_box_append (SIT_BOX (box), entry);

  menu_button = sit_menu_button_new ();
  sit_box_append (SIT_BOX (box), menu_button);

  sit_search_bar_connect_entry (SIT_SEARCH_BAR (search_bar), SIT_EDITABLE (entry));
  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (search_bar), window);
}

int
main (int argc,
    char *argv[])
{
  SitApplication *app;

  app = sit_application_new ("org.sinty.sit.Example.SitSearchBar", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (activate_cb), NULL);

  return g_application_run (G_APPLICATION (app), argc, argv);
}
