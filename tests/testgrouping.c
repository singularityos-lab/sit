#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitTreeModel *
create_model (void)
{
  SitTreeStore *store;
  SitTreeIter iter;
  SitTreeIter parent;

  store = sit_tree_store_new (1, G_TYPE_STRING);

  sit_tree_store_insert_with_values (store, &parent, NULL, 0,
				     0, "Applications", -1);

  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "File Manager", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "Gossip", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "System Settings", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "The GIMP", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "Terminal", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "Word Processor", -1);


  sit_tree_store_insert_with_values (store, &parent, NULL, 1,
				     0, "Documents", -1);

  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "blaat.txt", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "sliff.txt", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "test.txt", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "blaat.txt", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "brrrr.txt", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "hohoho.txt", -1);


  sit_tree_store_insert_with_values (store, &parent, NULL, 2,
				     0, "Images", -1);

  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "image1.png", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "image2.png", -1);
  sit_tree_store_insert_with_values (store, &iter, &parent, 0,
				     0, "image3.jpg", -1);

  return SIT_TREE_MODEL (store);
}

static void
set_color_func (SitTreeViewColumn *column,
		SitCellRenderer   *cell,
		SitTreeModel      *model,
		SitTreeIter       *iter,
		gpointer           data)
{
  if (sit_tree_model_iter_has_child (model, iter))
    g_object_set (cell, "cell-background", "Grey", NULL);
  else
    g_object_set (cell, "cell-background", NULL, NULL);
}

static void
tree_view_row_activated (SitTreeView       *tree_view,
			 SitTreePath       *path,
			 SitTreeViewColumn *column)
{
  if (sit_tree_path_get_depth (path) > 1)
    return;

  if (sit_tree_view_row_expanded (SIT_TREE_VIEW (tree_view), path))
    sit_tree_view_collapse_row (SIT_TREE_VIEW (tree_view), path);
  else
    sit_tree_view_expand_row (SIT_TREE_VIEW (tree_view), path, FALSE);
}

static gboolean
tree_view_select_func (SitTreeSelection *selection,
		       SitTreeModel     *model,
		       SitTreePath      *path,
		       gboolean          path_currently_selected,
		       gpointer          data)
{
  if (sit_tree_path_get_depth (path) > 1)
    return TRUE;

  return FALSE;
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
main (int argc, char **argv)
{
  SitWidget *window, *sw, *tv;
  SitTreeModel *model;
  SitCellRenderer *renderer;
  SitTreeViewColumn *column;
  gboolean done = FALSE;

  sit_init ();

  model = create_model ();

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_set_default_size (SIT_WINDOW (window), 320, 480);

  sw = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sw);

  tv = sit_tree_view_new_with_model (model);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  g_signal_connect (tv, "row-activated",
		    G_CALLBACK (tree_view_row_activated), tv);
  g_object_set (tv,
		"show-expanders", FALSE,
		"level-indentation", 10,
		NULL);

  sit_tree_view_set_headers_visible (SIT_TREE_VIEW (tv), FALSE);
  sit_tree_view_expand_all (SIT_TREE_VIEW (tv));

  sit_tree_selection_set_select_function (sit_tree_view_get_selection (SIT_TREE_VIEW (tv)),
					  tree_view_select_func,
					  NULL,
					  NULL);

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("(none)",
						     renderer,
						     "text", 0,
						     NULL);
  sit_tree_view_column_set_cell_data_func (column,
					   renderer,
					   set_color_func,
					   NULL,
					   NULL);
  sit_tree_view_insert_column (SIT_TREE_VIEW (tv), column, 0);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
