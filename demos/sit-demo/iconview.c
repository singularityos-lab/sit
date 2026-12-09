/* Icon View/Icon View Basics
 *
 * The SitIconView widget is used to display and manipulate icons.
 * It uses a SitTreeModel for data storage, so the list store
 * example might be helpful.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>
#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *window = NULL;

#define FOLDER_NAME "/iconview/gnome-fs-directory.png"
#define FILE_NAME "/iconview/gnome-fs-regular.png"

enum
{
  COL_PATH,
  COL_DISPLAY_NAME,
  COL_TEXTURE,
  COL_IS_DIRECTORY,
  NUM_COLS
};


static SitTexture *file_texture, *folder_texture;
char *parent;
SitWidget *up_button;

/* Loads the images for the demo and returns whether the operation succeeded */
static void
load_textures (void)
{
  if (file_texture)
    return; /* already loaded earlier */

  file_texture = sit_texture_new_from_resource (FILE_NAME);
  /* resources must load successfully */
  g_assert (file_texture);

  folder_texture = sit_texture_new_from_resource (FOLDER_NAME);
  g_assert (folder_texture);
}

static void
fill_store (SitListStore *store)
{
  GDir *dir;
  const char *name;
  SitTreeIter iter;

  /* First clear the store */
  sit_list_store_clear (store);

  /* Now go through the directory and extract all the file
   * information */
  dir = g_dir_open (parent, 0, NULL);
  if (!dir)
    return;

  name = g_dir_read_name (dir);
  while (name != NULL)
    {
      char *path, *display_name;
      gboolean is_dir;

      /* We ignore hidden files that start with a '.' */
      if (name[0] != '.')
        {
          path = g_build_filename (parent, name, NULL);

          is_dir = g_file_test (path, G_FILE_TEST_IS_DIR);

          display_name = g_filename_to_utf8 (name, -1, NULL, NULL, NULL);

          sit_list_store_append (store, &iter);
          sit_list_store_set (store, &iter,
                              COL_PATH, path,
                              COL_DISPLAY_NAME, display_name,
                              COL_IS_DIRECTORY, is_dir,
                              COL_TEXTURE, is_dir ? folder_texture : file_texture,
                              -1);
          g_free (path);
          g_free (display_name);
        }

      name = g_dir_read_name (dir);
    }
  g_dir_close (dir);
}

static int
sort_func (SitTreeModel *model,
           SitTreeIter  *a,
           SitTreeIter  *b,
           gpointer      user_data)
{
  gboolean is_dir_a, is_dir_b;
  char *name_a, *name_b;
  int ret;

  /* We need this function because we want to sort
   * folders before files.
   */


  sit_tree_model_get (model, a,
                      COL_IS_DIRECTORY, &is_dir_a,
                      COL_DISPLAY_NAME, &name_a,
                      -1);

  sit_tree_model_get (model, b,
                      COL_IS_DIRECTORY, &is_dir_b,
                      COL_DISPLAY_NAME, &name_b,
                      -1);

  if (!is_dir_a && is_dir_b)
    ret = 1;
  else if (is_dir_a && !is_dir_b)
    ret = -1;
  else
    {
      ret = g_utf8_collate (name_a, name_b);
    }

  g_free (name_a);
  g_free (name_b);

  return ret;
}

static SitListStore *
create_store (void)
{
  SitListStore *store;

  store = sit_list_store_new (NUM_COLS,
                              G_TYPE_STRING,
                              G_TYPE_STRING,
                              SIT_TYPE_TEXTURE,
                              G_TYPE_BOOLEAN);

  /* Set sort column and function */
  sit_tree_sortable_set_default_sort_func (SIT_TREE_SORTABLE (store),
                                           sort_func,
                                           NULL, NULL);
  sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (store),
                                        SIT_TREE_SORTABLE_DEFAULT_SORT_COLUMN_ID,
                                        SIT_SORT_ASCENDING);

  return store;
}

static void
item_activated (SitIconView *icon_view,
                SitTreePath *tree_path,
                gpointer     user_data)
{
  SitListStore *store;
  char *path;
  SitTreeIter iter;
  gboolean is_dir;

  store = SIT_LIST_STORE (user_data);

  sit_tree_model_get_iter (SIT_TREE_MODEL (store),
                           &iter, tree_path);
  sit_tree_model_get (SIT_TREE_MODEL (store), &iter,
                      COL_PATH, &path,
                      COL_IS_DIRECTORY, &is_dir,
                      -1);

  if (!is_dir)
    {
      g_free (path);
      return;
    }

  /* Replace parent with path and re-fill the model*/
  g_free (parent);
  parent = path;

  fill_store (store);

  /* Sensitize the up button */
  sit_widget_set_sensitive (SIT_WIDGET (up_button), TRUE);
}

static void
up_clicked (SitButton *item,
            gpointer   user_data)
{
  SitListStore *store;
  char *dir_name;

  store = SIT_LIST_STORE (user_data);

  dir_name = g_path_get_dirname (parent);
  g_free (parent);

  parent = dir_name;

  fill_store (store);

  /* Maybe de-sensitize the up button */
  sit_widget_set_sensitive (SIT_WIDGET (up_button),
                            strcmp (parent, "/") != 0);
}

static void
home_clicked (SitButton *item,
              gpointer   user_data)
{
  SitListStore *store;

  store = SIT_LIST_STORE (user_data);

  g_free (parent);
  parent = g_strdup (g_get_home_dir ());

  fill_store (store);

  /* Sensitize the up button */
  sit_widget_set_sensitive (SIT_WIDGET (up_button),
                            TRUE);
}

static void close_window(void)
{
  sit_window_destroy (SIT_WINDOW (window));
  window = NULL;

  g_object_unref (file_texture);
  file_texture = NULL;

  g_object_unref (folder_texture);
  folder_texture = NULL;
}

SitWidget *
do_iconview (SitWidget *do_widget)
{
  if (!window)
    {
      SitWidget *sw;
      SitWidget *icon_view;
      SitListStore *store;
      SitWidget *vbox;
      SitWidget *tool_bar;
      SitWidget *home_button;

      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 650, 400);

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Icon View Basics");

      g_signal_connect (window, "destroy",
                        G_CALLBACK (close_window), NULL);

      load_textures ();

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      tool_bar = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), tool_bar);

      up_button = sit_button_new_with_mnemonic ("_Up");
      sit_widget_set_sensitive (SIT_WIDGET (up_button), FALSE);
      sit_box_append (SIT_BOX (tool_bar), up_button);

      home_button = sit_button_new_with_mnemonic ("_Home");
      sit_box_append (SIT_BOX (tool_bar), home_button);


      sw = sit_scrolled_window_new ();
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (sw), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                      SIT_POLICY_AUTOMATIC,
                                      SIT_POLICY_AUTOMATIC);
      sit_widget_set_vexpand (sw, TRUE);

      sit_box_append (SIT_BOX (vbox), sw);

      /* Create the store and fill it with the contents of '/' */
      parent = g_strdup ("/");
      store = create_store ();
      fill_store (store);

      icon_view = sit_icon_view_new_with_model (SIT_TREE_MODEL (store));
      sit_icon_view_set_selection_mode (SIT_ICON_VIEW (icon_view),
                                        SIT_SELECTION_MULTIPLE);
      g_object_unref (store);

      /* Connect to the "clicked" signal of the "Up" tool button */
      g_signal_connect (up_button, "clicked",
                        G_CALLBACK (up_clicked), store);

      /* Connect to the "clicked" signal of the "Home" tool button */
      g_signal_connect (home_button, "clicked",
                        G_CALLBACK (home_clicked), store);

      /* We now set which model columns that correspond to the text
       * and texture of each item
       */
      sit_icon_view_set_text_column (SIT_ICON_VIEW (icon_view), COL_DISPLAY_NAME);
      sit_icon_view_set_texture_column (SIT_ICON_VIEW (icon_view), COL_TEXTURE);

      /* Connect to the "item-activated" signal */
      g_signal_connect (icon_view, "item-activated",
                        G_CALLBACK (item_activated), store);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), icon_view);

      sit_widget_grab_focus (icon_view);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
