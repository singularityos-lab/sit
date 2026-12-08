/* testcombochange.c
 * Copyright (C) 2004  Red Hat, Inc.
 * Author: Owen Taylor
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

#include "config.h"
#include <sit/sit.h>
#include <stdarg.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

SitWidget *text_view;
SitListStore *model;
GArray *contents;

static char next_value = 'A';

G_GNUC_PRINTF (1, 2) static void
combochange_log (const char *fmt,
                 ...)
{
  SitTextBuffer *buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (text_view));
  SitTextIter iter;
  va_list vap;
  char *msg;
  GString *order_string;
  SitTextMark *tmp_mark;
  int i;

  va_start (vap, fmt);
  
  msg = g_strdup_vprintf (fmt, vap);

  sit_text_buffer_get_end_iter (buffer, &iter);
  sit_text_buffer_insert (buffer, &iter, msg, -1);

  order_string = g_string_new ("\n  ");
  for (i = 0; i < contents->len; i++)
    {
      if (i)
	g_string_append_c (order_string, ' ');
      g_string_append_c (order_string, g_array_index (contents, char, i));
    }
  g_string_append_c (order_string, '\n');
  sit_text_buffer_insert (buffer, &iter, order_string->str, -1);
  g_string_free (order_string, TRUE);

  tmp_mark = sit_text_buffer_create_mark (buffer, NULL, &iter, FALSE);
  sit_text_view_scroll_mark_onscreen (SIT_TEXT_VIEW (text_view), tmp_mark);
  sit_text_buffer_delete_mark (buffer, tmp_mark);

  g_free (msg);
}

static void
on_insert (void)
{
  SitTreeIter iter;
  
  int insert_pos;
  char new_value[2];

  new_value[0] = next_value++;
  new_value[1] = '\0';

  if (next_value > 'Z')
    next_value = 'A';
  
  if (contents->len)
    insert_pos = g_random_int_range (0, contents->len + 1);
  else
    insert_pos = 0;
  
  sit_list_store_insert (model, &iter, insert_pos);
  sit_list_store_set (model, &iter, 0, new_value, -1);

  g_array_insert_val (contents, insert_pos, new_value);

  combochange_log ("Inserted '%c' at position %d", new_value[0], insert_pos);
}

static void
on_delete (void)
{
  SitTreeIter iter;
  
  int delete_pos;
  char old_val;

  if (!contents->len)
    return;
  
  delete_pos = g_random_int_range (0, contents->len);
  sit_tree_model_iter_nth_child (SIT_TREE_MODEL (model), &iter, NULL, delete_pos);
  
  sit_list_store_remove (model, &iter);

  old_val = g_array_index (contents, char, delete_pos);
  g_array_remove_index (contents, delete_pos);
  combochange_log ("Deleted '%c' from position %d", old_val, delete_pos);
}

static void
on_reorder (void)
{
  GArray *new_contents;
  int *shuffle_array;
  int i;

  shuffle_array = g_new (int, contents->len);
  
  for (i = 0; i < contents->len; i++)
    shuffle_array[i] = i;

  for (i = 0; i + 1 < contents->len; i++)
    {
      int pos = g_random_int_range (i, contents->len);
      int tmp;

      tmp = shuffle_array[i];
      shuffle_array[i] = shuffle_array[pos];
      shuffle_array[pos] = tmp;
    }

  sit_list_store_reorder (model, shuffle_array);

  new_contents = g_array_new (FALSE, FALSE, sizeof (char));
  for (i = 0; i < contents->len; i++)
    g_array_append_val (new_contents,
			g_array_index (contents, char, shuffle_array[i]));
  g_array_free (contents, TRUE);
  contents = new_contents;

  combochange_log ("Reordered array");
    
  g_free (shuffle_array);
}

static int n_animations = 0;
static int timer = 0;

static int
animation_timer (gpointer data)
{
  switch (g_random_int_range (0, 3)) 
    {
    case 0: 
      on_insert ();
      break;
    case 1:
      on_delete ();
      break;
    case 2:
      on_reorder ();
      break;
    default:
      g_assert_not_reached ();
    }

  n_animations--;
  return n_animations > 0;
}

static void
on_animate (void)
{
  n_animations += 20;
 
  timer = g_timeout_add (1000, (GSourceFunc) animation_timer, NULL);
}

int
main (int argc, char **argv)
{
  SitWidget *content_area;
  SitWidget *window;
  SitWidget *scrolled_window;
  SitWidget *hbox;
  SitWidget *button_vbox;
  SitWidget *combo_vbox;
  SitWidget *button;
  SitWidget *combo;
  SitCellRenderer *cell_renderer;

  sit_init ();

  model = sit_list_store_new (1, G_TYPE_STRING);
  contents = g_array_new (FALSE, FALSE, sizeof (char));

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "ComboBox Change");

  content_area = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_window_set_child (SIT_WINDOW (window), content_area);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  sit_box_append (SIT_BOX (content_area), hbox);

  combo_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (hbox), combo_vbox);

  combo = sit_combo_box_new_with_model (SIT_TREE_MODEL (model));
  cell_renderer = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combo), cell_renderer, TRUE);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combo), cell_renderer,
                                  "text", 0, NULL);
  sit_widget_set_margin_start (combo, 12);
  sit_box_append (SIT_BOX (combo_vbox), combo);

  scrolled_window = sit_scrolled_window_new ();
  sit_widget_set_hexpand (scrolled_window, TRUE);
  sit_box_append (SIT_BOX (hbox), scrolled_window);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
                                  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

  text_view = sit_text_view_new ();
  sit_text_view_set_editable (SIT_TEXT_VIEW (text_view), FALSE);
  sit_text_view_set_cursor_visible (SIT_TEXT_VIEW (text_view), FALSE);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), text_view);

  button_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (hbox), button_vbox);

  sit_window_set_default_size (SIT_WINDOW (window), 500, 300);

  button = sit_button_new_with_label ("Insert");
  sit_box_append (SIT_BOX (button_vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (on_insert), NULL);

  button = sit_button_new_with_label ("Delete");
  sit_box_append (SIT_BOX (button_vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (on_delete), NULL);

  button = sit_button_new_with_label ("Reorder");
  sit_box_append (SIT_BOX (button_vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (on_reorder), NULL);

  button = sit_button_new_with_label ("Animate");
  sit_box_append (SIT_BOX (button_vbox), button);
  g_signal_connect (button, "clicked", G_CALLBACK (on_animate), NULL);

  SitWidget *close_button = sit_button_new_with_mnemonic ("_Close");
  sit_widget_set_hexpand (close_button, TRUE);
  sit_box_append (SIT_BOX (content_area), close_button);

  sit_window_present (SIT_WINDOW (window));

  GMainLoop *loop = g_main_loop_new (NULL, FALSE);

  g_signal_connect_swapped (close_button, "clicked",
                            G_CALLBACK (sit_window_destroy),
                            window);
  g_signal_connect_swapped (window, "destroy",
                            G_CALLBACK (g_main_loop_quit),
                            loop);

  g_main_loop_run (loop);

  g_main_loop_unref (loop);

  return 0;
}
