#include <sit/sit.h>

static gboolean
main_loop_quit_cb (gpointer data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);

  return FALSE;
}

static void
show_and_wait (SitWidget *widget)
{
  gboolean done = FALSE;

  g_timeout_add (500, main_loop_quit_cb, &done);
  sit_widget_set_visible (widget, TRUE);
  while (!done)
    g_main_context_iteration (NULL, FALSE);
}

/* this was triggering a crash in sit_flow_box_measure(),
 * see #2702
 */
static void
test_measure_crash (void)
{
  SitWidget *window, *box, *child;

  window = sit_window_new ();
  box = sit_flow_box_new ();
  sit_widget_set_valign (SIT_WIDGET (box), SIT_ALIGN_START);
  child = g_object_new (SIT_TYPE_FLOW_BOX_CHILD,
                        "css-name", "nopadding",
                        NULL);
  sit_flow_box_insert (SIT_FLOW_BOX (box), child, -1);
  sit_orientable_set_orientation (SIT_ORIENTABLE (box), SIT_ORIENTATION_VERTICAL);
  sit_flow_box_set_row_spacing (SIT_FLOW_BOX (box), 0);

  sit_window_set_child (SIT_WINDOW (window), box);

  show_and_wait (window);

  sit_window_destroy (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/flowbox/measure-crash", test_measure_crash);

  return g_test_run ();
}
