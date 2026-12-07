#include <stdlib.h>
#include <sit/sit.h>

#include "gtkgears.h"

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
  SitWidget *window, *fixed, *gears, *spinner;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Test GL/gtk inter-blending");
  sit_window_set_default_size (SIT_WINDOW (window), 250, 250);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  fixed = sit_fixed_new ();
  sit_window_set_child (SIT_WINDOW (window), fixed);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 90, 80);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 100, 80);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 110, 80);


  gears = sit_gears_new ();
  sit_widget_set_size_request (gears, 70, 50);
  sit_fixed_put (SIT_FIXED (fixed), gears, 60, 100);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 90, 110);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 100, 110);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 110, 110);


  gears = sit_gears_new ();
  sit_widget_set_size_request (gears, 70, 50);
  sit_fixed_put (SIT_FIXED (fixed), gears, 60, 130);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 90, 150);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 100, 150);

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));
  sit_widget_set_size_request (spinner, 50, 50);
  sit_fixed_put (SIT_FIXED (fixed), spinner, 110, 150);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return EXIT_SUCCESS;
}
