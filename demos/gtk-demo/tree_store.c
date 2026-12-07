/* Tree View/Tree Store
 *
 * The SitTreeStore is used to store data in tree form, to be
 * used later on by a SitTreeView to display it. This demo builds
 * a simple SitTreeStore and displays it. If you're new to the
 * SitTreeView widgets and associates, look into the SitListStore
 * example first.
 *
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* TreeItem structure */
typedef struct _TreeItem TreeItem;
struct _TreeItem
{
  const char     *label;
  gboolean        alex;
  gboolean        havoc;
  gboolean        tim;
  gboolean        owen;
  gboolean        dave;
  gboolean        world_holiday; /* shared by the European hackers */
  TreeItem       *children;
};

/* columns */
enum
{
  HOLIDAY_NAME_COLUMN = 0,
  ALEX_COLUMN,
  HAVOC_COLUMN,
  TIM_COLUMN,
  OWEN_COLUMN,
  DAVE_COLUMN,

  VISIBLE_COLUMN,
  WORLD_COLUMN,
  NUM_COLUMNS
};

/* tree data */
static TreeItem january[] =
{
  {"New Years Day", TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, NULL },
  {"Presidential Inauguration", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  {"Martin Luther King Jr. day", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem february[] =
{
  { "Presidents' Day", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { "Groundhog Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Valentine's Day", FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, NULL },
  { NULL }
};

static TreeItem march[] =
{
  { "National Tree Planting Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "St Patrick's Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { NULL }
};
static TreeItem april[] =
{
  { "April Fools' Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Army Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Earth Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Administrative Professionals' Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem may[] =
{
  { "Nurses' Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "National Day of Prayer", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Mothers' Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Armed Forces Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Memorial Day", TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, NULL },
  { NULL }
};

static TreeItem june[] =
{
  { "June Fathers' Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Juneteenth (Liberation Day)", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Flag Day", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem july[] =
{
  { "Parents' Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Independence Day", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem august[] =
{
  { "Air Force Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Coast Guard Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Friendship Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem september[] =
{
  { "Grandparents' Day", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { "Citizenship Day or Constitution Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Labor Day", TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, NULL },
  { NULL }
};

static TreeItem october[] =
{
  { "National Children's Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Bosses' Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Sweetest Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Mother-in-Law's Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Navy Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Columbus Day", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { "Halloween", FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, NULL },
  { NULL }
};

static TreeItem november[] =
{
  { "Marine Corps Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Veterans' Day", TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, NULL },
  { "Thanksgiving", FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, NULL },
  { NULL }
};

static TreeItem december[] =
{
  { "Pearl Harbor Remembrance Day", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { "Christmas", TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, NULL },
  { "Kwanzaa", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, NULL },
  { NULL }
};


static TreeItem toplevel[] =
{
  {"January", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, january},
  {"February", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, february},
  {"March", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, march},
  {"April", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, april},
  {"May", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, may},
  {"June", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, june},
  {"July", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, july},
  {"August", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, august},
  {"September", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, september},
  {"October", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, october},
  {"November", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, november},
  {"December", FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, december},
  {NULL}
};


static SitTreeModel *
create_model (void)
{
  SitTreeStore *model;
  SitTreeIter iter;
  TreeItem *month = toplevel;

  /* create tree store */
  model = sit_tree_store_new (NUM_COLUMNS,
                              G_TYPE_STRING,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN,
                              G_TYPE_BOOLEAN);

  /* add data to the tree store */
  while (month->label)
    {
      TreeItem *holiday = month->children;

      sit_tree_store_append (model, &iter, NULL);
      sit_tree_store_set (model, &iter,
                          HOLIDAY_NAME_COLUMN, month->label,
                          ALEX_COLUMN, FALSE,
                          HAVOC_COLUMN, FALSE,
                          TIM_COLUMN, FALSE,
                          OWEN_COLUMN, FALSE,
                          DAVE_COLUMN, FALSE,
                          VISIBLE_COLUMN, FALSE,
                          WORLD_COLUMN, FALSE,
                          -1);

      /* add children */
      while (holiday->label)
        {
          SitTreeIter child_iter;

          sit_tree_store_append (model, &child_iter, &iter);
          sit_tree_store_set (model, &child_iter,
                              HOLIDAY_NAME_COLUMN, holiday->label,
                              ALEX_COLUMN, holiday->alex,
                              HAVOC_COLUMN, holiday->havoc,
                              TIM_COLUMN, holiday->tim,
                              OWEN_COLUMN, holiday->owen,
                              DAVE_COLUMN, holiday->dave,
                              VISIBLE_COLUMN, TRUE,
                              WORLD_COLUMN, holiday->world_holiday,
                              -1);

          holiday++;
        }

      month++;
    }

  return SIT_TREE_MODEL (model);
}

static void
item_toggled (SitCellRendererToggle *cell,
              char                  *path_str,
              gpointer               data)
{
  SitTreeModel *model = (SitTreeModel *)data;
  SitTreePath *path = sit_tree_path_new_from_string (path_str);
  SitTreeIter iter;
  gboolean toggle_item;

  int *column;

  column = g_object_get_data (G_OBJECT (cell), "column");

  /* get toggled iter */
  sit_tree_model_get_iter (model, &iter, path);
  sit_tree_model_get (model, &iter, column, &toggle_item, -1);

  /* do something with the value */
  toggle_item ^= 1;

  /* set new value */
  sit_tree_store_set (SIT_TREE_STORE (model), &iter, column,
                      toggle_item, -1);

  /* clean up */
  sit_tree_path_free (path);
}

static void
add_columns (SitTreeView *treeview)
{
  int col_offset;
  SitCellRenderer *renderer;
  SitTreeViewColumn *column;
  SitTreeModel *model = sit_tree_view_get_model (treeview);

  /* column for holiday names */
  renderer = sit_cell_renderer_text_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Holiday",
                                                            renderer, "text",
                                                            HOLIDAY_NAME_COLUMN,
                                                            NULL);
  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);

  /* alex column */
  renderer = sit_cell_renderer_toggle_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);
  g_object_set_data (G_OBJECT (renderer), "column", (int *)ALEX_COLUMN);

  g_signal_connect (renderer, "toggled", G_CALLBACK (item_toggled), model);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Alex",
                                                            renderer,
                                                            "active",
                                                            ALEX_COLUMN,
                                                            "visible",
                                                            VISIBLE_COLUMN,
                                                            "activatable",
                                                            WORLD_COLUMN, NULL);

  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_sizing (SIT_TREE_VIEW_COLUMN (column),
                                   SIT_TREE_VIEW_COLUMN_FIXED);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);

  /* havoc column */
  renderer = sit_cell_renderer_toggle_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);
  g_object_set_data (G_OBJECT (renderer), "column", (int *)HAVOC_COLUMN);

  g_signal_connect (renderer, "toggled", G_CALLBACK (item_toggled), model);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Havoc",
                                                            renderer,
                                                            "active",
                                                            HAVOC_COLUMN,
                                                            "visible",
                                                            VISIBLE_COLUMN,
                                                            NULL);

  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_sizing (SIT_TREE_VIEW_COLUMN (column),
                                   SIT_TREE_VIEW_COLUMN_FIXED);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);

  /* tim column */
  renderer = sit_cell_renderer_toggle_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);
  g_object_set_data (G_OBJECT (renderer), "column", (int *)TIM_COLUMN);

  g_signal_connect (renderer, "toggled", G_CALLBACK (item_toggled), model);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Tim",
                                                            renderer,
                                                            "active",
                                                            TIM_COLUMN,
                                                            "visible",
                                                            VISIBLE_COLUMN,
                                                            "activatable",
                                                            WORLD_COLUMN, NULL);

  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_sizing (SIT_TREE_VIEW_COLUMN (column),
                                   SIT_TREE_VIEW_COLUMN_FIXED);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);

  /* owen column */
  renderer = sit_cell_renderer_toggle_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);
  g_object_set_data (G_OBJECT (renderer), "column", (int *)OWEN_COLUMN);

  g_signal_connect (renderer, "toggled", G_CALLBACK (item_toggled), model);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Owen",
                                                            renderer,
                                                            "active",
                                                            OWEN_COLUMN,
                                                            "visible",
                                                            VISIBLE_COLUMN,
                                                            NULL);

  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_sizing (SIT_TREE_VIEW_COLUMN (column),
                                   SIT_TREE_VIEW_COLUMN_FIXED);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);

  /* dave column */
  renderer = sit_cell_renderer_toggle_new ();
  g_object_set (renderer, "xalign", 0.0, NULL);
  g_object_set_data (G_OBJECT (renderer), "column", (int *)DAVE_COLUMN);

  g_signal_connect (renderer, "toggled", G_CALLBACK (item_toggled), model);

  col_offset = sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (treeview),
                                                            -1, "Dave",
                                                            renderer,
                                                            "active",
                                                            DAVE_COLUMN,
                                                            "visible",
                                                            VISIBLE_COLUMN,
                                                            NULL);

  column = sit_tree_view_get_column (SIT_TREE_VIEW (treeview), col_offset - 1);
  sit_tree_view_column_set_sizing (SIT_TREE_VIEW_COLUMN (column),
                                   SIT_TREE_VIEW_COLUMN_FIXED);
  sit_tree_view_column_set_clickable (SIT_TREE_VIEW_COLUMN (column), TRUE);
}

SitWidget *
do_tree_store (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *vbox;
      SitWidget *sw;
      SitWidget *treeview;
      SitTreeModel *model;

      /* create window, etc */
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Tree Store");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_widget_set_margin_start (vbox, 8);
      sit_widget_set_margin_end (vbox, 8);
      sit_widget_set_margin_top (vbox, 8);
      sit_widget_set_margin_bottom (vbox, 8);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      sit_box_append (SIT_BOX (vbox),
                          sit_label_new ("Jonathan's Holiday Card Planning Sheet"));

      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_box_append (SIT_BOX (vbox), sw);

      /* create model */
      model = create_model ();

      /* create tree view */
      treeview = sit_tree_view_new_with_model (model);
      sit_widget_set_vexpand (treeview, TRUE);
      g_object_unref (model);
      sit_tree_selection_set_mode (sit_tree_view_get_selection (SIT_TREE_VIEW (treeview)),
                                   SIT_SELECTION_MULTIPLE);

      add_columns (SIT_TREE_VIEW (treeview));

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), treeview);

      /* expand all rows after the treeview widget has been realized */
      g_signal_connect (treeview, "realize",
                        G_CALLBACK (sit_tree_view_expand_all), NULL);
      sit_window_set_default_size (SIT_WINDOW (window), 650, 400);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
