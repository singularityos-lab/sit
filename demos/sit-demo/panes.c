/* Paned Widgets
 *
 * The SitPaned Widget divides its content area into two panes
 * with a divider in between that the user can adjust. A separate
 * child is placed into each pane. SitPaned widgets can be split
 * horizontally or vertically. This test contains both a horizontal
 * and a vertical SitPaned widget.
 *
 * There are a number of options that can be set for each pane.
 * You can use the Inspector to adjust the options for each side
 * of each widget.
 */

#include <sit/sit.h>

SitWidget *
do_panes (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *frame;
  SitWidget *hpaned;
  SitWidget *vpaned;
  SitWidget *label;
  SitWidget *vbox;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Paned Widgets");
      sit_window_set_default_size (SIT_WINDOW (window), 330, 250);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_widget_set_margin_start (vbox, 8);
      sit_widget_set_margin_end (vbox, 8);
      sit_widget_set_margin_top (vbox, 8);
      sit_widget_set_margin_bottom (vbox, 8);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      frame = sit_frame_new (NULL);
      sit_box_append (SIT_BOX (vbox), frame);

      vpaned = sit_paned_new (SIT_ORIENTATION_VERTICAL);
      sit_frame_set_child (SIT_FRAME (frame), vpaned);

      hpaned = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
      sit_paned_set_start_child (SIT_PANED (vpaned), hpaned);
      sit_paned_set_shrink_start_child (SIT_PANED (vpaned), FALSE);

      label = sit_label_new ("Hi there");
      sit_widget_set_margin_start (label, 4);
      sit_widget_set_margin_end (label, 4);
      sit_widget_set_margin_top (label, 4);
      sit_widget_set_margin_bottom (label, 4);
      sit_widget_set_hexpand (label, TRUE);
      sit_widget_set_vexpand (label, TRUE);
      sit_paned_set_start_child (SIT_PANED (hpaned), label);
      sit_paned_set_shrink_start_child (SIT_PANED (hpaned), FALSE);

      label = sit_label_new ("Hello");
      sit_widget_set_margin_start (label, 4);
      sit_widget_set_margin_end (label, 4);
      sit_widget_set_margin_top (label, 4);
      sit_widget_set_margin_bottom (label, 4);
      sit_widget_set_hexpand (label, TRUE);
      sit_widget_set_vexpand (label, TRUE);
      sit_paned_set_end_child (SIT_PANED (hpaned), label);
      sit_paned_set_shrink_end_child (SIT_PANED (hpaned), FALSE);

      label = sit_label_new ("Goodbye");
      sit_widget_set_margin_start (label, 4);
      sit_widget_set_margin_end (label, 4);
      sit_widget_set_margin_top (label, 4);
      sit_widget_set_margin_bottom (label, 4);
      sit_widget_set_hexpand (label, TRUE);
      sit_widget_set_vexpand (label, TRUE);
      sit_paned_set_end_child (SIT_PANED (vpaned), label);
      sit_paned_set_shrink_end_child (SIT_PANED (vpaned), FALSE);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
