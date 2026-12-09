#include <sit/sit.h>

static void
activate (SitApplication* app,
          gpointer        user_data)
{
  SitWidget *window;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Window");
  sit_window_set_default_size (SIT_WINDOW (window), 200, 200);
  sit_window_present (SIT_WINDOW (window));
}

int
main (int    argc,
      char **argv)
{
  SitApplication *app;
  int status;

  app = sit_application_new ("org.sinty.sit.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
}
