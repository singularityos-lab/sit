#include <sit/sit.h>
#define SIT_COMPILATION
#include "sit/sitplacesviewprivate.h"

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
  SitWidget *view;
  gboolean done = FALSE;

  sit_init ();

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 600);

  view = sit_places_view_new ();

  sit_window_set_child (SIT_WINDOW (win), view);
  sit_window_present (SIT_WINDOW (win));

  g_signal_connect (win, "destroy", G_CALLBACK (quit_cb), &done);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
