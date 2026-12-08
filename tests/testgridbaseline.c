#include <sit/sit.h>



int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *label1;
  SitWidget *label2;
  SitWidget *label3;
  SitWidget *label4;

  g_setenv ("SIT_DEBUG", "baselines,layout", TRUE);
  sit_init ();

  window = sit_window_new ();
  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 30);
  sit_grid_set_column_spacing (SIT_GRID (grid), 30);
  sit_window_set_child (SIT_WINDOW (window), grid);

  label1 = sit_label_new ("Some Text");
  label2 = sit_label_new ("QQQQQQQQQ");
  label3 = sit_label_new ("Some Text");
  label4 = sit_label_new ("Some Text");

  g_message ("label1: %p", label1);
  g_message ("label2: %p", label2);
  g_message ("label3: %p", label3);
  g_message ("label4: %p", label4);

  sit_widget_set_valign (label1, SIT_ALIGN_BASELINE_FILL);
  sit_widget_set_valign (label2, SIT_ALIGN_BASELINE_FILL);
  sit_widget_set_valign (label3, SIT_ALIGN_START);
  sit_widget_set_valign (label4, SIT_ALIGN_START);

  sit_widget_set_margin_top (label1, 12);
  sit_widget_set_margin_bottom (label2, 18);
  sit_widget_set_margin_top (label3, 30);


  /*
   * Since none of the widgets in the second row request baseline alignment,
   * SitGrid should not compute or apply a baseline for those widgets.
   */


  sit_grid_attach (SIT_GRID (grid), label1, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), label2, 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), label3, 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), label4, 1, 1, 1, 1);

  sit_window_present (SIT_WINDOW (window));
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);
  return 0;
}
