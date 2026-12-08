/* Tree View/Editable Cells
 *
 * This demo demonstrates the use of editable cells in a SitTreeView. If
 * you're new to the SitTreeView widgets and associates, look into
 * the SitListStore example first. It also shows how to use the
 * SitCellRenderer::editing-started signal to do custom setup of the
 * editable widget.
 *
 * The cell renderers used in this demo are SitCellRendererText,
 * SitCellRendererCombo and SitCellRendererProgress.
 */

#include <sit/sit.h>
#include <string.h>
#include <stdlib.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct
{
  int    number;
  char *product;
  int    yummy;
}
Item;

enum
{
  COLUMN_ITEM_NUMBER,
  COLUMN_ITEM_PRODUCT,
  COLUMN_ITEM_YUMMY,
  NUM_ITEM_COLUMNS
};

enum
{
  COLUMN_NUMBER_TEXT,
  NUM_NUMBER_COLUMNS
};

static GArray *articles = NULL;

static void
add_items (void)
{
  Item foo;

  g_return_if_fail (articles != NULL);

  foo.number = 3;
  foo.product = g_strdup ("bottles of coke");
  foo.yummy = 20;
  g_array_append_vals (articles, &foo, 1);

  foo.number = 5;
  foo.product = g_strdup ("packages of noodles");
  foo.yummy = 50;
  g_array_append_vals (articles, &foo, 1);

  foo.number = 2;
  foo.product = g_strdup ("packages of chocolate chip cookies");
  foo.yummy = 90;
  g_array_append_vals (articles, &foo, 1);

  foo.number = 1;
  foo.product = g_strdup ("can vanilla ice cream");
  foo.yummy = 60;
  g_array_append_vals (articles, &foo, 1);

  foo.number = 6;
  foo.product = g_strdup ("eggs");
  foo.yummy = 10;
  g_array_append_vals (articles, &foo, 1);
}

static SitTreeModel *
create_items_model (void)
{
  int i = 0;
  SitListStore *model;
  SitTreeIter iter;

  /* create array */
  articles = g_array_sized_new (FALSE, FALSE, sizeof (Item), 1);

  add_items ();

  /* create list store */
  model = sit_list_store_new (NUM_ITEM_COLUMNS, G_TYPE_INT, G_TYPE_STRING,
                              G_TYPE_INT, G_TYPE_BOOLEAN);

  /* add items */
  for (i = 0; i < articles->len; i++)
    {
      sit_list_store_append (model, &iter);

      sit_list_store_set (model, &iter,
                          COLUMN_ITEM_NUMBER,
                          g_array_index (articles, Item, i).number,
                          COLUMN_ITEM_PRODUCT,
                          g_array_index (articles, Item, i).product,
                          COLUMN_ITEM_YUMMY,
                          g_array_index (articles, Item, i).yummy,
                          -1);
    }

  return SIT_TREE_MODEL (model);
}

static SitTreeModel *
create_numbers_model (void)
{
#define N_NUMBERS 10
  int i = 0;
  SitListStore *model;
  SitTreeIter iter;

  /* create list store */
  model = sit_list_store_new (NUM_NUMBER_COLUMNS, G_TYPE_STRING, G_TYPE_INT);

  /* add numbers */
  for (i = 0; i < N_NUMBERS; i++)
    {
      char str[2];

      str[0] = '0' + i;
      str[1] = '\0';

      sit_list_store_append (model, &iter);

      sit_list_store_set (model, &iter,
                          COLUMN_NUMBER_TEXT, str,
                          -1);
    }

  return SIT_TREE_MODEL (model);

#undef N_NUMBERS
}

static void
add_item (SitWidget *button, gpointer data)
{
  Item foo;
  SitTreeIter current, iter;
  SitTreePath *path;
  SitTreeModel *model;
  SitTreeViewColumn *column;
  SitTreeView *treeview = (SitTreeView *)data;

  g_return_if_fail (articles != NULL);

  foo.number = 0;
  foo.product = g_strdup ("Description here");
  foo.yummy = 50;
  g_array_append_vals (articles, &foo, 1);

  /* Insert a new row below the current one */
  sit_tree_view_get_cursor (treeview, &path, NULL);
  model = sit_tree_view_get_model (treeview);
  if (path)
    {
      sit_tree_model_get_iter (model, &current, path);
      sit_tree_path_free (path);
      sit_list_store_insert_after (SIT_LIST_STORE (model), &iter, &current);
    }
  else
    {
      sit_list_store_insert (SIT_LIST_STORE (model), &iter, -1);
    }

  /* Set the data for the new row */
  sit_list_store_set (SIT_LIST_STORE (model), &iter,
                      COLUMN_ITEM_NUMBER, foo.number,
                      COLUMN_ITEM_PRODUCT, foo.product,
                      COLUMN_ITEM_YUMMY, foo.yummy,
                      -1);

  /* Move focus to the new row */
  path = sit_tree_model_get_path (model, &iter);
  column = sit_tree_view_get_column (treeview, 0);
  sit_tree_view_set_cursor (treeview, path, column, FALSE);

  sit_tree_path_free (path);
}

static void
remove_item (SitWidget *widget, gpointer data)
{
  SitTreeIter iter;
  SitTreeView *treeview = (SitTreeView *)data;
  SitTreeModel *model = sit_tree_view_get_model (treeview);
  SitTreeSelection *selection = sit_tree_view_get_selection (treeview);

  if (sit_tree_selection_get_selected (selection, NULL, &iter))
    {
      int i;
      SitTreePath *path;

      path = sit_tree_model_get_path (model, &iter);
      i = sit_tree_path_get_indices (path)[0];
      sit_list_store_remove (SIT_LIST_STORE (model), &iter);

      g_array_remove_index (articles, i);

      sit_tree_path_free (path);
    }
}

static gboolean
separator_row (SitTreeModel *model,
               SitTreeIter  *iter,
               gpointer      data)
{
  SitTreePath *path;
  int idx;

  path = sit_tree_model_get_path (model, iter);
  idx = sit_tree_path_get_indices (path)[0];

  sit_tree_path_free (path);

  return idx == 5;
}

static void
editing_started (SitCellRenderer *cell,
                 SitCellEditable *editable,
                 const char      *path,
                 gpointer         data)
{
  sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (editable),
                                        separator_row, NULL, NULL);
}

static void
cell_edited (SitCellRendererText *cell,
             const char          *path_string,
             const char          *new_text,
             gpointer             data)
{
  SitTreeModel *model = (SitTreeModel *)data;
  SitTreePath *path = sit_tree_path_new_from_string (path_string);
  SitTreeIter iter;

  int column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));

  sit_tree_model_get_iter (model, &iter, path);

  switch (column)
    {
    case COLUMN_ITEM_NUMBER:
      {
        int i;

        i = sit_tree_path_get_indices (path)[0];
        g_array_index (articles, Item, i).number = atoi (new_text);

        sit_list_store_set (SIT_LIST_STORE (model), &iter, column,
                            g_array_index (articles, Item, i).number, -1);
      }
      break;

    case COLUMN_ITEM_PRODUCT:
      {
        int i;
        char *old_text;

        sit_tree_model_get (model, &iter, column, &old_text, -1);
        g_free (old_text);

        i = sit_tree_path_get_indices (path)[0];
        g_free (g_array_index (articles, Item, i).product);
        g_array_index (articles, Item, i).product = g_strdup (new_text);

        sit_list_store_set (SIT_LIST_STORE (model), &iter, column,
                            g_array_index (articles, Item, i).product, -1);
      }
      break;

    default:
      g_assert_not_reached ();
    }

  sit_tree_path_free (path);
}

static void
add_columns (SitTreeView  *treeview,
             SitTreeModel *items_model,
             SitTreeModel *numbers_model)
{
  SitCellRenderer *renderer;

  /* number column */
  renderer = sit_cell_renderer_combo_new ();
  g_object_set (renderer,
                "model", numbers_model,
                "text-column", COLUMN_NUMBER_TEXT,
                "has-entry", FALSE,
                "editable", TRUE,
                NULL);
  g_signal_connect (renderer, "edited",
                    G_CALLBACK (cell_edited), items_model);
  g_signal_connect (renderer, "editing-started",
                    G_CALLBACK (editing_started), NULL);
  g_object_set_data (G_OBJECT (renderer), "column", GINT_TO_POINTER (COLUMN_ITEM_NUMBER));

  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                               -1, "Number", renderer,
                                               "text", COLUMN_ITEM_NUMBER,
                                               NULL);

  /* product column */
  renderer = sit_cell_renderer_text_new ();
  g_object_set (renderer,
                "editable", TRUE,
                NULL);
  g_signal_connect (renderer, "edited",
                    G_CALLBACK (cell_edited), items_model);
  g_object_set_data (G_OBJECT (renderer), "column", GINT_TO_POINTER (COLUMN_ITEM_PRODUCT));

  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                               -1, "Product", renderer,
                                               "text", COLUMN_ITEM_PRODUCT,
                                               NULL);

  /* yummy column */
  renderer = sit_cell_renderer_progress_new ();
  g_object_set_data (G_OBJECT (renderer), "column", GINT_TO_POINTER (COLUMN_ITEM_YUMMY));

  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                               -1, "Yummy", renderer,
                                               "value", COLUMN_ITEM_YUMMY,
                                               NULL);
}

SitWidget *
do_editable_cells (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *vbox;
      SitWidget *hbox;
      SitWidget *sw;
      SitWidget *treeview;
      SitWidget *button;
      SitTreeModel *items_model;
      SitTreeModel *numbers_model;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Editable Cells");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_widget_set_margin_start (vbox, 5);
      sit_widget_set_margin_end (vbox, 5);
      sit_widget_set_margin_top (vbox, 5);
      sit_widget_set_margin_bottom (vbox, 5);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      sit_box_append (SIT_BOX (vbox),
                          sit_label_new ("Shopping list (you can edit the cells!)"));

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_box_append (SIT_BOX (vbox), sw);

      /* create models */
      items_model = create_items_model ();
      numbers_model = create_numbers_model ();

      /* create tree view */
      treeview = sit_tree_view_new_with_model (items_model);
      sit_widget_set_vexpand (treeview, TRUE);
      sit_tree_selection_set_mode (sit_tree_view_get_selection (SIT_TREE_VIEW (treeview)),
                                   SIT_SELECTION_SINGLE);

      add_columns (SIT_TREE_VIEW (treeview), items_model, numbers_model);

      g_object_unref (numbers_model);
      g_object_unref (items_model);

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), treeview);

      /* some buttons */
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
      sit_box_set_homogeneous (SIT_BOX (hbox), TRUE);
      sit_box_append (SIT_BOX (vbox), hbox);

      button = sit_button_new_with_label ("Add item");
      g_signal_connect (button, "clicked",
                        G_CALLBACK (add_item), treeview);
      sit_box_append (SIT_BOX (hbox), button);

      button = sit_button_new_with_label ("Remove item");
      g_signal_connect (button, "clicked",
                        G_CALLBACK (remove_item), treeview);
      sit_box_append (SIT_BOX (hbox), button);

      sit_window_set_default_size (SIT_WINDOW (window), 320, 200);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
