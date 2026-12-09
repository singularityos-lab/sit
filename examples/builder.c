#include <sit/sit.h>
#include <glib/gstdio.h>

static void
print_hello (SitWidget *widget,
             gpointer   data)
{
  g_print ("Hello World\n");
}

static void
quit_cb (SitWidget *widget, gpointer data)
{
  SitWindow *window = data;

  sit_window_close (window);
}

static void
activate (SitApplication *app,
          gpointer        user_data)
{
  /* Construct a SitBuilder instance and load our UI description */
  SitBuilder *builder = sit_builder_new ();
  sit_builder_add_from_file (builder, "builder.ui", NULL);

  /* Connect signal handlers to the constructed widgets. */
  GObject *window = sit_builder_get_object (builder, "window");
  sit_window_set_application (SIT_WINDOW (window), app);

  GObject *button = sit_builder_get_object (builder, "button1");
  g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);

  button = sit_builder_get_object (builder, "button2");
  g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);

  button = sit_builder_get_object (builder, "quit");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (quit_cb), window);

  sit_window_present (SIT_WINDOW (window));
  g_object_unref (builder);
}

int
main (int   argc,
      char *argv[])
{
#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  SitApplication *app = sit_application_new ("org.sinty.sit.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);

  int status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
}
