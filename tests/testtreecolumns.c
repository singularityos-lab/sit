/* testtreecolumns.c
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

/*
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 * README README README README README README README README README README
 *
 * DO NOT!!! I REPEAT DO NOT!  EVER LOOK AT THIS CODE AS AN EXAMPLE OF WHAT YOUR
 * CODE SHOULD LOOK LIKE.
 *
 * IT IS VERY CONFUSING, AND IS MEANT TO TEST A LOT OF CODE IN THE TREE.  WHILE
 * IT IS ACTUALLY CORRECT CODE, IT IS NOT USEFUL.
 */

SitWidget *left_tree_view;
SitWidget *top_right_tree_view;
SitWidget *bottom_right_tree_view;
SitTreeModel *left_tree_model;
SitTreeModel *top_right_tree_model;
SitTreeModel *bottom_right_tree_model;
SitWidget *sample_tree_view_top;
SitWidget *sample_tree_view_bottom;

#define column_data "my_column_data"

static void move_row  (SitTreeModel *src,
		       SitTreeIter  *src_iter,
		       SitTreeModel *dest,
		       SitTreeIter  *dest_iter);

/* Kids, don't try this at home.  */

/* Small SitTreeModel to model columns */
typedef struct _ViewColumnModel ViewColumnModel;
typedef struct _ViewColumnModelClass ViewColumnModelClass;

struct _ViewColumnModel
{
  SitListStore parent;
  SitTreeView *view;
  GList *columns;
  int stamp;
};

struct _ViewColumnModelClass
{
  SitListStoreClass parent_class;
};

static void view_column_model_tree_model_init (SitTreeModelIface *iface);
static void view_column_model_drag_source_init (SitTreeDragSourceIface *iface);
static void view_column_model_drag_dest_init (SitTreeDragDestIface *iface);


static GType view_column_model_get_type (void);
G_DEFINE_TYPE_WITH_CODE (ViewColumnModel, view_column_model, SIT_TYPE_LIST_STORE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TREE_MODEL, view_column_model_tree_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TREE_DRAG_SOURCE, view_column_model_drag_source_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TREE_DRAG_DEST, view_column_model_drag_dest_init))



static void view_column_model_init (ViewColumnModel *model)
{
  model->stamp = g_random_int ();
}

static int
view_column_model_get_n_columns (SitTreeModel *tree_model)
{
  return 2;
}

static GType
view_column_model_get_column_type (SitTreeModel *tree_model,
				   int           index)
{
  switch (index)
    {
    case 0:
      return G_TYPE_STRING;
    case 1:
      return SIT_TYPE_TREE_VIEW_COLUMN;
    default:
      return G_TYPE_INVALID;
    }
}

static gboolean
view_column_model_get_iter (SitTreeModel *tree_model,
			    SitTreeIter  *iter,
			    SitTreePath  *path)

{
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;
  GList *list;
  int i;

  g_return_val_if_fail (sit_tree_path_get_depth (path) > 0, FALSE);

  i = sit_tree_path_get_indices (path)[0];
  list = g_list_nth (view_model->columns, i);

  if (list == NULL)
    return FALSE;

  iter->stamp = view_model->stamp;
  iter->user_data = list;

  return TRUE;
}

static SitTreePath *
view_column_model_get_path (SitTreeModel *tree_model,
			    SitTreeIter  *iter)
{
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;
  SitTreePath *retval;
  GList *list;
  int i = 0;

  g_return_val_if_fail (iter->stamp == view_model->stamp, NULL);

  for (list = view_model->columns; list; list = list->next)
    {
      if (list == (GList *)iter->user_data)
	break;
      i++;
    }
  if (list == NULL)
    return NULL;

  retval = sit_tree_path_new ();
  sit_tree_path_append_index (retval, i);
  return retval;
}

static void
view_column_model_get_value (SitTreeModel *tree_model,
			     SitTreeIter  *iter,
			     int           column,
			     GValue       *value)
{
#ifndef G_DISABLE_CHECKS
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;

  g_return_if_fail (column < 2);
  g_return_if_fail (view_model->stamp == iter->stamp);
  g_return_if_fail (iter->user_data != NULL);
#endif

  if (column == 0)
    {
      g_value_init (value, G_TYPE_STRING);
      g_value_set_string (value, sit_tree_view_column_get_title (SIT_TREE_VIEW_COLUMN (((GList *)iter->user_data)->data)));
    }
  else
    {
      g_value_init (value, SIT_TYPE_TREE_VIEW_COLUMN);
      g_value_set_object (value, ((GList *)iter->user_data)->data);
    }
}

static gboolean
view_column_model_iter_next (SitTreeModel  *tree_model,
			     SitTreeIter   *iter)
{
#ifndef G_DISABLE_CHECKS
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;

  g_return_val_if_fail (view_model->stamp == iter->stamp, FALSE);
  g_return_val_if_fail (iter->user_data != NULL, FALSE);
#endif

  iter->user_data = ((GList *)iter->user_data)->next;
  return iter->user_data != NULL;
}

static gboolean
view_column_model_iter_children (SitTreeModel *tree_model,
				 SitTreeIter  *iter,
				 SitTreeIter  *parent)
{
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;

  /* this is a list, nodes have no children */
  if (parent)
    return FALSE;

  /* but if parent == NULL we return the list itself as children of the
   * "root"
   */

  if (view_model->columns)
    {
      iter->stamp = view_model->stamp;
      iter->user_data = view_model->columns;
      return TRUE;
    }
  else
    return FALSE;
}

static gboolean
view_column_model_iter_has_child (SitTreeModel *tree_model,
				  SitTreeIter  *iter)
{
  return FALSE;
}

static int
view_column_model_iter_n_children (SitTreeModel *tree_model,
				   SitTreeIter  *iter)
{
  return g_list_length (((ViewColumnModel *)tree_model)->columns);
}

static int
view_column_model_iter_nth_child (SitTreeModel *tree_model,
 				  SitTreeIter  *iter,
				  SitTreeIter  *parent,
				  int           n)
{
  ViewColumnModel *view_model = (ViewColumnModel *)tree_model;

  if (parent)
    return FALSE;

  iter->stamp = view_model->stamp;
  iter->user_data = g_list_nth ((GList *)view_model->columns, n);

  return (iter->user_data != NULL);
}

static gboolean
view_column_model_iter_parent (SitTreeModel *tree_model,
			       SitTreeIter  *iter,
			       SitTreeIter  *child)
{
  return FALSE;
}

static void
view_column_model_tree_model_init (SitTreeModelIface *iface)
{
  iface->get_n_columns = view_column_model_get_n_columns;
  iface->get_column_type = view_column_model_get_column_type;
  iface->get_iter = view_column_model_get_iter;
  iface->get_path = view_column_model_get_path;
  iface->get_value = view_column_model_get_value;
  iface->iter_next = view_column_model_iter_next;
  iface->iter_children = view_column_model_iter_children;
  iface->iter_has_child = view_column_model_iter_has_child;
  iface->iter_n_children = view_column_model_iter_n_children;
  iface->iter_nth_child = view_column_model_iter_nth_child;
  iface->iter_parent = view_column_model_iter_parent;
}

static SitContentProvider *
view_column_model_drag_data_get (SitTreeDragSource *drag_source,
				 SitTreePath       *path)
{
  return sit_tree_create_row_drag_content (SIT_TREE_MODEL (drag_source), path);
}

static gboolean
view_column_model_drag_data_delete (SitTreeDragSource *drag_source,
				    SitTreePath       *path)
{
  /* Nothing -- we handle moves on the dest side */
  
  return TRUE;
}

static gboolean
view_column_model_row_drop_possible (SitTreeDragDest *drag_dest,
				     SitTreePath     *dest_path,
				     const GValue    *value)
{
  SitTreeModel *src_model;
  
  if (sit_tree_get_row_drag_data (value,
				  &src_model,
				  NULL))
    {
      if (src_model == left_tree_model ||
	  src_model == top_right_tree_model ||
	  src_model == bottom_right_tree_model)
	return TRUE;
    }

  return FALSE;
}

static gboolean
view_column_model_drag_data_received (SitTreeDragDest *drag_dest,
				      SitTreePath     *dest,
				      const GValue    *value)
{
  SitTreeModel *src_model;
  SitTreePath *src_path = NULL;
  gboolean retval = FALSE;
  
  if (sit_tree_get_row_drag_data (value,
				  &src_model,
				  &src_path))
    {
      SitTreeIter src_iter;
      SitTreeIter dest_iter;
      gboolean have_dest;

      /* We are a little lazy here, and assume if we can't convert dest
       * to an iter, we need to append. See sitliststore.c for a more
       * careful handling of this.
       */
      have_dest = sit_tree_model_get_iter (SIT_TREE_MODEL (drag_dest), &dest_iter, dest);

      if (sit_tree_model_get_iter (src_model, &src_iter, src_path))
	{
	  if (src_model == left_tree_model ||
	      src_model == top_right_tree_model ||
	      src_model == bottom_right_tree_model)
	    {
	      move_row (src_model, &src_iter, SIT_TREE_MODEL (drag_dest),
			have_dest ? &dest_iter : NULL);
	      retval = TRUE;
	    }
	}

      sit_tree_path_free (src_path);
    }
  
  return retval;
}

static void
view_column_model_drag_source_init (SitTreeDragSourceIface *iface)
{
  iface->drag_data_get = view_column_model_drag_data_get;
  iface->drag_data_delete = view_column_model_drag_data_delete;
}

static void
view_column_model_drag_dest_init (SitTreeDragDestIface *iface)
{
  iface->drag_data_received = view_column_model_drag_data_received;
  iface->row_drop_possible = view_column_model_row_drop_possible;
}

static void
view_column_model_class_init (ViewColumnModelClass *klass)
{
}

static void
update_columns (SitTreeView *view, ViewColumnModel *view_model)
{
  GList *old_columns = view_model->columns;
  int old_length, length;
  GList *a, *b;

  view_model->columns = sit_tree_view_get_columns (view_model->view);

  /* As the view tells us one change at a time, we can do this hack. */
  length = g_list_length (view_model->columns);
  old_length = g_list_length (old_columns);
  if (length != old_length)
    {
      SitTreePath *path;
      int i = 0;

      /* where are they different */
      for (a = old_columns, b = view_model->columns; a && b; a = a->next, b = b->next)
	{
	  if (a->data != b->data)
	    break;
	  i++;
	}
      path = sit_tree_path_new ();
      sit_tree_path_append_index (path, i);
      if (length < old_length)
	{
	  view_model->stamp++;
	  sit_tree_model_row_deleted (SIT_TREE_MODEL (view_model), path);
	}
      else
	{
	  SitTreeIter iter;
	  iter.stamp = view_model->stamp;
	  iter.user_data = b;
	  sit_tree_model_row_inserted (SIT_TREE_MODEL (view_model), path, &iter);
	}
      sit_tree_path_free (path);
    }
  else
    {
      int i;
      int m = 0, n = 1;
      int *new_order;
      SitTreePath *path;

      a = old_columns; b = view_model->columns;

      while (a->data == b->data)
	{
	  a = a->next;
	  b = b->next;
	  if (a == NULL)
	    return;
	  m++;
	}

      new_order = g_new (int, length);

      if (a->next->data == b->data)
	{
	  b = b->next;
	  while (b->data != a->data)
	    {
	      b = b->next;
	      n++;
	    }
	  for (i = 0; i < m; i++)
	    new_order[i] = i;
	  for (i = m; i < m+n; i++)
	    new_order[i] = i+1;
	  new_order[i] = m;
	  for (i = m + n +1; i < length; i++)
	    new_order[i] = i;
	}
      else
	{
	  a = a->next;
	  while (a->data != b->data)
	    {
	      a = a->next;
	      n++;
	    }
	  for (i = 0; i < m; i++)
	    new_order[i] = i;
	  new_order[m] = m+n;
	  for (i = m+1; i < m + n+ 1; i++)
	    new_order[i] = i - 1;
	  for (i = m + n + 1; i < length; i++)
	    new_order[i] = i;
	}

      path = sit_tree_path_new ();
      sit_tree_model_rows_reordered (SIT_TREE_MODEL (view_model),
				     path,
				     NULL,
				     new_order);
      sit_tree_path_free (path);
      g_free (new_order);
    }
  if (old_columns)
    g_list_free (old_columns);
}

static SitTreeModel *
view_column_model_new (SitTreeView *view)
{
  SitTreeModel *retval;

  retval = g_object_new (view_column_model_get_type (), NULL);
  ((ViewColumnModel *)retval)->view = view;
  ((ViewColumnModel *)retval)->columns = sit_tree_view_get_columns (view);

  g_signal_connect (view, "columns_changed", G_CALLBACK (update_columns), retval);

  return retval;
}

/* Back to sanity.
 */

static void
add_clicked (SitWidget *button, gpointer data)
{
  static int i = 0;

  SitTreeIter iter;
  SitTreeViewColumn *column;
  SitTreeSelection *selection;
  SitCellRenderer *cell;
  char *label = g_strdup_printf ("Column %d", i);

  cell = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes (label, cell, "text", 0, NULL);
  g_object_set_data_full (G_OBJECT (column), column_data, label, g_free);
  sit_tree_view_column_set_reorderable (column, TRUE);
  sit_tree_view_column_set_sizing (column, SIT_TREE_VIEW_COLUMN_GROW_ONLY);
  sit_tree_view_column_set_resizable (column, TRUE);
  sit_list_store_append (SIT_LIST_STORE (left_tree_model), &iter);
  sit_list_store_set (SIT_LIST_STORE (left_tree_model), &iter, 0, label, 1, column, -1);
  i++;

  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (left_tree_view));
  sit_tree_selection_select_iter (selection, &iter);
}

static void
get_visible (SitTreeViewColumn *tree_column,
	     SitCellRenderer   *cell,
	     SitTreeModel      *tree_model,
	     SitTreeIter       *iter,
	     gpointer           data)
{
  SitTreeViewColumn *column;

  sit_tree_model_get (tree_model, iter, 1, &column, -1);
  if (column)
    {
      sit_cell_renderer_toggle_set_active (SIT_CELL_RENDERER_TOGGLE (cell),
					   sit_tree_view_column_get_visible (column));
    }
}

static void
set_visible (SitCellRendererToggle *cell,
	     char                  *path_str,
	     gpointer               data)
{
  SitTreeView *tree_view = (SitTreeView *) data;
  SitTreeViewColumn *column;
  SitTreeModel *model;
  SitTreeIter iter;
  SitTreePath *path = sit_tree_path_new_from_string (path_str);

  model = sit_tree_view_get_model (tree_view);

  sit_tree_model_get_iter (model, &iter, path);
  sit_tree_model_get (model, &iter, 1, &column, -1);

  if (column)
    {
      sit_tree_view_column_set_visible (column, ! sit_tree_view_column_get_visible (column));
      sit_tree_model_row_changed (model, path, &iter);
    }
  sit_tree_path_free (path);
}

static void
move_to_left (SitTreeModel *src,
	      SitTreeIter  *src_iter,
	      SitTreeIter  *dest_iter)
{
  SitTreeIter iter;
  SitTreeViewColumn *column;
  SitTreeSelection *selection;
  char *label;

  sit_tree_model_get (src, src_iter, 0, &label, 1, &column, -1);

  if (src == top_right_tree_model)
    sit_tree_view_remove_column (SIT_TREE_VIEW (sample_tree_view_top), column);
  else
    sit_tree_view_remove_column (SIT_TREE_VIEW (sample_tree_view_bottom), column);

  /*  sit_list_store_remove (SIT_LIST_STORE (sit_tree_view_get_model (SIT_TREE_VIEW (data))), &iter);*/

  /* Put it back on the left */
  if (dest_iter)
    sit_list_store_insert_before (SIT_LIST_STORE (left_tree_model),
				  &iter, dest_iter);
  else
    sit_list_store_append (SIT_LIST_STORE (left_tree_model), &iter);
  
  sit_list_store_set (SIT_LIST_STORE (left_tree_model), &iter, 0, label, 1, column, -1);
  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (left_tree_view));
  sit_tree_selection_select_iter (selection, &iter);

  g_free (label);
}

static void
move_to_right (SitTreeIter  *src_iter,
	       SitTreeModel *dest,
	       SitTreeIter  *dest_iter)
{
  char *label;
  SitTreeViewColumn *column;
  int before = -1;

  sit_tree_model_get (SIT_TREE_MODEL (left_tree_model),
		      src_iter, 0, &label, 1, &column, -1);
  sit_list_store_remove (SIT_LIST_STORE (left_tree_model), src_iter);

  if (dest_iter)
    {
      SitTreePath *path = sit_tree_model_get_path (dest, dest_iter);
      before = (sit_tree_path_get_indices (path))[0];
      sit_tree_path_free (path);
    }
  
  if (dest == top_right_tree_model)
    sit_tree_view_insert_column (SIT_TREE_VIEW (sample_tree_view_top), column, before);
  else
    sit_tree_view_insert_column (SIT_TREE_VIEW (sample_tree_view_bottom), column, before);

  g_free (label);
}

static void
move_up_or_down (SitTreeModel *src,
		 SitTreeIter  *src_iter,
		 SitTreeModel *dest,
		 SitTreeIter  *dest_iter)
{
  SitTreeViewColumn *column;
  char *label;
  int before = -1;
  
  sit_tree_model_get (src, src_iter, 0, &label, 1, &column, -1);

  if (dest_iter)
    {
      SitTreePath *path = sit_tree_model_get_path (dest, dest_iter);
      before = (sit_tree_path_get_indices (path))[0];
      sit_tree_path_free (path);
    }
  
  if (src == top_right_tree_model)
    sit_tree_view_remove_column (SIT_TREE_VIEW (sample_tree_view_top), column);
  else
    sit_tree_view_remove_column (SIT_TREE_VIEW (sample_tree_view_bottom), column);

  if (dest == top_right_tree_model)
    sit_tree_view_insert_column (SIT_TREE_VIEW (sample_tree_view_top), column, before);
  else
    sit_tree_view_insert_column (SIT_TREE_VIEW (sample_tree_view_bottom), column, before);

  g_free (label);
}

static void
move_row  (SitTreeModel *src,
	   SitTreeIter  *src_iter,
	   SitTreeModel *dest,
	   SitTreeIter  *dest_iter)
{
  if (src == left_tree_model)
    move_to_right (src_iter, dest, dest_iter);
  else if (dest == left_tree_model)
    move_to_left (src, src_iter, dest_iter);
  else 
    move_up_or_down (src, src_iter, dest, dest_iter);
}

static void
add_left_clicked (SitWidget *button,
		  gpointer data)
{
  SitTreeIter iter;

  SitTreeSelection *selection = sit_tree_view_get_selection (SIT_TREE_VIEW (data));

  sit_tree_selection_get_selected (selection, NULL, &iter);

  move_to_left (sit_tree_view_get_model (SIT_TREE_VIEW (data)), &iter, NULL);
}

static void
add_right_clicked (SitWidget *button, gpointer data)
{
  SitTreeIter iter;

  SitTreeSelection *selection = sit_tree_view_get_selection (SIT_TREE_VIEW (left_tree_view));

  sit_tree_selection_get_selected (selection, NULL, &iter);

  move_to_right (&iter, sit_tree_view_get_model (SIT_TREE_VIEW (data)), NULL);
}

static void
selection_changed (SitTreeSelection *selection, SitWidget *button)
{
  if (sit_tree_selection_get_selected (selection, NULL, NULL))
    sit_widget_set_sensitive (button, TRUE);
  else
    sit_widget_set_sensitive (button, FALSE);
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
  SitWidget *hbox, *vbox;
  SitWidget *vbox2, *bbox;
  SitWidget *button;
  SitTreeViewColumn *column;
  SitCellRenderer *cell;
  SitWidget *swindow;
  SitTreeModel *sample_model;
  SitContentFormats *targets;
  int i;
  gboolean done = FALSE;

  sit_init ();

  /* First initialize all the models for signal purposes */
  left_tree_model = (SitTreeModel *) sit_list_store_new (2, G_TYPE_STRING, G_TYPE_POINTER);
  sample_model = (SitTreeModel *) sit_list_store_new (1, G_TYPE_STRING);
  sample_tree_view_top = sit_tree_view_new_with_model (sample_model);
  sample_tree_view_bottom = sit_tree_view_new_with_model (sample_model);
  top_right_tree_model = (SitTreeModel *) view_column_model_new (SIT_TREE_VIEW (sample_tree_view_top));
  bottom_right_tree_model = (SitTreeModel *) view_column_model_new (SIT_TREE_VIEW (sample_tree_view_bottom));
  top_right_tree_view = sit_tree_view_new_with_model (top_right_tree_model);
  bottom_right_tree_view = sit_tree_view_new_with_model (bottom_right_tree_model);

  for (i = 0; i < 10; i++)
    {
      SitTreeIter iter;
      char *string = g_strdup_printf ("%d", i);
      sit_list_store_append (SIT_LIST_STORE (sample_model), &iter);
      sit_list_store_set (SIT_LIST_STORE (sample_model), &iter, 0, string, -1);
      g_free (string);
    }

  /* Set up the test windows. */
  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done); 
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);
  sit_window_set_title (SIT_WINDOW (window), "Top Window");
  swindow = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), swindow);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), sample_tree_view_top);
  sit_window_present (SIT_WINDOW (window));

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done); 
  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);
  sit_window_set_title (SIT_WINDOW (window), "Bottom Window");
  swindow = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), swindow);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), sample_tree_view_bottom);
  sit_window_present (SIT_WINDOW (window));

  /* Set up the main window */
  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_set_default_size (SIT_WINDOW (window), 500, 300);
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
  sit_box_append (SIT_BOX (vbox), hbox);

  /* Left Pane */
  cell = sit_cell_renderer_text_new ();

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow), SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  left_tree_view = sit_tree_view_new_with_model (left_tree_model);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), left_tree_view);
  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (left_tree_view), -1,
					       "Unattached Columns", cell, "text", 0, NULL);
  cell = sit_cell_renderer_toggle_new ();
  g_signal_connect (cell, "toggled", G_CALLBACK (set_visible), left_tree_view);
  column = sit_tree_view_column_new_with_attributes ("Visible", cell, NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (left_tree_view), column);

  sit_tree_view_column_set_cell_data_func (column, cell, get_visible, NULL, NULL);
  sit_box_append (SIT_BOX (hbox), swindow);

  /* Middle Pane */
  vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (hbox), vbox2);

  bbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (vbox2), bbox);

  button = sit_button_new_with_mnemonic ("<< (_Q)");
  sit_widget_set_sensitive (button, FALSE);
  g_signal_connect (button, "clicked", G_CALLBACK (add_left_clicked), top_right_tree_view);
  g_signal_connect (sit_tree_view_get_selection (SIT_TREE_VIEW (top_right_tree_view)),
                    "changed", G_CALLBACK (selection_changed), button);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_mnemonic (">> (_W)");
  sit_widget_set_sensitive (button, FALSE);
  g_signal_connect (button, "clicked", G_CALLBACK (add_right_clicked), top_right_tree_view);
  g_signal_connect (sit_tree_view_get_selection (SIT_TREE_VIEW (left_tree_view)),
                    "changed", G_CALLBACK (selection_changed), button);
  sit_box_append (SIT_BOX (bbox), button);

  bbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (vbox2), bbox);

  button = sit_button_new_with_mnemonic ("<< (_E)");
  sit_widget_set_sensitive (button, FALSE);
  g_signal_connect (button, "clicked", G_CALLBACK (add_left_clicked), bottom_right_tree_view);
  g_signal_connect (sit_tree_view_get_selection (SIT_TREE_VIEW (bottom_right_tree_view)),
                    "changed", G_CALLBACK (selection_changed), button);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_mnemonic (">> (_R)");
  sit_widget_set_sensitive (button, FALSE);
  g_signal_connect (button, "clicked", G_CALLBACK (add_right_clicked), bottom_right_tree_view);
  g_signal_connect (sit_tree_view_get_selection (SIT_TREE_VIEW (left_tree_view)),
                    "changed", G_CALLBACK (selection_changed), button);
  sit_box_append (SIT_BOX (bbox), button);


  /* Right Pane */
  vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (hbox), vbox2);

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow), SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  sit_tree_view_set_headers_visible (SIT_TREE_VIEW (top_right_tree_view), FALSE);
  cell = sit_cell_renderer_text_new ();
  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (top_right_tree_view), -1,
					       NULL, cell, "text", 0, NULL);
  cell = sit_cell_renderer_toggle_new ();
  g_signal_connect (cell, "toggled", G_CALLBACK (set_visible), top_right_tree_view);
  column = sit_tree_view_column_new_with_attributes (NULL, cell, NULL);
  sit_tree_view_column_set_cell_data_func (column, cell, get_visible, NULL, NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (top_right_tree_view), column);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), top_right_tree_view);
  sit_box_append (SIT_BOX (vbox2), swindow);

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (swindow), SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  sit_tree_view_set_headers_visible (SIT_TREE_VIEW (bottom_right_tree_view), FALSE);
  cell = sit_cell_renderer_text_new ();
  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (bottom_right_tree_view), -1,
					       NULL, cell, "text", 0, NULL);
  cell = sit_cell_renderer_toggle_new ();
  g_signal_connect (cell, "toggled", G_CALLBACK (set_visible), bottom_right_tree_view);
  column = sit_tree_view_column_new_with_attributes (NULL, cell, NULL);
  sit_tree_view_column_set_cell_data_func (column, cell, get_visible, NULL, NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (bottom_right_tree_view), column);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), bottom_right_tree_view);
  sit_box_append (SIT_BOX (vbox2), swindow);


  /* Drag and Drop */
  targets = sit_content_formats_new_for_gtype (SIT_TYPE_TREE_ROW_DATA);
  sit_tree_view_enable_model_drag_source (SIT_TREE_VIEW (left_tree_view),
					  SIT_BUTTON1_MASK,
                                          targets,
					  SIT_ACTION_MOVE);
  sit_tree_view_enable_model_drag_dest (SIT_TREE_VIEW (left_tree_view),
					targets,
					SIT_ACTION_MOVE);

  sit_tree_view_enable_model_drag_source (SIT_TREE_VIEW (top_right_tree_view),
					  SIT_BUTTON1_MASK,
					  targets,
					  SIT_ACTION_MOVE);
  sit_tree_view_enable_model_drag_dest (SIT_TREE_VIEW (top_right_tree_view),
					targets,
					SIT_ACTION_MOVE);

  sit_tree_view_enable_model_drag_source (SIT_TREE_VIEW (bottom_right_tree_view),
					  SIT_BUTTON1_MASK,
					  targets,
					  SIT_ACTION_MOVE);
  sit_tree_view_enable_model_drag_dest (SIT_TREE_VIEW (bottom_right_tree_view),
					targets,
					SIT_ACTION_MOVE);
  sit_content_formats_unref (targets);

  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
  sit_box_append (SIT_BOX (vbox), hbox);
  button = sit_button_new_with_mnemonic ("_Add new Column");
  g_signal_connect (button, "clicked", G_CALLBACK (add_clicked), left_tree_model);
  sit_box_append (SIT_BOX (hbox), button);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
