#include <sit/sit.h>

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
  SitWidget *window;
  SitWidget *box;
  SitWidget *child;
  gboolean done = FALSE;

  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  window = sit_window_new ();
  box = sit_center_box_new ();
  sit_window_set_child (SIT_WINDOW (window), box);

  child = sit_label_new ("Start Start Start Start Start");
  sit_label_set_ellipsize (SIT_LABEL (child), PANGO_ELLIPSIZE_END);
  sit_center_box_set_start_widget (SIT_CENTER_BOX (box), child);

  child = sit_label_new ("Center");
  sit_label_set_ellipsize (SIT_LABEL (child), PANGO_ELLIPSIZE_END);
  sit_center_box_set_center_widget (SIT_CENTER_BOX (box), child);

  child = sit_label_new ("End");
  sit_label_set_ellipsize (SIT_LABEL (child), PANGO_ELLIPSIZE_END);
  sit_center_box_set_end_widget (SIT_CENTER_BOX (box), child);

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
