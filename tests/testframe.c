/* testframe.c
 * Copyright (C) 2007  Xan López <xan@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>
#include <math.h>

/* Function to normalize rounding errors in FP arithmetic to
   our desired limits */

#define EPSILON 1e-10

static double
double_normalize (double n)
{
  if (fabs (1.0 - n) < EPSILON)
    n = 1.0;
  else if (n < EPSILON)
    n = 0.0;

  return n;
}

static void
spin_xalign_cb (SitSpinButton *spin, SitFrame *frame)
{
  double xalign;

  xalign = double_normalize (sit_spin_button_get_value (spin));
  sit_frame_set_label_align (frame, xalign);
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int main (int argc, char **argv)
{
  SitWidget *window, *widget;
  SitBox *vbox;
  SitFrame *frame;
  SitGrid *grid;
  float xalign;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  vbox = SIT_BOX (sit_box_new (SIT_ORIENTATION_VERTICAL, 5));
  sit_widget_set_margin_start (SIT_WIDGET (vbox), 12);
  sit_widget_set_margin_end (SIT_WIDGET (vbox), 12);
  sit_widget_set_margin_top (SIT_WIDGET (vbox), 12);
  sit_widget_set_margin_bottom (SIT_WIDGET (vbox), 12);
  sit_window_set_child (SIT_WINDOW (window), SIT_WIDGET (vbox));

  frame = SIT_FRAME (sit_frame_new ("Test SitFrame"));
  sit_widget_set_vexpand (SIT_WIDGET (frame), TRUE);
  sit_box_append (SIT_BOX (vbox), SIT_WIDGET (frame));

  widget = sit_button_new_with_label ("Hello!");
  sit_frame_set_child (SIT_FRAME (frame), widget);

  grid = SIT_GRID (sit_grid_new ());
  sit_grid_set_row_spacing (grid, 12);
  sit_grid_set_column_spacing (grid, 6);
  sit_box_append (SIT_BOX (vbox), SIT_WIDGET (grid));

  xalign = sit_frame_get_label_align (frame);

  /* Spin to control :label-xalign */
  widget = sit_label_new ("label xalign:");
  sit_grid_attach (grid, widget, 0, 0, 1, 1);

  widget = sit_spin_button_new_with_range (0.0, 1.0, 0.1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), xalign);
  g_signal_connect (widget, "value-changed", G_CALLBACK (spin_xalign_cb), frame);
  sit_grid_attach (grid, widget, 1, 0, 1, 1);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
