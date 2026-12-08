#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef SitListStore MyModel;
typedef SitListStoreClass MyModelClass;

static void my_model_drag_source_init (SitTreeDragSourceIface *iface);

static GType my_model_get_type (void);
G_DEFINE_TYPE_WITH_CODE (MyModel, my_model, SIT_TYPE_LIST_STORE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_TREE_DRAG_SOURCE,
                                                my_model_drag_source_init))

static void
my_model_class_init (MyModelClass *class)
{
}

static void
my_model_init (MyModel *object)
{
  GType types[1] = { G_TYPE_STRING };

  sit_list_store_set_column_types (SIT_LIST_STORE (object), G_N_ELEMENTS (types), types);
}

static GdkContentProvider *
my_model_drag_data_get (SitTreeDragSource *source,
                        SitTreePath       *path)
{
  GdkContentProvider *content;
  SitTreeIter iter;
  char *text;

  sit_tree_model_get_iter (SIT_TREE_MODEL (source), &iter, path);
  sit_tree_model_get (SIT_TREE_MODEL (source), &iter, 0, &text, -1);
  content = gdk_content_provider_new_typed (G_TYPE_STRING, text);
  g_free (text);

  return content;
}

static void
my_model_drag_source_init (SitTreeDragSourceIface *iface)
{
  static SitTreeDragSourceIface *parent;

  parent = g_type_interface_peek_parent (iface);

  iface->row_draggable = parent->row_draggable;
  iface->drag_data_delete = parent->drag_data_delete;
  iface->drag_data_get = my_model_drag_data_get;
}

static SitTreeModel *
get_model (void)
{
  MyModel *model;

  model = g_object_new (my_model_get_type (), NULL);
  sit_list_store_insert_with_values (SIT_LIST_STORE (model), NULL, -1, 0, "Item 1", -1);
  sit_list_store_insert_with_values (SIT_LIST_STORE (model), NULL, -1, 0, "Item 2", -1);
  sit_list_store_insert_with_values (SIT_LIST_STORE (model), NULL, -1, 0, "Item 3", -1);

  return SIT_TREE_MODEL (model);
}

static SitWidget *
get_dragsource (void)
{
  SitTreeView *tv;
  SitCellRenderer *renderer;
  SitTreeViewColumn *column;
  GdkContentFormats *targets;

  tv = (SitTreeView*) sit_tree_view_new ();
  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Text", renderer, "text", 0, NULL);
  sit_tree_view_append_column (tv, column);

  sit_tree_view_set_model (tv, get_model ());
  targets = gdk_content_formats_new_for_gtype (G_TYPE_STRING);
  sit_tree_view_enable_model_drag_source (tv, GDK_BUTTON1_MASK, targets, GDK_ACTION_COPY);
  gdk_content_formats_unref (targets);

  return SIT_WIDGET (tv);
}

static void
drag_drop (SitDropTarget *dest,
           const GValue  *value,
           int            x,
           int            y,
           gpointer       dada)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (dest));

  sit_label_set_label (SIT_LABEL (widget), g_value_get_string (value));
}

static SitWidget *
get_droptarget (void)
{
  SitWidget *label;
  SitDropTarget *dest;

  label = sit_label_new ("Drop here");
  dest = sit_drop_target_new (G_TYPE_STRING, GDK_ACTION_COPY);
  g_signal_connect (dest, "drop", G_CALLBACK (drag_drop), NULL);
  sit_widget_add_controller (label, SIT_EVENT_CONTROLLER (dest));

  return label;
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;

  sit_init ();

  window = sit_window_new ();

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box);
  sit_box_append (SIT_BOX (box), get_dragsource ());
  sit_box_append (SIT_BOX (box), get_droptarget ());

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
