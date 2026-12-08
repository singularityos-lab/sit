/* Icon View/Editing and Drag-and-Drop
 * #Keywords: dnd
 *
 * The SitIconView widget supports Editing and Drag-and-Drop.
 * This example also demonstrates using the generic SitCellLayout
 * interface to set up cell renderers in an icon view.
 */

#include <sit/sit.h>
#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

enum
{
  COL_TEXT,
  NUM_COLS
};


static void
fill_store (SitListStore *store)
{
  SitTreeIter iter;
  const char *text[] = { "Red", "Green", "Blue", "Yellow" };
  int i;

  /* First clear the store */
  sit_list_store_clear (store);

  for (i = 0; i < 4; i++)
    {
      sit_list_store_append (store, &iter);
      sit_list_store_set (store, &iter, COL_TEXT, text[i], -1);
    }
}

static SitListStore *
create_store (void)
{
  SitListStore *store;

  store = sit_list_store_new (NUM_COLS, G_TYPE_STRING);

  return store;
}

static void
set_cell_color (SitCellLayout   *cell_layout,
                SitCellRenderer *cell,
                SitTreeModel    *tree_model,
                SitTreeIter     *iter,
                gpointer         data)
{
  char *text;
  GdkRGBA color = { 0, };
  guchar *pixels;
  GBytes *bytes;
  GdkTexture *texture;

  sit_tree_model_get (tree_model, iter, COL_TEXT, &text, -1);
  if (!text)
    return;

  gdk_rgba_parse (&color, text);

  g_free (text);

  pixels = g_malloc (24 * 24 * 4);
  for (int i = 0; i < 24 * 24; i++)
    {
      pixels[4 * i + 0] = color.red * 255;
      pixels[4 * i + 1] = color.green * 255;
      pixels[4 * i + 2] = color.blue * 255;
      pixels[4 * i + 3] = color.alpha * 255;
    }

  bytes = g_bytes_new_take (pixels, 24 * 24 * 4);
  texture = gdk_memory_texture_new (24, 24, GDK_MEMORY_R8G8B8A8, bytes, 24 * 4);

  g_object_set (cell, "texture", texture, NULL);

  g_object_unref (texture);
  g_bytes_unref (bytes);
}

static void
edited (SitCellRendererText *cell,
        char                *path_string,
        char                *text,
        gpointer             data)
{
  SitTreeModel *model;
  SitTreeIter iter;
  SitTreePath *path;

  model = sit_icon_view_get_model (SIT_ICON_VIEW (data));
  path = sit_tree_path_new_from_string (path_string);

  sit_tree_model_get_iter (model, &iter, path);
  sit_list_store_set (SIT_LIST_STORE (model), &iter,
                      COL_TEXT, text, -1);

  sit_tree_path_free (path);
}

SitWidget *
do_iconview_edit (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *icon_view;
      SitListStore *store;
      SitCellRenderer *renderer;

      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Editing and Drag-and-Drop");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      store = create_store ();
      fill_store (store);

      icon_view = sit_icon_view_new_with_model (SIT_TREE_MODEL (store));
      g_object_unref (store);

      sit_icon_view_set_selection_mode (SIT_ICON_VIEW (icon_view),
                                        SIT_SELECTION_SINGLE);
      sit_icon_view_set_item_orientation (SIT_ICON_VIEW (icon_view),
                                          SIT_ORIENTATION_HORIZONTAL);
      sit_icon_view_set_columns (SIT_ICON_VIEW (icon_view), 2);
      sit_icon_view_set_reorderable (SIT_ICON_VIEW (icon_view), TRUE);

      renderer = sit_cell_renderer_image_new ();
      sit_cell_layout_pack_start (SIT_CELL_LAYOUT (icon_view),
                                  renderer, TRUE);
      sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (icon_view),
                                          renderer,
                                          set_cell_color,
                                          NULL, NULL);

      renderer = sit_cell_renderer_text_new ();
      sit_cell_layout_pack_start (SIT_CELL_LAYOUT (icon_view),
                                  renderer, TRUE);
      g_object_set (renderer, "editable", TRUE, NULL);
      g_signal_connect (renderer, "edited", G_CALLBACK (edited), icon_view);
      sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (icon_view),
                                      renderer,
                                      "text", COL_TEXT,
                                      NULL);

      sit_window_set_child (SIT_WINDOW (window), icon_view);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
