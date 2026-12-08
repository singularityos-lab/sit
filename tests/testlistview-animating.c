#include <sit/sit.h>

#ifdef SMALL
#define AVERAGE 15
#define VARIANCE 10
#else
#define AVERAGE 300
#define VARIANCE 200
#endif

static void
setup_list_item (SitSignalListItemFactory *factory,
                 SitListItem              *list_item)
{
  SitWidget *label = sit_label_new ("");

  sit_list_item_set_child (list_item, label);
}

static void
bind_list_item (SitSignalListItemFactory *factory,
                SitListItem              *list_item)
{
  SitWidget *label;
  gpointer item;
  char *s;

  item = sit_list_item_get_item (list_item);

  if (item)
    s = g_strdup_printf ("%u: %s",
                         sit_list_item_get_position (list_item),
                         (const char *) g_object_get_data (item, "message"));
  else
    s = NULL;

  label = sit_list_item_get_child (list_item);
  sit_label_set_text (SIT_LABEL (label), s);

  g_free (s);
}

static SitWidget *
create_widget_for_listbox (gpointer item,
                           gpointer unused)
{
  const char *message = g_object_get_data (item, "message");
  SitWidget *widget;

  widget = sit_label_new (message);

  return widget;
}

static guint
get_number (GObject *item)
{
  return GPOINTER_TO_UINT (g_object_get_data (item, "counter")) % 1000;
}

static void
add (GListStore *store)
{
  static guint counter;
  GObject *o;
  char *message;
  guint pos;

  counter++;
  o = g_object_new (G_TYPE_OBJECT, NULL);
  g_object_set_data (o, "counter", GUINT_TO_POINTER (counter));
  message = g_strdup_printf ("Item %u", counter);
  g_object_set_data_full (o, "message", message, g_free);

  pos = g_random_int_range (0, g_list_model_get_n_items (G_LIST_MODEL (store)) + 1);
  g_list_store_insert (store, pos, o);
  g_object_unref (o);
}

static void
delete (GListStore *store)
{
  guint pos;

  pos = g_random_int_range (0, g_list_model_get_n_items (G_LIST_MODEL (store)));
  g_list_store_remove (store, pos);
}

static gboolean
do_stuff (gpointer store)
{
  if (g_random_int_range (AVERAGE - VARIANCE, AVERAGE + VARIANCE) < g_list_model_get_n_items (store))
    delete (store);
  else
    add (store);

  return G_SOURCE_CONTINUE;
}

static gboolean
revert_sort (gpointer sorter)
{
  if (sit_numeric_sorter_get_sort_order (sorter) == SIT_SORT_ASCENDING)
    sit_numeric_sorter_set_sort_order (sorter, SIT_SORT_DESCENDING);
  else
    sit_numeric_sorter_set_sort_order (sorter, SIT_SORT_ASCENDING);

  return G_SOURCE_CONTINUE;
}

int
main (int   argc,
      char *argv[])
{
  SitWidget *win, *hbox, *vbox, *sw, *listview, *listbox, *label;
  GListStore *store;
  GListModel *toplevels;
  SitSortListModel *sort;
  SitSorter *sorter;
  guint i;
  SitListItemFactory *factory;
  SitSelectionModel *selection;

  sit_init ();

  store = g_list_store_new (G_TYPE_OBJECT);
  for (i = 0; i < AVERAGE; i++)
    add (store);
  sorter = SIT_SORTER (sit_numeric_sorter_new (sit_cclosure_expression_new (G_TYPE_UINT, NULL, 0, NULL, (GCallback)get_number, NULL, NULL)));
  sort = sit_sort_list_model_new (G_LIST_MODEL (store), sorter);

  win = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (win), 400, 600);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  sit_window_set_child (SIT_WINDOW (win), hbox);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_box_append (SIT_BOX (hbox), vbox);

  label = sit_label_new ("SitListView");
  sit_box_append (SIT_BOX (vbox), label);

  sw = sit_scrolled_window_new ();
  sit_widget_set_hexpand (sw, TRUE);
  sit_widget_set_vexpand (sw, TRUE);
  sit_box_append (SIT_BOX (vbox), sw);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item), NULL);
  listview = sit_list_view_new (NULL, factory);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), listview);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_box_append (SIT_BOX (hbox), vbox);

  label = sit_label_new ("SitListBox");
  sit_box_append (SIT_BOX (vbox), label);

  sw = sit_scrolled_window_new ();
  sit_widget_set_hexpand (sw, TRUE);
  sit_widget_set_vexpand (sw, TRUE);
  sit_box_append (SIT_BOX (vbox), sw);

  listbox = sit_list_box_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), listbox);

  selection = SIT_SELECTION_MODEL (sit_single_selection_new (G_LIST_MODEL (sort)));
  sit_list_view_set_model (SIT_LIST_VIEW (listview), selection);
  g_object_unref (selection);
  sit_list_box_bind_model (SIT_LIST_BOX (listbox),
                           G_LIST_MODEL (sort),
                           create_widget_for_listbox,
                           NULL, NULL);

  g_timeout_add (100, do_stuff, store);
  g_timeout_add_seconds (3, revert_sort, sorter);

  sit_window_present (SIT_WINDOW (win));

  toplevels = sit_window_get_toplevels ();
  while (g_list_model_get_n_items (toplevels))
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
