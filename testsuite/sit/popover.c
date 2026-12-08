#include <sit/sit.h>
#include <locale.h>
#include "sit/display/siteventsprivate.h"

static gboolean
pop_up (gpointer data)
{
  sit_popover_popup (SIT_POPOVER (data));

  return G_SOURCE_REMOVE;
}

static gboolean
tickle (gpointer data)
{
  SitWidget *label;

  label = sit_widget_get_first_child (SIT_WIDGET (data));
  sit_widget_set_valign (label, SIT_ALIGN_START);

  return G_SOURCE_REMOVE;
}

static gboolean
stop (gpointer data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);

  return G_SOURCE_REMOVE;
}

static void
test_show_popover (void)
{
  SitWidget *window;
  SitWidget *button;
  SitWidget *popover;
  gboolean done;

  window = sit_window_new ();
  button = sit_menu_button_new ();
  popover = sit_popover_new ();
  sit_popover_set_child (SIT_POPOVER (popover), sit_label_new ("Nu?"));
  sit_menu_button_set_popover (SIT_MENU_BUTTON (button), popover);
  sit_window_set_child (SIT_WINDOW (window), button);

  sit_window_present (SIT_WINDOW (window));

  g_timeout_add (1000, pop_up, popover);
  g_timeout_add (2000, tickle, popover);
  done = FALSE;
  g_timeout_add (3000, stop, &done);

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/popover/show", test_show_popover);

  return g_test_run ();
}
