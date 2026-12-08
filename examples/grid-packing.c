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
  SitWidget *grid;
  SitWidget *button;

  /* create a new window, and set its title */
  window = sit_application_window_new (app);
  sit_window_set_title (SIT_WINDOW (window), "Window");

  /* Here we construct the container that is going pack our buttons */
  grid = sit_grid_new ();

  /* Pack the container in the window */
  sit_window_set_child (SIT_WINDOW (window), grid);

  button = sit_button_new_with_label ("Button 1");
  g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);

  /* Place the first button in the grid cell (0, 0), and make it fill
   * just 1 cell horizontally and vertically (ie no spanning)
   */
  sit_grid_attach (SIT_GRID (grid), button, 0, 0, 1, 1);

  button = sit_button_new_with_label ("Button 2");
  g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);

  /* Place the second button in the grid cell (1, 0), and make it fill
   * just 1 cell horizontally and vertically (ie no spanning)
   */
  sit_grid_attach (SIT_GRID (grid), button, 1, 0, 1, 1);

  button = sit_button_new_with_label ("Quit");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (sit_window_destroy), window);

  /* Place the Quit button in the grid cell (0, 1), and make it
   * span 2 columns.
   */
  sit_grid_attach (SIT_GRID (grid), button, 0, 1, 2, 1);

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
