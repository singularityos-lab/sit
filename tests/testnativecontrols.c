#include <sit/sit.h>

static void
spawn_side_window (SitWidget *button)
{
  SitWidget *window, *headerbar, *checkbox;

  window = sit_application_window_new (SIT_APPLICATION (g_application_get_default ()));
  sit_window_set_title (SIT_WINDOW (window), "Side window");

  headerbar = sit_header_bar_new ();
  sit_header_bar_set_use_native_controls (SIT_HEADER_BAR (headerbar), TRUE);
  sit_window_set_titlebar (SIT_WINDOW (window), headerbar);

  checkbox = sit_check_button_new_with_label ("Click me to do things");
  sit_window_set_child (SIT_WINDOW (window), checkbox);

  sit_window_present (SIT_WINDOW (window));
}

static void
activated (SitApplication *app)
{
  SitWidget *window, *headerbar, *button;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Top window");
  sit_window_set_default_size (SIT_WINDOW (window), 480, 480);

  headerbar = sit_header_bar_new ();
  sit_header_bar_set_use_native_controls (SIT_HEADER_BAR (headerbar), TRUE);
  sit_window_set_titlebar (SIT_WINDOW (window), headerbar);

  button = sit_button_new_with_label ("Spawn another window");
  sit_window_set_child (SIT_WINDOW (window), button);
  g_signal_connect (button, "clicked", G_CALLBACK (spawn_side_window), NULL);

  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char **argv)
{
  SitApplication *app;
  int status;

  app = sit_application_new ("com.example.App", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (activated), NULL);

  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return status;
}

