/* treestoretest.c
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
#include <stdlib.h>
#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

SitTreeStore *base_model;
static int node_count = 0;

static void
selection_changed (SitTreeSelection *selection,
		   SitWidget        *button)
{
  if (sit_tree_selection_get_selected (selection, NULL, NULL))
    sit_widget_set_sensitive (button, TRUE);
  else
    sit_widget_set_sensitive (button, FALSE);
}

static void
node_set (SitTreeIter *iter)
{
  int n;
  char *str;

  str = g_strdup_printf ("Row (<span color=\"red\">%d</span>)", node_count++);
  sit_tree_store_set (base_model, iter, 0, str, -1);
  g_free (str);

  n = g_random_int_range (10000,99999);
  if (n < 0)
    n *= -1;
  str = g_strdup_printf ("%d", n);

  sit_tree_store_set (base_model, iter, 1, str, -1);
  g_free (str);
}

static void
iter_remove (SitWidget *button, SitTreeView *tree_view)
{
  SitTreeIter selected;
  SitTreeModel *model;

  model = sit_tree_view_get_model (tree_view);

  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (tree_view),
				       NULL,
				       &selected))
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_remove (SIT_TREE_STORE (model), &selected);
	}
    }
}

static void
iter_insert (SitWidget *button, SitTreeView *tree_view)
{
  SitWidget *entry;
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);

  entry = g_object_get_data (G_OBJECT (button), "user_data");
  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL,
				       &selected))
    {
      sit_tree_store_insert (SIT_TREE_STORE (model),
			     &iter,
			     &selected,
			     atoi (sit_editable_get_text (SIT_EDITABLE (entry))));
    }
  else
    {
      sit_tree_store_insert (SIT_TREE_STORE (model),
			     &iter,
			     NULL,
			     atoi (sit_editable_get_text (SIT_EDITABLE (entry))));
    }

  node_set (&iter);
}

static void
iter_change (SitWidget *button, SitTreeView *tree_view)
{
  SitWidget *entry;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);

  entry = g_object_get_data (G_OBJECT (button), "user_data");
  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL, &selected))
    {
      sit_tree_store_set (SIT_TREE_STORE (model),
			  &selected,
			  1,
			  sit_editable_get_text (SIT_EDITABLE (entry)),
			  -1);
    }
}

static void
iter_insert_with_values (SitWidget *button, SitTreeView *tree_view)
{
  SitWidget *entry;
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);
  char *str1, *str2;

  entry = g_object_get_data (G_OBJECT (button), "user_data");
  str1 = g_strdup_printf ("Row (<span color=\"red\">%d</span>)", node_count++);
  str2 = g_strdup_printf ("%d", atoi (sit_editable_get_text (SIT_EDITABLE (entry))));

  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL,
				       &selected))
    {
      sit_tree_store_insert_with_values (SIT_TREE_STORE (model),
					 &iter,
					 &selected,
					 -1,
					 0, str1,
					 1, str2,
					 -1);
    }
  else
    {
      sit_tree_store_insert_with_values (SIT_TREE_STORE (model),
					 &iter,
					 NULL,
					 -1,
					 0, str1,
					 1, str2,
					 -1);
    }

  g_free (str1);
  g_free (str2);
}

static void
iter_insert_before  (SitWidget *button, SitTreeView *tree_view)
{
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);

  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL,
				       &selected))
    {
      sit_tree_store_insert_before (SIT_TREE_STORE (model),
				    &iter,
				    NULL,
				    &selected);
    }
  else
    {
      sit_tree_store_insert_before (SIT_TREE_STORE (model),
				    &iter,
				    NULL,
				    NULL);
    }

  node_set (&iter);
}

static void
iter_insert_after (SitWidget *button, SitTreeView *tree_view)
{
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);

  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL,
				       &selected))
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_insert_after (SIT_TREE_STORE (model),
				       &iter,
				       NULL,
				       &selected);
	  node_set (&iter);
	}
    }
  else
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_insert_after (SIT_TREE_STORE (model),
				       &iter,
				       NULL,
				       NULL);
	  node_set (&iter);
	}
    }
}

static void
iter_prepend (SitWidget *button, SitTreeView *tree_view)
{
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);
  SitTreeSelection *selection = sit_tree_view_get_selection (tree_view);

  if (sit_tree_selection_get_selected (selection, NULL, &selected))
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_prepend (SIT_TREE_STORE (model),
				  &iter,
				  &selected);
	  node_set (&iter);
	}
    }
  else
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_prepend (SIT_TREE_STORE (model),
				  &iter,
				  NULL);
	  node_set (&iter);
	}
    }
}

static void
iter_append (SitWidget *button, SitTreeView *tree_view)
{
  SitTreeIter iter;
  SitTreeIter selected;
  SitTreeModel *model = sit_tree_view_get_model (tree_view);

  if (sit_tree_selection_get_selected (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)),
				       NULL,
				       &selected))
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_append (SIT_TREE_STORE (model), &iter, &selected);
	  node_set (&iter);
	}
    }
  else
    {
      if (SIT_IS_TREE_STORE (model))
	{
	  sit_tree_store_append (SIT_TREE_STORE (model), &iter, NULL);
	  node_set (&iter);
	}
    }
}

static gboolean done = FALSE;

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *is_done = user_data;

  *is_done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
make_window (int view_type)
{
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *hbox, *entry;
  SitWidget *button;
  SitWidget *scrolled_window;
  SitWidget *tree_view;
  SitTreeViewColumn *column;
  SitCellRenderer *cell;
  GObject *selection;

  /* Make the Widgets/Objects */
  window = sit_window_new ();
  switch (view_type)
    {
    case 0:
      sit_window_set_title (SIT_WINDOW (window), "Unsorted list");
      break;
    case 1:
      sit_window_set_title (SIT_WINDOW (window), "Sorted list");
      break;
    default:
      g_assert_not_reached ();
    }

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_window_set_default_size (SIT_WINDOW (window), 300, 350);
  scrolled_window = sit_scrolled_window_new ();
  switch (view_type)
    {
    case 0:
      tree_view = sit_tree_view_new_with_model (SIT_TREE_MODEL (base_model));
      break;
    case 1:
      {
	SitTreeModel *sort_model;
	
	sort_model = sit_tree_model_sort_new_with_model (SIT_TREE_MODEL (base_model));
	tree_view = sit_tree_view_new_with_model (SIT_TREE_MODEL (sort_model));
      }
      break;
    default:
      g_assert_not_reached ();
      tree_view = NULL; /* Quiet compiler */
      break;
    }

  selection = G_OBJECT (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)));
  sit_tree_selection_set_mode (SIT_TREE_SELECTION (selection), SIT_SELECTION_SINGLE);

  /* Put them together */
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), tree_view);
  sit_widget_set_vexpand (scrolled_window, TRUE);
  sit_box_append (SIT_BOX (vbox), scrolled_window);
  sit_window_set_child (SIT_WINDOW (window), vbox);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
				  SIT_POLICY_AUTOMATIC,
				  SIT_POLICY_AUTOMATIC);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  /* buttons */
  button = sit_button_new_with_label ("sit_tree_store_remove");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (selection, "changed",
                    G_CALLBACK (selection_changed),
                    button);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_remove),
                    tree_view);
  sit_widget_set_sensitive (button, FALSE);

  button = sit_button_new_with_label ("sit_tree_store_insert");
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
  entry = sit_entry_new ();
  sit_box_append (SIT_BOX (vbox), hbox);
  sit_box_append (SIT_BOX (hbox), button);
  sit_box_append (SIT_BOX (hbox), entry);
  g_object_set_data (G_OBJECT (button), "user_data", entry);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_insert),
                    tree_view);

  button = sit_button_new_with_label ("sit_tree_store_set");
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
  entry = sit_entry_new ();
  sit_box_append (SIT_BOX (vbox), hbox);
  sit_box_append (SIT_BOX (hbox), button);
  sit_box_append (SIT_BOX (hbox), entry);
  g_object_set_data (G_OBJECT (button), "user_data", entry);
  g_signal_connect (button, "clicked",
		    G_CALLBACK (iter_change),
		    tree_view);

  button = sit_button_new_with_label ("sit_tree_store_insert_with_values");
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
  entry = sit_entry_new ();
  sit_box_append (SIT_BOX (vbox), hbox);
  sit_box_append (SIT_BOX (hbox), button);
  sit_box_append (SIT_BOX (hbox), entry);
  g_object_set_data (G_OBJECT (button), "user_data", entry);
  g_signal_connect (button, "clicked",
		    G_CALLBACK (iter_insert_with_values),
		    tree_view);

  button = sit_button_new_with_label ("sit_tree_store_insert_before");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_insert_before),
                    tree_view);
  g_signal_connect (selection, "changed",
                    G_CALLBACK (selection_changed),
                    button);
  sit_widget_set_sensitive (button, FALSE);

  button = sit_button_new_with_label ("sit_tree_store_insert_after");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_insert_after),
                    tree_view);
  g_signal_connect (selection, "changed",
                    G_CALLBACK (selection_changed),
                    button);
  sit_widget_set_sensitive (button, FALSE);

  button = sit_button_new_with_label ("sit_tree_store_prepend");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_prepend),
                    tree_view);

  button = sit_button_new_with_label ("sit_tree_store_append");
  sit_box_append (SIT_BOX (vbox), button);
  g_signal_connect (button, "clicked",
                    G_CALLBACK (iter_append),
                    tree_view);

  /* The selected column */
  cell = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Node ID", cell, "markup", 0, NULL);
  sit_tree_view_column_set_sort_column_id (column, 0);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  cell = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Random Number", cell, "text", 1, NULL);
  sit_tree_view_column_set_sort_column_id (column, 1);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  /* A few to start */
  if (view_type == 0)
    {
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
      iter_append (NULL, SIT_TREE_VIEW (tree_view));
    }
  /* Show it all */
  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char *argv[])
{
  sit_init ();

  base_model = sit_tree_store_new (2, G_TYPE_STRING, G_TYPE_STRING);

  /* FIXME: reverse this */
  make_window (0);
  make_window (1);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}

