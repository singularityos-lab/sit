/* Combo Boxes
 * #Keywords: SitCellRenderer
 *
 * The SitComboBox widget allows to select one option out of a list.
 * The SitComboBoxEntry additionally allows the user to enter a value
 * that is not in the list of options.
 *
 * How the options are displayed is controlled by cell renderers.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

enum
{
  ICON_NAME_COL,
  TEXT_COL
};

static SitTreeModel *
create_icon_store (void)
{
  const char *icon_names[6] = {
    "dialog-warning",
    "process-stop",
    "document-new",
    "edit-clear",
    NULL,
    "document-open"
  };
  const char *labels[6] = {
    N_("Warning"),
    N_("Stop"),
    N_("New"),
    N_("Clear"),
    NULL,
    N_("Open")
  };

  SitTreeIter iter;
  SitListStore *store;
  int i;

  store = sit_list_store_new (2, G_TYPE_STRING, G_TYPE_STRING);

  for (i = 0; i < G_N_ELEMENTS (icon_names); i++)
    {
      if (icon_names[i])
        {
          sit_list_store_append (store, &iter);
          sit_list_store_set (store, &iter,
                              ICON_NAME_COL, icon_names[i],
                              TEXT_COL, _(labels[i]),
                              -1);
        }
      else
        {
          sit_list_store_append (store, &iter);
          sit_list_store_set (store, &iter,
                              ICON_NAME_COL, NULL,
                              TEXT_COL, "separator",
                              -1);
        }
    }

  return SIT_TREE_MODEL (store);
}

/* A SitCellLayoutDataFunc that demonstrates how one can control
 * sensitivity of rows. This particular function does nothing
 * useful and just makes the second row insensitive.
 */
static void
set_sensitive (SitCellLayout   *cell_layout,
               SitCellRenderer *cell,
               SitTreeModel    *tree_model,
               SitTreeIter     *iter,
               gpointer         data)
{
  SitTreePath *path;
  int *indices;
  gboolean sensitive;

  path = sit_tree_model_get_path (tree_model, iter);
  indices = sit_tree_path_get_indices (path);
  sensitive = indices[0] != 1;
  sit_tree_path_free (path);

  g_object_set (cell, "sensitive", sensitive, NULL);
}

/* A SitTreeViewRowSeparatorFunc that demonstrates how rows can be
 * rendered as separators. This particular function does nothing
 * useful and just turns the fourth row into a separator.
 */
static gboolean
is_separator (SitTreeModel *model,
              SitTreeIter  *iter,
              gpointer      data)
{
  SitTreePath *path;
  gboolean result;

  path = sit_tree_model_get_path (model, iter);
  result = sit_tree_path_get_indices (path)[0] == 4;
  sit_tree_path_free (path);

  return result;
}

static SitTreeModel *
create_capital_store (void)
{
  struct {
    const char *group;
    const char *capital;
  } capitals[] = {
    { "A - B", NULL },
    { NULL, "Albany" },
    { NULL, "Annapolis" },
    { NULL, "Atlanta" },
    { NULL, "Augusta" },
    { NULL, "Austin" },
    { NULL, "Baton Rouge" },
    { NULL, "Bismarck" },
    { NULL, "Boise" },
    { NULL, "Boston" },
    { "C - D", NULL },
    { NULL, "Carson City" },
    { NULL, "Charleston" },
    { NULL, "Cheyenne" },
    { NULL, "Columbia" },
    { NULL, "Columbus" },
    { NULL, "Concord" },
    { NULL, "Denver" },
    { NULL, "Des Moines" },
    { NULL, "Dover" },
    { "E - J", NULL },
    { NULL, "Frankfort" },
    { NULL, "Harrisburg" },
    { NULL, "Hartford" },
    { NULL, "Helena" },
    { NULL, "Honolulu" },
    { NULL, "Indianapolis" },
    { NULL, "Jackson" },
    { NULL, "Jefferson City" },
    { NULL, "Juneau" },
    { "K - O", NULL },
    { NULL, "Lansing" },
    { NULL, "Lincoln" },
    { NULL, "Little Rock" },
    { NULL, "Madison" },
    { NULL, "Montgomery" },
    { NULL, "Montpelier" },
    { NULL, "Nashville" },
    { NULL, "Oklahoma City" },
    { NULL, "Olympia" },
    { "P - S", NULL },
    { NULL, "Phoenix" },
    { NULL, "Pierre" },
    { NULL, "Providence" },
    { NULL, "Raleigh" },
    { NULL, "Richmond" },
    { NULL, "Sacramento" },
    { NULL, "Salem" },
    { NULL, "Salt Lake City" },
    { NULL, "Santa Fe" },
    { NULL, "Springfield" },
    { NULL, "St. Paul" },
    { "T - Z", NULL },
    { NULL, "Tallahassee" },
    { NULL, "Topeka" },
    { NULL, "Trenton" },
    { NULL, NULL }
  };

  SitTreeIter iter, iter2;
  SitTreeStore *store;
  int i;

  store = sit_tree_store_new (1, G_TYPE_STRING);

  for (i = 0; capitals[i].group || capitals[i].capital; i++)
    {
      if (capitals[i].group)
        {
          sit_tree_store_append (store, &iter, NULL);
          sit_tree_store_set (store, &iter, 0, capitals[i].group, -1);
        }
      else if (capitals[i].capital)
        {
          sit_tree_store_append (store, &iter2, &iter);
          sit_tree_store_set (store, &iter2, 0, capitals[i].capital, -1);
        }
    }

  return SIT_TREE_MODEL (store);
}

static void
is_capital_sensitive (SitCellLayout   *cell_layout,
                      SitCellRenderer *cell,
                      SitTreeModel    *tree_model,
                      SitTreeIter     *iter,
                      gpointer         data)
{
  gboolean sensitive;

  sensitive = !sit_tree_model_iter_has_child (tree_model, iter);

  g_object_set (cell, "sensitive", sensitive, NULL);
}

static void
fill_combo_entry (SitWidget *combo)
{
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "One");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Two");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "2\302\275");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Three");
}


/* A simple validating entry */

#define TYPE_MASK_ENTRY             (mask_entry_get_type ())
#define MASK_ENTRY(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), TYPE_MASK_ENTRY, MaskEntry))
#define MASK_ENTRY_CLASS(vtable)    (G_TYPE_CHECK_CLASS_CAST ((vtable), TYPE_MASK_ENTRY, MaskEntryClass))
#define IS_MASK_ENTRY(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), TYPE_MASK_ENTRY))
#define IS_MASK_ENTRY_CLASS(vtable) (G_TYPE_CHECK_CLASS_TYPE ((vtable), TYPE_MASK_ENTRY))
#define MASK_ENTRY_GET_CLASS(inst)  (G_TYPE_INSTANCE_GET_CLASS ((inst), TYPE_MASK_ENTRY, MaskEntryClass))


typedef struct _MaskEntry MaskEntry;
struct _MaskEntry
{
  SitEntry entry;
  const char *mask;
};

typedef struct _MaskEntryClass MaskEntryClass;
struct _MaskEntryClass
{
  SitEntryClass parent_class;
};


static void mask_entry_editable_init (SitEditableInterface *iface);

static GType mask_entry_get_type (void);
G_DEFINE_TYPE_WITH_CODE (MaskEntry, mask_entry, SIT_TYPE_ENTRY,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE,
                                                mask_entry_editable_init));


static void
mask_entry_set_background (MaskEntry *entry)
{
  if (entry->mask)
    {
      if (!g_regex_match_simple (entry->mask, sit_editable_get_text (SIT_EDITABLE (entry)), 0, 0))
        {
          PangoAttrList *attrs;

          attrs = pango_attr_list_new ();
          pango_attr_list_insert (attrs, pango_attr_foreground_new (65535, 32767, 32767));
          sit_entry_set_attributes (SIT_ENTRY (entry), attrs);
          pango_attr_list_unref (attrs);
          return;
        }
    }

  sit_entry_set_attributes (SIT_ENTRY (entry), NULL);
}


static void
mask_entry_changed (SitEditable *editable)
{
  mask_entry_set_background (MASK_ENTRY (editable));
}


static void
mask_entry_init (MaskEntry *entry)
{
  entry->mask = NULL;
}


static void
mask_entry_class_init (MaskEntryClass *klass)
{ }


static void
mask_entry_editable_init (SitEditableInterface *iface)
{
  iface->changed = mask_entry_changed;
}


SitWidget *
do_combobox (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *vbox, *frame, *box, *combo, *entry;
  SitTreeModel *model;
  SitCellRenderer *renderer;
  SitTreePath *path;
  SitTreeIter iter;

  if (!window)
  {
    window = sit_window_new ();
    sit_window_set_display (SIT_WINDOW (window),
                            sit_widget_get_display (do_widget));
    sit_window_set_title (SIT_WINDOW (window), "Combo Boxes");
    g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

    vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
    sit_widget_set_margin_start (vbox, 10);
    sit_widget_set_margin_end (vbox, 10);
    sit_widget_set_margin_top (vbox, 10);
    sit_widget_set_margin_bottom (vbox, 10);
    sit_window_set_child (SIT_WINDOW (window), vbox);

    /* A combobox demonstrating cell renderers, separators and
     *  insensitive rows
     */
    frame = sit_frame_new ("Items with icons");
    sit_box_append (SIT_BOX (vbox), frame);

    box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
    sit_widget_set_margin_start (box, 5);
    sit_widget_set_margin_end (box, 5);
    sit_widget_set_margin_top (box, 5);
    sit_widget_set_margin_bottom (box, 5);
    sit_frame_set_child (SIT_FRAME (frame), box);

    model = create_icon_store ();
    combo = sit_combo_box_new_with_model (model);
    g_object_unref (model);
    sit_box_append (SIT_BOX (box), combo);

    renderer = sit_cell_renderer_pixbuf_new ();
    sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combo), renderer, FALSE);
    sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combo), renderer,
                                    "icon-name", ICON_NAME_COL,
                                    NULL);

    sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combo),
                                        renderer,
                                        set_sensitive,
                                        NULL, NULL);

    renderer = sit_cell_renderer_text_new ();
    sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combo), renderer, TRUE);
    sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combo), renderer,
                                    "text", TEXT_COL,
                                    NULL);

    sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combo),
                                        renderer,
                                        set_sensitive,
                                        NULL, NULL);

    sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (combo),
                                          is_separator, NULL, NULL);

    sit_combo_box_set_active (SIT_COMBO_BOX (combo), 0);

    /* A combobox demonstrating trees.
     */
    frame = sit_frame_new ("Where are we ?");
    sit_box_append (SIT_BOX (vbox), frame);

    box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
    sit_widget_set_margin_start (box, 5);
    sit_widget_set_margin_end (box, 5);
    sit_widget_set_margin_top (box, 5);
    sit_widget_set_margin_bottom (box, 5);
    sit_frame_set_child (SIT_FRAME (frame), box);

    model = create_capital_store ();
    combo = sit_combo_box_new_with_model (model);
    g_object_unref (model);
    sit_box_append (SIT_BOX (box), combo);

    renderer = sit_cell_renderer_text_new ();
    sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combo), renderer, TRUE);
    sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combo), renderer,
                                    "text", 0,
                                    NULL);
    sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combo),
                                        renderer,
                                        is_capital_sensitive,
                                        NULL, NULL);

    path = sit_tree_path_new_from_indices (0, 8, -1);
    sit_tree_model_get_iter (model, &iter, path);
    sit_tree_path_free (path);
    sit_combo_box_set_active_iter (SIT_COMBO_BOX (combo), &iter);

    /* A SitComboBoxEntry with validation */
    frame = sit_frame_new ("Editable");
    sit_box_append (SIT_BOX (vbox), frame);

    box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
    sit_widget_set_margin_start (box, 5);
    sit_widget_set_margin_end (box, 5);
    sit_widget_set_margin_top (box, 5);
    sit_widget_set_margin_bottom (box, 5);
    sit_frame_set_child (SIT_FRAME (frame), box);

    combo = sit_combo_box_text_new_with_entry ();
    fill_combo_entry (combo);
    sit_box_append (SIT_BOX (box), combo);

    entry = g_object_new (TYPE_MASK_ENTRY, NULL);
    MASK_ENTRY (entry)->mask = "^([0-9]*|One|Two|2\302\275|Three)$";

    sit_combo_box_set_child (SIT_COMBO_BOX (combo), entry);

    /* A combobox with string IDs */
    frame = sit_frame_new ("String IDs");
    sit_box_append (SIT_BOX (vbox), frame);

    box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
    sit_widget_set_margin_start (box, 5);
    sit_widget_set_margin_end (box, 5);
    sit_widget_set_margin_top (box, 5);
    sit_widget_set_margin_bottom (box, 5);
    sit_frame_set_child (SIT_FRAME (frame), box);

    combo = sit_combo_box_text_new ();
    sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "never", "Not visible");
    sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "when-active", "Visible when active");
    sit_combo_box_text_append (SIT_COMBO_BOX_TEXT (combo), "always", "Always visible");
    sit_box_append (SIT_BOX (box), combo);

    entry = sit_entry_new ();
    g_object_bind_property (combo, "active-id",
                            entry, "text",
                            G_BINDING_BIDIRECTIONAL);
    sit_box_append (SIT_BOX (box), entry);
  }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
