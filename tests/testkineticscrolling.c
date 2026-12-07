#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
on_button_clicked (SitWidget *widget, gpointer data)
{
  g_print ("Button %d clicked\n", GPOINTER_TO_INT (data));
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
kinetic_scrolling (void)
{
  SitWidget *window, *swindow, *grid;
  SitWidget *label;
  SitWidget *button_grid, *button;
  SitWidget *treeview;
  SitCellRenderer *renderer;
  SitListStore *store;
  SitWidget *textview;
  GdkContentFormats *targets;
  int i;

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 400, 400);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  grid = sit_grid_new ();

  label = sit_label_new ("Non scrollable widget using viewport");
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);
  sit_widget_set_hexpand (label, TRUE);

  label = sit_label_new ("Scrollable widget: TreeView");
  sit_grid_attach (SIT_GRID (grid), label, 1, 0, 1, 1);
  sit_widget_set_hexpand (label, TRUE);

  label = sit_label_new ("Scrollable widget: TextView");
  sit_grid_attach (SIT_GRID (grid), label, 2, 0, 1, 1);
  sit_widget_set_hexpand (label, TRUE);

  button_grid = sit_grid_new ();
  for (i = 0; i < 80; i++)
    {
      char *button_label = g_strdup_printf ("Button number %d", i);

      button = sit_button_new_with_label (button_label);
      sit_grid_attach (SIT_GRID (button_grid), button, 0, i, 1, 1);
      sit_widget_set_hexpand (button, TRUE);
      g_signal_connect (button, "clicked",
                        G_CALLBACK (on_button_clicked),
                        GINT_TO_POINTER (i));
      g_free (button_label);
    }

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_kinetic_scrolling (SIT_SCROLLED_WINDOW (swindow), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), button_grid);

  sit_grid_attach (SIT_GRID (grid), swindow, 0, 1, 1, 1);

  treeview = sit_tree_view_new ();
  targets = gdk_content_formats_new_for_gtype (SIT_TYPE_TREE_ROW_DATA);
  sit_tree_view_enable_model_drag_source (SIT_TREE_VIEW (treeview),
                                          GDK_BUTTON1_MASK,
                                          targets,
                                          GDK_ACTION_MOVE | GDK_ACTION_COPY);
  sit_tree_view_enable_model_drag_dest (SIT_TREE_VIEW (treeview),
                                        targets,
                                        GDK_ACTION_MOVE | GDK_ACTION_COPY);
  gdk_content_formats_unref (targets);

  renderer = sit_cell_renderer_text_new ();
  g_object_set (renderer, "editable", TRUE, NULL);
  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                               0, "Title",
                                               renderer,
                                               "text", 0,
                                               NULL);
  store = sit_list_store_new (1, G_TYPE_STRING);
  for (i = 0; i < 80; i++)
    {
      SitTreeIter iter;
      char *iter_label = g_strdup_printf ("Row number %d", i);

      sit_list_store_append (store, &iter);
      sit_list_store_set (store, &iter, 0, iter_label, -1);
      g_free (iter_label);
    }
  sit_tree_view_set_model (SIT_TREE_VIEW (treeview), SIT_TREE_MODEL (store));
  g_object_unref (store);

  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_kinetic_scrolling (SIT_SCROLLED_WINDOW (swindow), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), treeview);

  sit_grid_attach (SIT_GRID (grid), swindow, 1, 1, 1, 1);
  sit_widget_set_hexpand (swindow, TRUE);
  sit_widget_set_vexpand (swindow, TRUE);

  textview = sit_text_view_new ();
  swindow = sit_scrolled_window_new ();
  sit_scrolled_window_set_kinetic_scrolling (SIT_SCROLLED_WINDOW (swindow), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (swindow), textview);

  sit_grid_attach (SIT_GRID (grid), swindow, 2, 1, 1, 1);
  sit_widget_set_hexpand (swindow, TRUE);
  sit_widget_set_vexpand (swindow, TRUE);

  sit_window_set_child (SIT_WINDOW (window), grid);

  sit_window_present (SIT_WINDOW (window));
}

int
main (int argc, char **argv)
{
  sit_init ();

  kinetic_scrolling ();

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
