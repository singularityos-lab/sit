#include <sit/sit.h>

int main (int argc, char *argv[])
{
  SitWidget *window, *sw, *viewport, *grid;
  SitWidget *entry;
  int i, j;
  char *text;

  sit_init ();

  window = sit_window_new ();
  sw = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sw);
  viewport = sit_viewport_new (sit_scrolled_window_get_hadjustment (SIT_SCROLLED_WINDOW (sw)),
                               sit_scrolled_window_get_vadjustment (SIT_SCROLLED_WINDOW (sw)));
  sit_viewport_set_scroll_to_focus (SIT_VIEWPORT (viewport), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), viewport);
  grid = sit_grid_new ();
  sit_widget_set_margin_start (grid, 20);
  sit_widget_set_margin_end (grid, 20);
  sit_widget_set_margin_top (grid, 20);
  sit_widget_set_margin_bottom (grid, 20);
  sit_viewport_set_child (SIT_VIEWPORT (viewport), grid);

  for (i = 0; i < 20; i++)
    for (j = 0; j < 20; j++)
      {
        entry = sit_entry_new ();
        text = g_strdup_printf ("(%d, %d)", i, j);
        sit_editable_set_text (SIT_EDITABLE (entry), text);
        g_free (text);
        sit_editable_set_width_chars (SIT_EDITABLE (entry), 6);
        sit_grid_attach (SIT_GRID (grid), entry, i, j, 1, 1);
      }
 
  sit_window_present (SIT_WINDOW (window));

  while (1)
    g_main_context_iteration (NULL, FALSE);

  return 0;
}
