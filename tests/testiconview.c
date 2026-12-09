/* testiconview.c
 * Copyright (C) 2002  Anders Carlsson <andersca@gnu.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>
#include <glib/gstdio.h>
#include <sys/types.h>
#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

#define NUMBER_OF_ITEMS   10
#define SOME_ITEMS       100
#define MANY_ITEMS     10000

static SitTexture *
scale_texture (SitTexture *texture,
               int         width,
               int         height)
{
  SitRenderer *renderer;
  SitSnapshot *snapshot;
  SitRenderNode *node;
  SitTexture *result;

  snapshot = sit_snapshot_new ();
  sit_snapshot_append_scaled_texture (snapshot, texture,
                                      SIT_SCALING_FILTER_LINEAR,
                                      &GRAPHENE_RECT_INIT (0, 0, width, height));
  node = sit_snapshot_free_to_node (snapshot);

  renderer = sit_cairo_renderer_new ();
  sit_renderer_realize_for_display (renderer, sit_display_get_default (), NULL);
  result = sit_renderer_render_texture (renderer, node,
                                        &GRAPHENE_RECT_INIT (0, 0, width, height));
  sit_renderer_unrealize (renderer);

  g_object_unref (renderer);
  sit_render_node_unref (node);

  return result;
}

static void
fill_model (SitTreeModel *model)
{
  SitTexture *texture;
  int i;
  char *str, *str2;
  SitTreeIter iter;
  SitListStore *store = SIT_LIST_STORE (model);
  gint32 size;
  
  texture = sit_texture_new_from_filename ("gnome-textfile.png", NULL);

  i = 0;
  
  sit_list_store_prepend (store, &iter);

  sit_list_store_set (store, &iter,
		      0, texture,
		      1, "Really really\nreally really loooooooooong item name",
		      2, 0,
		      3, "This is a <b>Test</b> of <i>markup</i>",
		      4, TRUE,
		      -1);

  while (i < NUMBER_OF_ITEMS - 1)
    {
      SitTexture *scaled;
      size = g_random_int_range (20, 70);
      scaled = texture ? scale_texture (texture, size, size) : NULL;

      str = g_strdup_printf ("Icon %d", i);
      str2 = g_strdup_printf ("Icon <b>%d</b>", i);	
      sit_list_store_prepend (store, &iter);
      sit_list_store_set (store, &iter,
			  0, scaled,
			  1, str,
			  2, i,
			  3, str2,
			  4, TRUE,
			  -1);
      g_clear_object (&scaled);
      g_free (str);
      g_free (str2);
      i++;
    }

  g_clear_object (&texture);
  
  //  sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (store), 2, SIT_SORT_ASCENDING);
}

static SitTreeModel *
create_model (void)
{
  SitListStore *store;
  
  store = sit_list_store_new (5, SIT_TYPE_TEXTURE, G_TYPE_STRING, G_TYPE_INT, G_TYPE_STRING, G_TYPE_BOOLEAN);

  return SIT_TREE_MODEL (store);
}


static void
foreach_selected_remove (SitWidget *button, SitIconView *icon_list)
{
  SitTreeIter iter;
  SitTreeModel *model;

  GList *list, *selected;

  selected = sit_icon_view_get_selected_items (icon_list);
  model = sit_icon_view_get_model (icon_list);
  
  for (list = selected; list; list = list->next)
    {
      SitTreePath *path = list->data;

      sit_tree_model_get_iter (model, &iter, path);
      sit_list_store_remove (SIT_LIST_STORE (model), &iter);
      
      sit_tree_path_free (path);
    } 
  
  g_list_free (selected);
}


static void
swap_rows (SitWidget *button, SitIconView *icon_list)
{
  SitTreeIter iter, iter2;
  SitTreeModel *model;

  model = sit_icon_view_get_model (icon_list);
  sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (model), -2, SIT_SORT_ASCENDING);

  sit_tree_model_get_iter_first (model, &iter);
  iter2 = iter;
  sit_tree_model_iter_next (model, &iter2);
  sit_list_store_swap (SIT_LIST_STORE (model), &iter, &iter2);
}

static void
add_n_items (SitIconView *icon_list, int n)
{
  static int count = NUMBER_OF_ITEMS;

  SitTreeIter iter;
  SitListStore *store;
  SitTexture *texture;
  char *str, *str2;
  int i;

  store = SIT_LIST_STORE (sit_icon_view_get_model (icon_list));
  texture = sit_texture_new_from_filename ("gnome-textfile.png", NULL);


  for (i = 0; i < n; i++)
    {
      str = g_strdup_printf ("Icon %d", count);
      str2 = g_strdup_printf ("Icon <b>%d</b>", count);	
      sit_list_store_prepend (store, &iter);
      sit_list_store_set (store, &iter,
			  0, texture,
			  1, str,
			  2, i,
			  3, str2,
			  -1);
      g_free (str);
      g_free (str2);
      count++;
    }

  g_clear_object (&texture);
}

static void
add_some (SitWidget *button, SitIconView *icon_list)
{
  add_n_items (icon_list, SOME_ITEMS);
}

static void
add_many (SitWidget *button, SitIconView *icon_list)
{
  add_n_items (icon_list, MANY_ITEMS);
}

static void
add_large (SitWidget *button, SitIconView *icon_list)
{
  SitListStore *store;
  SitTreeIter iter;

  SitTexture *texture, *pb;
  char *str;

  store = SIT_LIST_STORE (sit_icon_view_get_model (icon_list));
  texture = sit_texture_new_from_filename ("gnome-textfile.png", NULL);
  if (texture == NULL)
    return;

  pb = scale_texture (texture,
		      2 * sit_texture_get_width (texture),
		      2 * sit_texture_get_height (texture));

  str = g_strdup_printf ("Some really long text");
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, pb,
		      1, str,
		      2, 0,
		      3, str,
		      -1);
  g_object_unref (pb);
  g_free (str);
  
  pb = scale_texture (texture,
		      3 * sit_texture_get_width (texture),
		      3 * sit_texture_get_height (texture));

  str = g_strdup ("see how long text behaves when placed underneath "
		  "an oversized icon which would allow for long lines");
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, pb,
		      1, str,
		      2, 1,
		      3, str,
		      -1);
  g_object_unref (pb);
  g_free (str);

  pb = scale_texture (texture,
		      3 * sit_texture_get_width (texture),
		      3 * sit_texture_get_height (texture));

  str = g_strdup ("short text");
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, pb,
		      1, str,
		      2, 2,
		      3, str,
		      -1);
  g_object_unref (pb);
  g_free (str);

  g_object_unref (texture);
}

static void
select_all (SitWidget *button, SitIconView *icon_list)
{
  sit_icon_view_select_all (icon_list);
}

static void
select_nonexisting (SitWidget *button, SitIconView *icon_list)
{  
  SitTreePath *path = sit_tree_path_new_from_indices (999999, -1);
  sit_icon_view_select_path (icon_list, path);
  sit_tree_path_free (path);
}

static void
unselect_all (SitWidget *button, SitIconView *icon_list)
{
  sit_icon_view_unselect_all (icon_list);
}

static void
selection_changed (SitIconView *icon_list)
{
  g_print ("Selection changed!\n");
}

typedef struct {
  SitIconView     *icon_list;
  SitTreePath     *path;
} ItemData;

static void
free_item_data (ItemData *data)
{
  sit_tree_path_free (data->path);
  g_free (data);
}

static void
item_activated (SitIconView *icon_view,
		SitTreePath *path)
{
  SitTreeIter iter;
  SitTreeModel *model;
  char *text;

  model = sit_icon_view_get_model (icon_view);
  sit_tree_model_get_iter (model, &iter, path);

  sit_tree_model_get (model, &iter, 1, &text, -1);
  g_print ("Item activated, text is %s\n", text);
  g_free (text);
  
}

static void
toggled (SitCellRendererToggle *cell,
	 char                  *path_string,
	 gpointer               data)
{
  SitTreeModel *model = SIT_TREE_MODEL (data);
  SitTreeIter iter;
  SitTreePath *path = sit_tree_path_new_from_string (path_string);
  gboolean value;

  sit_tree_model_get_iter (model, &iter, path);
  sit_tree_model_get (model, &iter, 4, &value, -1);

  value = !value;
  sit_list_store_set (SIT_LIST_STORE (model), &iter, 4, value, -1);

  sit_tree_path_free (path);
}

static void
edited (SitCellRendererText *cell,
	char                *path_string,
	char                *new_text,
	gpointer             data)
{
  SitTreeModel *model = SIT_TREE_MODEL (data);
  SitTreeIter iter;
  SitTreePath *path = sit_tree_path_new_from_string (path_string);

  sit_tree_model_get_iter (model, &iter, path);
  sit_list_store_set (SIT_LIST_STORE (model), &iter, 1, new_text, -1);

  sit_tree_path_free (path);
}

static void
item_cb (SitWidget *menuitem,
	 ItemData  *data)
{
  item_activated (data->icon_list, data->path);
}

static void
do_popup_menu (SitWidget   *icon_list,
               SitTreePath *path)
{
  SitIconView *icon_view = SIT_ICON_VIEW (icon_list);
  SitWidget *menu;
  SitWidget *item;
  ItemData *data;

  if (!path)
    return;

  menu = sit_popover_new ();
  sit_widget_set_parent (menu, icon_list);

  data = g_new0 (ItemData, 1);
  data->icon_list = icon_view;
  data->path = path;
  g_object_set_data_full (G_OBJECT (menu), "item-path", data, (GDestroyNotify)free_item_data);

  item = sit_button_new_with_label ("Activate");
  sit_popover_set_child (SIT_POPOVER (menu), item);
  g_signal_connect (item, "clicked", G_CALLBACK (item_cb), data);

  sit_popover_popup (SIT_POPOVER (menu));
}

static void
press_handler (SitGestureClick *gesture,
               guint            n_press,
               double           x,
               double           y,
               SitWidget       *widget)
{
  SitTreePath *path = NULL;

  /* Ignore double-clicks and triple-clicks */
  if (n_press > 1)
    return;

  path = sit_icon_view_get_path_at_pos (SIT_ICON_VIEW (widget), x, y);
  do_popup_menu (widget, path);
}

static gboolean
popup_menu_handler (SitWidget *widget)
{
  SitTreePath *path = NULL;
  GList *list;

  list = sit_icon_view_get_selected_items (SIT_ICON_VIEW (widget));

  if (list)
    {
      path = (SitTreePath*)list->data;
      g_list_free_full (list, (GDestroyNotify) sit_tree_path_free);
    }

  do_popup_menu (widget, path);
  return TRUE;
}

int
main (int argc, char **argv)
{
  SitWidget *paned, *tv;
  SitWidget *window, *icon_list, *scrolled_window;
  SitWidget *vbox, *bbox;
  SitWidget *button;
  SitTreeModel *model;
  SitCellRenderer *cell;
  SitTreeViewColumn *tvc;
  SitContentFormats *targets;
  SitGesture *gesture;
  
#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  sit_init ();

  /* to test rtl layout, set RTL=1 in the environment */
  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 700, 400);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  paned = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_widget_set_vexpand (paned, TRUE);
  sit_box_append (SIT_BOX (vbox), paned);

  icon_list = sit_icon_view_new ();
  sit_icon_view_set_selection_mode (SIT_ICON_VIEW (icon_list), SIT_SELECTION_MULTIPLE);

  tv = sit_tree_view_new ();
  tvc = sit_tree_view_column_new ();
  sit_tree_view_append_column (SIT_TREE_VIEW (tv), tvc);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture),
                                 SIT_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (press_handler), icon_list);
  sit_widget_add_controller (icon_list, SIT_EVENT_CONTROLLER (gesture));

  g_signal_connect (icon_list, "selection_changed",
		    G_CALLBACK (selection_changed), NULL);
  g_signal_connect (icon_list, "popup_menu",
		    G_CALLBACK (popup_menu_handler), NULL);

  g_signal_connect (icon_list, "item_activated",
		    G_CALLBACK (item_activated), NULL);
  
  model = create_model ();
  sit_icon_view_set_model (SIT_ICON_VIEW (icon_list), model);
  sit_tree_view_set_model (SIT_TREE_VIEW (tv), model);
  fill_model (model);

#if 0

  sit_icon_view_set_texture_column (SIT_ICON_VIEW (icon_list), 0);
  sit_icon_view_set_text_column (SIT_ICON_VIEW (icon_list), 1);

#else

  cell = sit_cell_renderer_toggle_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (icon_list), cell, FALSE);
  g_object_set (cell, "activatable", TRUE, NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (icon_list),
				  cell, "active", 4, NULL);
  g_signal_connect (cell, "toggled", G_CALLBACK (toggled), model);

  cell = sit_cell_renderer_image_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (icon_list), cell, FALSE);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (icon_list),
				  cell, "texture", 0, NULL);

  cell = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (icon_list), cell, FALSE);
  g_object_set (cell, 
		"editable", TRUE, 
		"xalign", 0.5,
		"wrap-mode", PANGO_WRAP_WORD_CHAR,
		"wrap-width", 100,
		NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (icon_list),
				  cell, "text", 1, NULL);
  g_signal_connect (cell, "edited", G_CALLBACK (edited), model);

  /* now the tree view... */
  cell = sit_cell_renderer_toggle_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (tvc), cell, FALSE);
  g_object_set (cell, "activatable", TRUE, NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (tvc),
				  cell, "active", 4, NULL);
  g_signal_connect (cell, "toggled", G_CALLBACK (toggled), model);

  cell = sit_cell_renderer_image_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (tvc), cell, FALSE);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (tvc),
				  cell, "texture", 0, NULL);

  cell = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (tvc), cell, FALSE);
  g_object_set (cell, "editable", TRUE, NULL);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (tvc),
				  cell, "text", 1, NULL);
  g_signal_connect (cell, "edited", G_CALLBACK (edited), model);
#endif
  /* Allow DND between the icon view and the tree view */
  
  targets = sit_content_formats_new_for_gtype (SIT_TYPE_TREE_ROW_DATA);
  sit_icon_view_enable_model_drag_source (SIT_ICON_VIEW (icon_list),
					  SIT_BUTTON1_MASK,
                                          targets,
					  SIT_ACTION_MOVE);
  sit_icon_view_enable_model_drag_dest (SIT_ICON_VIEW (icon_list),
                                        targets,
					SIT_ACTION_MOVE);

  sit_tree_view_enable_model_drag_source (SIT_TREE_VIEW (tv),
					  SIT_BUTTON1_MASK,
                                          targets,
					  SIT_ACTION_MOVE);
  sit_tree_view_enable_model_drag_dest (SIT_TREE_VIEW (tv),
                                        targets,
					SIT_ACTION_MOVE);
  sit_content_formats_unref (targets);

  scrolled_window = sit_scrolled_window_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), icon_list);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
  				  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

  sit_paned_set_start_child (SIT_PANED (paned), scrolled_window);

  scrolled_window = sit_scrolled_window_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), tv);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
  				  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);

  sit_paned_set_end_child (SIT_PANED (paned), scrolled_window);

  bbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (bbox, SIT_ALIGN_START);
  sit_box_append (SIT_BOX (vbox), bbox);

  button = sit_button_new_with_label ("Add some");
  g_signal_connect (button, "clicked", G_CALLBACK (add_some), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Add many");
  g_signal_connect (button, "clicked", G_CALLBACK (add_many), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Add large");
  g_signal_connect (button, "clicked", G_CALLBACK (add_large), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Remove selected");
  g_signal_connect (button, "clicked", G_CALLBACK (foreach_selected_remove), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Swap");
  g_signal_connect (button, "clicked", G_CALLBACK (swap_rows), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  bbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (bbox, SIT_ALIGN_START);
  sit_box_append (SIT_BOX (vbox), bbox);

  button = sit_button_new_with_label ("Select all");
  g_signal_connect (button, "clicked", G_CALLBACK (select_all), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Unselect all");
  g_signal_connect (button, "clicked", G_CALLBACK (unselect_all), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  button = sit_button_new_with_label ("Select nonexisting");
  g_signal_connect (button, "clicked", G_CALLBACK (select_nonexisting), icon_list);
  sit_box_append (SIT_BOX (bbox), button);

  icon_list = sit_icon_view_new ();

  scrolled_window = sit_scrolled_window_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), icon_list);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
                                  SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  sit_paned_set_end_child (SIT_PANED (paned), scrolled_window);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
