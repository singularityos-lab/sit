#include <sit/sit.h>

#define TEST_TYPE_OBJECT (test_object_get_type ())
G_DECLARE_FINAL_TYPE (TestObject, test_object, TEST, OBJECT, GObject)

struct _TestObject {
  GObject parent_instance;
  char *string;
  guint number;
  gboolean allow_children;
};

enum {
  PROP_STRING = 1,
  PROP_NUMBER,
  PROP_ALLOW_CHILDREN,
  PROP_NUM_PROPERTIES
};

G_DEFINE_TYPE (TestObject, test_object, G_TYPE_OBJECT);

static void
test_object_init (TestObject *obj)
{
}

static void
test_object_finalize (GObject *object)
{
  TestObject *obj = TEST_OBJECT (object);

  g_free (obj->string);

  G_OBJECT_CLASS (test_object_parent_class)->finalize (object);
}

static void
test_object_set_property (GObject      *object,
                          guint         property_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  TestObject *obj = TEST_OBJECT (object);

  switch (property_id)
    {
    case PROP_STRING:
      g_free (obj->string);
      obj->string = g_value_dup_string (value);
      break;

    case PROP_NUMBER:
      obj->number = g_value_get_uint (value);
      break;

    case PROP_ALLOW_CHILDREN:
      obj->allow_children = g_value_get_boolean (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
test_object_get_property (GObject    *object,
                          guint       property_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  TestObject *obj = TEST_OBJECT (object);

  switch (property_id)
    {
    case PROP_STRING:
      g_value_set_string (value, obj->string);
      break;

    case PROP_NUMBER:
      g_value_set_uint (value, obj->number);
      break;

    case PROP_ALLOW_CHILDREN:
      g_value_set_boolean (value, obj->allow_children);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
test_object_class_init (TestObjectClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = test_object_finalize;
  object_class->set_property = test_object_set_property;
  object_class->get_property = test_object_get_property;

  g_object_class_install_property (object_class, PROP_STRING,
      g_param_spec_string ("string", "String", "String",
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property (object_class, PROP_NUMBER,
      g_param_spec_uint ("number", "Number", "Number",
                         0, G_MAXUINT, 0,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property (object_class, PROP_ALLOW_CHILDREN,
      g_param_spec_boolean ("allow-children", "Allow children", "Allow children",
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
}

static TestObject *
test_object_new (const char *string,
                 guint       number,
                 gboolean    allow_children)
{
  return g_object_new (TEST_TYPE_OBJECT,
                       "string", string,
                       "number", number,
                       "allow-children", allow_children,
                       NULL);
}

static const char *
test_object_get_string (TestObject *obj)
{
  return obj->string;
}

static guint
test_object_get_number (TestObject *obj)
{
  return obj->number;
}

static gboolean
test_object_get_allow_children (TestObject *obj)
{
  return obj->allow_children;
}

/* * * */

static GListModel *
create_model (guint base,
              guint n,
              guint increment,
              gboolean allow_children)
{
  GListStore *store;
  guint i;

  store = g_list_store_new (TEST_TYPE_OBJECT);
  for (i = 0; i < n; i++)
    {
      char *string;
      guint number;
      TestObject *obj;

      number = base + i * increment;
      string = g_strdup_printf ("%u", number);
      obj = test_object_new (string, number, allow_children);
      g_list_store_append (store, obj);
      g_object_unref (obj);
      g_free (string);
    }

  return G_LIST_MODEL (store);
}

static GListModel *
create_child_model (gpointer item,
                    gpointer user_data)
{
  guint size = GPOINTER_TO_UINT (user_data);
  guint base = test_object_get_number (TEST_OBJECT (item));

  if (test_object_get_allow_children (TEST_OBJECT (item)))
    return create_model (base, size, 1, FALSE);
  else
    return NULL;
}

static GListModel *
create_tree_model (guint n, guint m)
{
  return G_LIST_MODEL (sit_tree_list_model_new (create_model (0, n, m, TRUE),
                                                FALSE,
                                                FALSE,
                                                create_child_model,
                                                GUINT_TO_POINTER (m), NULL));
}

static void
setup_item (SitSignalListItemFactory *factory,
            SitListItem              *item)
{
  SitWidget *entry;

  entry = sit_editable_label_new ("");
  sit_editable_set_width_chars (SIT_EDITABLE (entry), 3);
  sit_list_item_set_child (item, entry);
}

static void
text_changed (GObject    *object,
              GParamSpec *pspec,
              gpointer    data)
{
  const char *text;

  text = sit_editable_get_text (SIT_EDITABLE (object));
g_print ("text changed to '%s'\n", text);
  g_object_set (data, "string", text, NULL);
}

static void
bind_item (SitSignalListItemFactory *factory,
           SitListItem              *item)
{
  TestObject *obj;
  SitWidget *entry;

  obj = sit_list_item_get_item (item);
  entry = sit_list_item_get_child (item);
  sit_editable_set_text (SIT_EDITABLE (entry), test_object_get_string (obj));
  g_signal_connect (entry, "notify::text", G_CALLBACK (text_changed), obj);
}

static void
unbind_item (SitSignalListItemFactory *factory,
             SitListItem              *item)
{
  TestObject *obj;
  SitWidget *entry;

  obj = sit_list_item_get_item (item);
  entry = sit_list_item_get_child (item);
  g_signal_handlers_disconnect_by_func (entry, text_changed, obj);
}

static void
setup_tree_item (SitSignalListItemFactory *factory,
                 SitListItem              *item)
{
  SitWidget *expander;
  SitWidget *entry;

  entry = sit_editable_label_new ("");
  sit_editable_set_width_chars (SIT_EDITABLE (entry), 3);
  expander = sit_tree_expander_new ();
  sit_tree_expander_set_child (SIT_TREE_EXPANDER (expander), entry);
  sit_list_item_set_child (item, expander);
}

static void
bind_tree_item (SitSignalListItemFactory *factory,
                SitListItem              *item)
{
  SitTreeListRow *row;
  SitTreeExpander *expander;
  TestObject *obj;
  SitWidget *entry;

  row = sit_list_item_get_item (item);
  expander = SIT_TREE_EXPANDER (sit_list_item_get_child (item));
  sit_tree_expander_set_list_row (expander, row);
  obj = sit_tree_list_row_get_item (row);
  entry = sit_tree_expander_get_child (expander);
  sit_editable_set_text (SIT_EDITABLE (entry), test_object_get_string (obj));

  g_signal_connect (entry, "notify::text", G_CALLBACK (text_changed), obj);
}

static void
unbind_tree_item (SitSignalListItemFactory *factory,
                  SitListItem              *item)
{
  SitTreeListRow *row;
  SitTreeExpander *expander;
  TestObject *obj;
  SitWidget *entry;

  row = sit_list_item_get_item (item);
  expander = SIT_TREE_EXPANDER (sit_list_item_get_child (item));
  obj = sit_tree_list_row_get_item (row);
  entry = sit_tree_expander_get_child (expander);
  g_signal_handlers_disconnect_by_func (entry, text_changed, obj);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *label;
  SitWidget *box2;
  SitWidget *stack;
  SitWidget *switcher;
  SitWidget *sw;
  SitWidget *grid;
  SitWidget *list;
  SitWidget *cv;
  GListModel *model;
  SitListItemFactory *factory;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 600, 400);

  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_window_set_child (SIT_WINDOW (window), box2);

  switcher = sit_stack_switcher_new ();
  sit_widget_set_halign (SIT_WIDGET (switcher), SIT_ALIGN_CENTER);
  sit_widget_set_margin_top (SIT_WIDGET (switcher), 10);
  sit_widget_set_margin_bottom (SIT_WIDGET (switcher), 10);
  sit_box_append (SIT_BOX (box2), switcher);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_set_homogeneous (SIT_BOX (box), TRUE);
  sit_box_append (SIT_BOX (box2), box);

  label = sit_editable_label_new ("Drag me");
  sit_box_append (SIT_BOX (box), label);

  stack = sit_stack_new ();
  sit_widget_set_vexpand (stack, TRUE);
  sit_stack_switcher_set_stack (SIT_STACK_SWITCHER (switcher), SIT_STACK (stack));
  sit_box_append (SIT_BOX (box), stack);

  /* grid */
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_stack_add_titled (SIT_STACK (stack), sw, "grid", "SitGridView");

  model = create_model (0, 400, 1, FALSE);
  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_item), NULL);

  grid = sit_grid_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (model)), factory);
  sit_grid_view_set_min_columns (SIT_GRID_VIEW (grid), 20);
  sit_grid_view_set_max_columns (SIT_GRID_VIEW (grid), 20);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), grid);

  /* list */
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_stack_add_titled (SIT_STACK (stack), sw, "list", "SitListView");

  list = sit_list_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (create_model (0, 400, 1, FALSE))), NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_item), NULL);

  sit_list_view_set_factory (SIT_LIST_VIEW (list), factory);
  g_object_unref (factory);

  /* columnview */
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_stack_add_titled (SIT_STACK (stack), sw, "column", "SitColumnView");

  cv = sit_column_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (create_model (0, 400, 1, FALSE))));

  for (guint i = 0; i < 20; i++)
    {
      SitColumnViewColumn *column;
      char *title;

      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
      g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
      g_signal_connect (factory, "unbind", G_CALLBACK (unbind_item), NULL);

      title = g_strdup_printf ("Column %u", i);
      column = sit_column_view_column_new (title, factory);
      sit_column_view_append_column (SIT_COLUMN_VIEW (cv), column);
      g_object_unref (column);
      g_free (title);
    }

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), cv);

  /* tree */
  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_stack_add_titled (SIT_STACK (stack), sw, "tree", "Tree");

  list = sit_list_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (create_tree_model (20, 20))), NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_tree_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_tree_item), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_tree_item), NULL);

  sit_list_view_set_factory (SIT_LIST_VIEW (list), factory);
  g_object_unref (factory);

  sit_window_present (SIT_WINDOW (window));

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  sit_window_destroy (SIT_WINDOW (window));

  return 0;
}
