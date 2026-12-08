
#include <sit/sit.h>

static const char *names[] = {
  "none",
  "default",
  "help",
  "pointer",
  "context-menu",
  "progress",
  "wait",
  "cell",
  "crosshair",
  "text",
  "vertical-text",
  "alias",
  "copy",
  "move",
  "dnd-ask",
  "no-drop",
  "not-allowed",
  "grab",
  "grabbing",
  "n-resize",
  "e-resize",
  "s-resize",
  "w-resize",
  "ne-resize",
  "nw-resize",
  "sw-resize",
  "se-resize",
  "col-resize",
  "row-resize",
  "ew-resize",
  "ns-resize",
  "nesw-resize",
  "nwse-resize",
  "all-resize",
  "all-scroll",
  "zoom-in",
  "zoom-out"
};

static int count = 0;

static gboolean
change_cursor (gpointer data)
{
  SitWidget *window = data;
  SitWidget *label;
  char buffer[128];

  sit_widget_set_cursor_from_name (window, names[count % G_N_ELEMENTS (names)]);
  count++;

  label = sit_window_get_child (SIT_WINDOW (window));
  g_snprintf (buffer, sizeof (buffer), "%d", count);
  sit_label_set_label (SIT_LABEL (label), buffer);

  return G_SOURCE_CONTINUE;
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *label;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_resizable (SIT_WINDOW (window), TRUE);
  sit_window_set_default_size (SIT_WINDOW (window), 600, 400);

  label = sit_label_new ("");
  sit_window_set_child (SIT_WINDOW (window), label);

  g_timeout_add (4, change_cursor, window);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
