/* sitcellrendereraccel.h
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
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
#include <sit/display/sitkeysyms.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
accel_edited_callback (SitCellRendererText *cell,
                       const char          *path_string,
                       guint                keyval,
                       SitModifierType      mask,
                       guint                hardware_keycode,
                       gpointer             data)
{
  SitTreeModel *model = (SitTreeModel *)data;
  SitTreePath *path = sit_tree_path_new_from_string (path_string);
  SitTreeIter iter;

  sit_tree_model_get_iter (model, &iter, path);

  g_print ("%u %d %u\n", keyval, mask, hardware_keycode);
  
  sit_list_store_set (SIT_LIST_STORE (model), &iter,
                      0, (int)mask,
                      1, keyval,
                      2, hardware_keycode,
                      -1);
  sit_tree_path_free (path);
}

static void
accel_cleared_callback (SitCellRendererText *cell,
                        const char          *path_string,
                        gpointer             data)
{
  SitTreeModel *model = (SitTreeModel *)data;
  SitTreePath *path;
  SitTreeIter iter;

  path = sit_tree_path_new_from_string (path_string);
  sit_tree_model_get_iter (model, &iter, path);
  sit_list_store_set (SIT_LIST_STORE (model), &iter, 0, 0, 1, 0, 2, 0, -1);
  sit_tree_path_free (path);
}
static SitWidget *
key_test (void)
{
  SitWidget *window, *sw, *tv;
  SitListStore *store;
  SitTreeViewColumn *column;
  SitCellRenderer *rend;
  int i;
  SitWidget *box, *entry;

  /* create window */
  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 400, 400);

  sw = sit_scrolled_window_new ();
  sit_widget_set_vexpand (sw, TRUE);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_window_set_child (SIT_WINDOW (window), box);
  sit_box_append (SIT_BOX (box), sw);

  store = sit_list_store_new (3, G_TYPE_INT, G_TYPE_UINT, G_TYPE_UINT);
  tv = sit_tree_view_new_with_model (SIT_TREE_MODEL (store));
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);
  column = sit_tree_view_column_new ();
  rend = sit_cell_renderer_accel_new ();
  g_object_set (G_OBJECT (rend),
                "accel-mode", SIT_CELL_RENDERER_ACCEL_MODE_SIT,
                "editable", TRUE,
                NULL);
  g_signal_connect (G_OBJECT (rend),
                    "accel-edited",
                    G_CALLBACK (accel_edited_callback),
                    store);
  g_signal_connect (G_OBJECT (rend),
                    "accel-cleared",
                    G_CALLBACK (accel_cleared_callback),
                    store);

  sit_tree_view_column_pack_start (column, rend,
                                   TRUE);
  sit_tree_view_column_set_attributes (column, rend,
                                      "accel-mods", 0,
                                      "accel-key", 1,
                                      "keycode", 2,
                                      NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (tv), column);

  for (i = 0; i < 10; i++)
    {
      SitTreeIter iter;

      sit_list_store_append (store, &iter);
    }

  entry = sit_entry_new ();
  sit_box_append (SIT_BOX (box), entry);

  return window;
}

int
main (int argc, char **argv)
{
  SitWidget *dialog;
  
  sit_init ();

  dialog = key_test ();

  sit_window_present (SIT_WINDOW (dialog));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
