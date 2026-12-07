/* testtreeflow.c
 * Copyright (C) 2001 Red Hat, Inc
 * Author: Jonathan Blandford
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

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

SitTreeModel *model = NULL;
static GRand *grand = NULL;
SitTreeSelection *selection = NULL;
enum
{
  TEXT_COLUMN,
  NUM_COLUMNS
};

static const char *words[] =
{
  "Boom",
  "Borp",
  "Multiline\ntext",
  "Bingo",
  "Veni\nVedi\nVici",
  NULL
};


#define NUM_WORDS 5
#define NUM_ROWS 100


static void
initialize_model (void)
{
  int i;
  SitTreeIter iter;

  model = (SitTreeModel *) sit_list_store_new (NUM_COLUMNS, G_TYPE_STRING);
  grand = g_rand_new ();
  for (i = 0; i < NUM_ROWS; i++)
    {
      sit_list_store_append (SIT_LIST_STORE (model), &iter);
      sit_list_store_set (SIT_LIST_STORE (model), &iter,
			  TEXT_COLUMN, words[g_rand_int_range (grand, 0, NUM_WORDS)],
			  -1);
    }
}

static void
futz_row (void)
{
  int i;
  SitTreePath *path;
  SitTreeIter iter;
  SitTreeIter iter2;

  i = g_rand_int_range (grand, 0,
			sit_tree_model_iter_n_children (model, NULL));
  path = sit_tree_path_new ();
  sit_tree_path_append_index (path, i);
  sit_tree_model_get_iter (model, &iter, path);
  sit_tree_path_free (path);

  if (sit_tree_selection_iter_is_selected (selection, &iter))
    return;
  switch (g_rand_int_range (grand, 0, 3))
    {
    case 0:
      /* insert */
            sit_list_store_insert_after (SIT_LIST_STORE (model),
            				   &iter2, &iter);
            sit_list_store_set (SIT_LIST_STORE (model), &iter2,
            			  TEXT_COLUMN, words[g_rand_int_range (grand, 0, NUM_WORDS)],
            			  -1);
      break;
    case 1:
      /* delete */
      if (sit_tree_model_iter_n_children (model, NULL) == 0)
	return;
      sit_list_store_remove (SIT_LIST_STORE (model), &iter);
      break;
    case 2:
      /* modify */
      return;
      if (sit_tree_model_iter_n_children (model, NULL) == 0)
	return;
      sit_list_store_set (SIT_LIST_STORE (model), &iter,
      			  TEXT_COLUMN, words[g_rand_int_range (grand, 0, NUM_WORDS)],
      			  -1);
      break;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
futz (void)
{
  int i;

  for (i = 0; i < 15; i++)
    futz_row ();
  g_print ("Number of rows: %d\n", sit_tree_model_iter_n_children (model, NULL));
  return TRUE;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *scrolled_window;
  SitWidget *tree_view;
  SitWidget *hbox;
  SitWidget *button;
  SitTreePath *path;
  gboolean done = FALSE;

  sit_init ();

  path = sit_tree_path_new_from_string ("80");
  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Reflow test");
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (vbox), sit_label_new ("Incremental Reflow Test"));
  sit_window_set_child (SIT_WINDOW (window), vbox);
  scrolled_window = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
				  SIT_POLICY_AUTOMATIC,
				  SIT_POLICY_AUTOMATIC);
  sit_widget_set_vexpand (scrolled_window, TRUE);
  sit_box_append (SIT_BOX (vbox), scrolled_window);

  initialize_model ();
  tree_view = sit_tree_view_new_with_model (model);
  sit_tree_view_scroll_to_cell (SIT_TREE_VIEW (tree_view), path, NULL, TRUE, 0.5, 0.0);
  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view));
  sit_tree_selection_select_path (selection, path);
  sit_tree_view_set_headers_visible (SIT_TREE_VIEW (tree_view), FALSE);
  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (tree_view),
					       -1,
					       NULL,
					       sit_cell_renderer_text_new (),
					       "text", TEXT_COLUMN,
					       NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), tree_view);
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (vbox), hbox);
  button = sit_button_new_with_mnemonic ("<b>_Futz!!</b>");
  sit_box_append (SIT_BOX (hbox), button);
  sit_label_set_use_markup (SIT_LABEL (sit_button_get_child (SIT_BUTTON (button))), TRUE);
  g_signal_connect (button, "clicked", G_CALLBACK (futz), NULL);
  g_signal_connect (button, "realize", G_CALLBACK (sit_widget_grab_focus), NULL);
  sit_window_set_default_size (SIT_WINDOW (window), 300, 400);
  sit_window_present (SIT_WINDOW (window));
  g_timeout_add (1000, (GSourceFunc) futz, NULL);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  return 0;
}
