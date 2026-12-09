/* simple.c
 * Copyright (C) 2017  Red Hat, Inc
 * Author: Benjamin Otte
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

static SitWidget *_margin;
static SitWidget *_align;
static SitWidget *_xalign;
static SitWidget *_yalign;

static void
highlight_at_mark (SitTextBuffer *buffer,
                   SitTextMark   *mark,
                   gboolean       on)
{
  SitTextIter iter, iter2;

  sit_text_buffer_get_iter_at_mark (buffer, &iter, mark);
  iter2 = iter;
  sit_text_iter_forward_line (&iter2);

  if (on)
    sit_text_buffer_apply_tag_by_name (buffer, "hihi", &iter, &iter2);
  else
    sit_text_buffer_remove_tag_by_name (buffer, "hihi", &iter, &iter2);
}

static void
go_forward_or_back (SitButton   *button,
                    SitTextView *tv,
                    gboolean     forward)
{
  SitTextBuffer *buffer;
  SitTextMark *mark;
  SitTextIter iter;
  gboolean found;

  buffer = sit_text_view_get_buffer (tv);
  mark = sit_text_buffer_get_mark (buffer, "mimi");
  highlight_at_mark (buffer, mark, FALSE);

  sit_text_buffer_get_iter_at_mark (buffer, &iter, mark);
  if (forward)
    found = sit_text_iter_forward_search (&iter, "\n-----", 0, &iter, NULL, NULL);
  else
    found = sit_text_iter_backward_search (&iter, "\n-----", 0, &iter, NULL, NULL);
  if (found)
    {
      double margin;
      gboolean use_align;
      double xalign, yalign;

      sit_text_iter_forward_char (&iter);
      sit_text_buffer_move_mark (buffer, mark, &iter);
      highlight_at_mark (buffer, mark, TRUE);

      margin = sit_spin_button_get_value (SIT_SPIN_BUTTON (_margin));
      use_align = sit_check_button_get_active (SIT_CHECK_BUTTON (_align));
      xalign = sit_spin_button_get_value (SIT_SPIN_BUTTON (_xalign));
      yalign = sit_spin_button_get_value (SIT_SPIN_BUTTON (_yalign));

      sit_text_view_scroll_to_mark (tv, mark, margin, use_align, xalign, yalign);
    }
  else
    {
      if (forward)
        sit_text_buffer_get_end_iter (buffer, &iter);
      else
        sit_text_buffer_get_start_iter (buffer, &iter);

      sit_text_buffer_move_mark (buffer, mark, &iter);

      sit_widget_error_bell (SIT_WIDGET (button));
    }
}

static void
go_forward (SitButton   *button,
            SitTextView *tv)
{
  go_forward_or_back (button, tv, TRUE);
}

static void
go_back (SitButton   *button,
         SitTextView *tv)
{
  go_forward_or_back (button, tv, FALSE);
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *box;
  SitWidget *sw, *tv;
  SitWidget *button, *box2;
  SitTextBuffer *buffer;
  SitTextIter iter;
  SitTextTag *tag;
  SitRGBA bg;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 400, 600);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);

  tv = sit_text_view_new ();
  sit_text_view_set_left_margin (SIT_TEXT_VIEW (tv), 10);
  sit_text_view_set_right_margin (SIT_TEXT_VIEW (tv), 10);
  sit_text_view_set_top_margin (SIT_TEXT_VIEW (tv), 10);
  sit_text_view_set_bottom_margin (SIT_TEXT_VIEW (tv), 10);

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (tv));

  if (argc > 1)
    {
      char *contents;
      gsize size;

      if (g_file_get_contents (argv[1], &contents, &size, NULL))
        sit_text_buffer_set_text (buffer, contents, size);
    }

  sit_text_buffer_get_start_iter (buffer, &iter);
  sit_text_buffer_create_mark (buffer, "mimi", &iter, TRUE);

  tag = sit_text_tag_new ("hihi");
  bg.red = 0;
  bg.green = 0;
  bg.blue = 1;
  bg.alpha = 0.3;
  g_object_set (tag, "background-rgba", &bg, NULL);
  sit_text_tag_table_add (sit_text_buffer_get_tag_table (buffer), tag);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  sit_widget_set_hexpand (sw, TRUE);
  sit_widget_set_vexpand (sw, TRUE);
  sit_box_append (SIT_BOX (box), sw);

  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), box2);

  button = sit_button_new_with_label ("Forward");
  g_signal_connect (button, "clicked", G_CALLBACK (go_forward), tv);
  sit_box_append (SIT_BOX (box2), button);

  button = sit_button_new_with_label ("Back");
  g_signal_connect (button, "clicked", G_CALLBACK (go_back), tv);
  sit_box_append (SIT_BOX (box2), button);

  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), box2);
  sit_box_append (SIT_BOX (box2), sit_label_new ("Margin:"));
  _margin = sit_spin_button_new_with_range (0, 0.5, 0.1);
  sit_box_append (SIT_BOX (box2), _margin);

  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), box2);
  sit_box_append (SIT_BOX (box2), sit_label_new ("Align:"));
  _align = sit_check_button_new ();
  sit_box_append (SIT_BOX (box2), _align);
  _xalign = sit_spin_button_new_with_range (0, 1, 0.1);
  sit_box_append (SIT_BOX (box2), _xalign);
  _yalign = sit_spin_button_new_with_range (0, 1, 0.1);
  sit_box_append (SIT_BOX (box2), _yalign);

  sit_window_set_child (SIT_WINDOW (window), box);

  sit_window_present (SIT_WINDOW (window));

  while (1)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
