#include <sit/sit.h>

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
report_suspended_state (SitWindow *window)
{
  g_print ("Window is %s\n",
           sit_window_is_suspended (window) ? "suspended" : "active");
}

static void
suspended_changed_cb (SitWindow *window)
{
  report_suspended_state (window);
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 200, 200);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  g_signal_connect (window, "notify::suspended",
                    G_CALLBACK (suspended_changed_cb), &done);
  sit_window_present (SIT_WINDOW (window));
  report_suspended_state (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return EXIT_SUCCESS;
}
