/* testscale.c - scale mark demo
 * Copyright (C) 2009 Red Hat, Inc.
 * Author: Matthias Clasen
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>


GSList *scales;
SitWidget *flipbox;
SitWidget *extra_scale;

static void
invert (SitButton *button)
{
  GSList *l;

  for (l = scales; l; l = l->next)
    {
      SitRange *range = l->data;
      sit_range_set_inverted (range, !sit_range_get_inverted (range));
    }
}

static void
flip (SitButton *button)
{
  GSList *l;

  sit_orientable_set_orientation (SIT_ORIENTABLE (flipbox), 1 - sit_orientable_get_orientation (SIT_ORIENTABLE (flipbox)));

  for (l = scales; l; l = l->next)
    {
      SitOrientable *o = l->data;
      sit_orientable_set_orientation (o, 1 - sit_orientable_get_orientation (o));
    }
}

static void
trough (SitToggleButton *button)
{
  GSList *l;
  gboolean value;

  value = sit_toggle_button_get_active (button);

  for (l = scales; l; l = l->next)
    {
      SitRange *range = l->data;
      sit_range_set_range (range, 0., value ? 100.0 : 0.);
    }
}

double marks[3] = { 0.0, 50.0, 100.0 };
double extra_marks[2] = { 20.0, 40.0 };

static void
extra (SitToggleButton *button)
{
  gboolean value;

  value = sit_toggle_button_get_active (button);

  if (value)
    {
      sit_scale_add_mark (SIT_SCALE (extra_scale), extra_marks[0], SIT_POS_TOP, NULL);
      sit_scale_add_mark (SIT_SCALE (extra_scale), extra_marks[1], SIT_POS_TOP, NULL);
    }
  else
    {
      sit_scale_clear_marks (SIT_SCALE (extra_scale));
      sit_scale_add_mark (SIT_SCALE (extra_scale), marks[0], SIT_POS_BOTTOM, NULL);
      sit_scale_add_mark (SIT_SCALE (extra_scale), marks[1], SIT_POS_BOTTOM, NULL);
      sit_scale_add_mark (SIT_SCALE (extra_scale), marks[2], SIT_POS_BOTTOM, NULL);
    }
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *frame;
  SitWidget *scale;
  const char *labels[3] = {
    "<small>Left</small>",
    "<small>Middle</small>",
    "<small>Right</small>"
  };

  double bath_marks[4] = { 0.0, 33.3, 66.6, 100.0 };
  const char *bath_labels[4] = {
    "<span color='blue' size='small'>Cold</span>",
    "<span size='small'>Baby bath</span>",
    "<span size='small'>Hot tub</span>",
    "<span color='Red' size='small'>Hot</span>"
  };

  double pos_marks[4] = { 0.0, 33.3, 66.6, 100.0 };
  const char *pos_labels[4] = { "Left", "Right", "Top", "Bottom" };
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Ranges with marks");
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  flipbox = box = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_widget_set_hexpand (flipbox, TRUE);
  sit_widget_set_vexpand (flipbox, TRUE);
  sit_box_append (SIT_BOX (box1), box);
  sit_window_set_child (SIT_WINDOW (window), box1);

  frame = sit_frame_new ("No marks");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("With fill level");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_range_set_show_fill_level (SIT_RANGE (scale), TRUE);
  sit_range_set_fill_level (SIT_RANGE (scale), 50);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Simple marks");
  extra_scale = scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), marks[0], SIT_POS_BOTTOM, NULL);
  sit_scale_add_mark (SIT_SCALE (scale), marks[1], SIT_POS_BOTTOM, NULL);
  sit_scale_add_mark (SIT_SCALE (scale), marks[2], SIT_POS_BOTTOM, NULL);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Simple marks up");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), marks[0], SIT_POS_TOP, NULL);
  sit_scale_add_mark (SIT_SCALE (scale), marks[1], SIT_POS_TOP, NULL);
  sit_scale_add_mark (SIT_SCALE (scale), marks[2], SIT_POS_TOP, NULL);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Labeled marks");
  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);

  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), marks[0], SIT_POS_BOTTOM, labels[0]);
  sit_scale_add_mark (SIT_SCALE (scale), marks[1], SIT_POS_BOTTOM, labels[1]);
  sit_scale_add_mark (SIT_SCALE (scale), marks[2], SIT_POS_BOTTOM, labels[2]);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Some labels");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), marks[0], SIT_POS_TOP, labels[0]);
  sit_scale_add_mark (SIT_SCALE (scale), marks[1], SIT_POS_TOP, NULL);
  sit_scale_add_mark (SIT_SCALE (scale), marks[2], SIT_POS_TOP, labels[2]);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Above and below");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), bath_marks[0], SIT_POS_TOP, bath_labels[0]);
  sit_scale_add_mark (SIT_SCALE (scale), bath_marks[1], SIT_POS_BOTTOM, bath_labels[1]);
  sit_scale_add_mark (SIT_SCALE (scale), bath_marks[2], SIT_POS_BOTTOM, bath_labels[2]);
  sit_scale_add_mark (SIT_SCALE (scale), bath_marks[3], SIT_POS_TOP, bath_labels[3]);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  frame = sit_frame_new ("Positions");
  scale = sit_scale_new_with_range (SIT_ORIENTATION_HORIZONTAL, 0, 100, 1);
  scales = g_slist_prepend (scales, scale);
  sit_scale_set_draw_value (SIT_SCALE (scale), FALSE);
  sit_scale_add_mark (SIT_SCALE (scale), pos_marks[0], SIT_POS_LEFT, pos_labels[0]);
  sit_scale_add_mark (SIT_SCALE (scale), pos_marks[1], SIT_POS_RIGHT, pos_labels[1]);
  sit_scale_add_mark (SIT_SCALE (scale), pos_marks[2], SIT_POS_TOP, pos_labels[2]);
  sit_scale_add_mark (SIT_SCALE (scale), pos_marks[3], SIT_POS_BOTTOM, pos_labels[3]);
  sit_frame_set_child (SIT_FRAME (frame), scale);
  sit_box_append (SIT_BOX (box), frame);

  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  sit_box_append (SIT_BOX (box1), box2);
  button = sit_button_new_with_label ("Flip");
  g_signal_connect (button, "clicked", G_CALLBACK (flip), NULL);
  sit_box_append (SIT_BOX (box2), button);

  button = sit_button_new_with_label ("Invert");
  g_signal_connect (button, "clicked", G_CALLBACK (invert), NULL);
  sit_box_append (SIT_BOX (box2), button);

  button = sit_toggle_button_new_with_label ("Trough");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);
  g_signal_connect (button, "toggled", G_CALLBACK (trough), NULL);
  sit_box_append (SIT_BOX (box2), button);
  sit_window_present (SIT_WINDOW (window));

  button = sit_toggle_button_new_with_label ("Extra");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), FALSE);
  g_signal_connect (button, "toggled", G_CALLBACK (extra), NULL);
  sit_box_append (SIT_BOX (box2), button);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}


