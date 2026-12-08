/* Tree View/Filter Model
 * #Keywords: SitTreeView
 *
 * This example demonstrates how SitTreeModelFilter can be used not
 * just to show a subset of the rows, but also to compute columns
 * that are not actually present in the underlying model.
 */

#include <sit/sit.h>
#include <stdlib.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

enum {
  WIDTH_COLUMN,
  HEIGHT_COLUMN,
  AREA_COLUMN,
  SQUARE_COLUMN
};

static void
format_number (SitTreeViewColumn *col,
               SitCellRenderer   *cell,
               SitTreeModel      *model,
               SitTreeIter       *iter,
               gpointer           data)
{
  int num;
  char *text;

  sit_tree_model_get (model, iter, GPOINTER_TO_INT (data), &num, -1);
  text = g_strdup_printf ("%d", num);
  g_object_set (cell, "text", text, NULL);
  g_free (text);
}

static void
filter_modify_func (SitTreeModel *model,
                    SitTreeIter  *iter,
                    GValue       *value,
                    int           column,
                    gpointer      data)
{
  SitTreeModelFilter *filter_model = SIT_TREE_MODEL_FILTER (model);
  int width, height;
  SitTreeModel *child_model;
  SitTreeIter child_iter;

  child_model = sit_tree_model_filter_get_model (filter_model);
  sit_tree_model_filter_convert_iter_to_child_iter (filter_model, &child_iter, iter);

  sit_tree_model_get (child_model, &child_iter,
                      WIDTH_COLUMN, &width,
                      HEIGHT_COLUMN, &height,
                      -1);

  switch (column)
    {
    case WIDTH_COLUMN:
      g_value_set_int (value, width);
      break;
    case HEIGHT_COLUMN:
      g_value_set_int (value, height);
      break;
    case AREA_COLUMN:
      g_value_set_int (value, width * height);
      break;
    case SQUARE_COLUMN:
      g_value_set_boolean (value, width == height);
      break;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
visible_func (SitTreeModel *model,
              SitTreeIter  *iter,
              gpointer      data)
{
  int width;

  sit_tree_model_get (model, iter,
                      WIDTH_COLUMN, &width,
                      -1);

  return width < 10;
}

static void
cell_edited (SitCellRendererSpin *cell,
             const char          *path_string,
             const char          *new_text,
             SitListStore        *store)
{
  int val;
  SitTreePath *path;
  SitTreeIter iter;
  int column;

  path = sit_tree_path_new_from_string (path_string);
  sit_tree_model_get_iter (SIT_TREE_MODEL (store), &iter, path);
  sit_tree_path_free (path);

  column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));

  val = atoi (new_text);

  sit_list_store_set (store, &iter, column, val, -1);
}

SitWidget *
do_filtermodel (SitWidget *do_widget)
{
  static SitWidget *window;
  SitWidget *tree;
  SitListStore *store;
  SitTreeModel *model;
  SitTreeViewColumn *column;
  SitCellRenderer *cell;
  GType types[4];

  if (!window)
    {
      SitBuilder *builder;

      builder = sit_builder_new_from_resource ("/filtermodel/filtermodel.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window1"));
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      store = (SitListStore*)sit_builder_get_object (builder, "liststore1");

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn1");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext1");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (WIDTH_COLUMN), NULL);
      g_object_set_data (G_OBJECT (cell), "column", GINT_TO_POINTER (WIDTH_COLUMN));
      g_signal_connect (cell, "edited", G_CALLBACK (cell_edited), store);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn2");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext2");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (HEIGHT_COLUMN), NULL);
      g_object_set_data (G_OBJECT (cell), "column", GINT_TO_POINTER (HEIGHT_COLUMN));
      g_signal_connect (cell, "edited", G_CALLBACK (cell_edited), store);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn3");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext3");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (WIDTH_COLUMN), NULL);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn4");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext4");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (HEIGHT_COLUMN), NULL);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn5");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext5");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (AREA_COLUMN), NULL);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn6");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrendererpixbuf1");
      sit_tree_view_column_add_attribute (column, cell, "visible", SQUARE_COLUMN);

      tree = (SitWidget*)sit_builder_get_object (builder, "treeview2");

      types[WIDTH_COLUMN] = G_TYPE_INT;
      types[HEIGHT_COLUMN] = G_TYPE_INT;
      types[AREA_COLUMN] = G_TYPE_INT;
      types[SQUARE_COLUMN] = G_TYPE_BOOLEAN;
      model = sit_tree_model_filter_new (SIT_TREE_MODEL (store), NULL);
      sit_tree_model_filter_set_modify_func (SIT_TREE_MODEL_FILTER (model),
                                             G_N_ELEMENTS (types), types,
                                             filter_modify_func, NULL, NULL);

      sit_tree_view_set_model (SIT_TREE_VIEW (tree), model);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn7");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext6");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (WIDTH_COLUMN), NULL);

      column = (SitTreeViewColumn*)sit_builder_get_object (builder, "treeviewcolumn8");
      cell = (SitCellRenderer*)sit_builder_get_object (builder, "cellrenderertext7");
      sit_tree_view_column_set_cell_data_func (column, cell,
                                               format_number, GINT_TO_POINTER (HEIGHT_COLUMN), NULL);

      tree = (SitWidget*)sit_builder_get_object (builder, "treeview3");

      model = sit_tree_model_filter_new (SIT_TREE_MODEL (store), NULL);
      sit_tree_model_filter_set_visible_func (SIT_TREE_MODEL_FILTER (model),
                                              visible_func, NULL, NULL);
      sit_tree_view_set_model (SIT_TREE_VIEW (tree), model);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
