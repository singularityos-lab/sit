#include <sit/sit.h>

static void
print_hello (SitWidget *widget,
             gpointer   data)
{
  g_print ("Hello World\n");
}

static void
activate (SitApplication *app,
          gpointer        user_data)
{
  SitWidget *window;
  SitWidget *button;

  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Window");
  sit_window_set_default_size (SIT_WINDOW (window), 200, 200);

  button = sit_button_new_with_label ("Hello World");
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);

  g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (sit_window_destroy), window);

  sit_window_set_child (SIT_WINDOW (window), button);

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
