/* Basic SitTreeView unit tests.
 * Copyright (C) 2009  Kristian Rietveld  <kris@gtk.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
test_bug_546005 (void)
{
  SitTreeIter iter;
  SitTreePath *path;
  SitTreePath *cursor_path;
  SitListStore *list_store;
  SitWidget *view;

  /*http://bugzilla.gnome.org/show_bug.cgi?id=546005 */

  /* Tests provided by Bjorn Lindqvist, Paul Pogonyshev */
  view = sit_tree_view_new ();

  /* Invalid path on tree view without model */
  path = sit_tree_path_new_from_indices (1, -1);
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path,
                            NULL, FALSE);
  sit_tree_path_free (path);

  list_store = sit_list_store_new (1, G_TYPE_STRING);
  sit_tree_view_set_model (SIT_TREE_VIEW (view),
                           SIT_TREE_MODEL (list_store));

  /* Invalid path on tree view with empty model */
  path = sit_tree_path_new_from_indices (1, -1);
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path,
                            NULL, FALSE);
  sit_tree_path_free (path);

  /* Valid path */
  sit_list_store_insert_with_values (list_store, &iter, 0,
                                     0, "hi",
                                     -1);

  path = sit_tree_path_new_from_indices (0, -1);
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path,
                            NULL, FALSE);

  sit_tree_view_get_cursor (SIT_TREE_VIEW (view), &cursor_path, NULL);
  //sit_assert_cmptreepath (cursor_path, ==, path);

  sit_tree_path_free (path);
  sit_tree_path_free (cursor_path);

  /* Invalid path on tree view with model */
  path = sit_tree_path_new_from_indices (1, -1);
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path,
                            NULL, FALSE);
  sit_tree_path_free (path);

  g_object_unref (g_object_ref_sink (view));
}

static void
test_bug_539377 (void)
{
  SitWidget *view;
  SitTreePath *path;
  SitListStore *list_store;
  gboolean ret;

  /*http://bugzilla.gnome.org/show_bug.cgi?id=539377 */

  /* Test provided by Bjorn Lindqvist */

  /* Non-realized view, no model */
  view = sit_tree_view_new ();
  ret = sit_tree_view_get_path_at_pos (SIT_TREE_VIEW (view), 10, 10, &path,
                                       NULL, NULL, NULL);
  g_assert_false (ret);
  ret = sit_tree_view_get_dest_row_at_pos (SIT_TREE_VIEW (view), 10, 10,
                                           &path, NULL);
  g_assert_false (ret);

  /* Non-realized view, with model */
  list_store = sit_list_store_new (1, G_TYPE_STRING);
  sit_tree_view_set_model (SIT_TREE_VIEW (view),
                           SIT_TREE_MODEL (list_store));

  ret = sit_tree_view_get_path_at_pos (SIT_TREE_VIEW (view), 10, 10, &path,
                                       NULL, NULL, NULL);
  g_assert_false (ret);
  ret = sit_tree_view_get_dest_row_at_pos (SIT_TREE_VIEW (view), 10, 10,
                                           &path, NULL);
  g_assert_false (ret);

  g_object_unref (g_object_ref_sink (view));
}

static void
test_select_collapsed_row (void)
{
  SitTreeIter child, parent;
  SitTreePath *path;
  SitTreeStore *tree_store;
  SitTreeSelection *selection;
  SitWidget *view;

  /* Reported by Michael Natterer */
  tree_store = sit_tree_store_new (1, G_TYPE_STRING);
  view = sit_tree_view_new_with_model (SIT_TREE_MODEL (tree_store));

  sit_tree_store_insert_with_values (tree_store, &parent, NULL, 0,
                                     0, "Parent",
                                     -1);

  sit_tree_store_insert_with_values (tree_store, &child, &parent, 0,
                                     0, "Child",
                                     -1);
  sit_tree_store_insert_with_values (tree_store, &child, &parent, 0,
                                     0, "Child",
                                     -1);


  /* Try to select a child path. */
  path = sit_tree_path_new_from_indices (0, 1, -1);
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path, NULL, FALSE);

  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (view));

  /* Check that the parent is not selected. */
  sit_tree_path_up (path);
  g_assert_false (sit_tree_selection_path_is_selected (selection, path));

  /* Nothing should be selected at this point. */
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  /* Check that selection really still works. */
  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path, NULL, FALSE);
  g_assert_true (sit_tree_selection_path_is_selected (selection, path));
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 1);

  /* Expand and select child node now. */
  sit_tree_path_append_index (path, 1);
  sit_tree_view_expand_all (SIT_TREE_VIEW (view));

  sit_tree_view_set_cursor (SIT_TREE_VIEW (view), path, NULL, FALSE);
  g_assert_true (sit_tree_selection_path_is_selected (selection, path));
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 1);

  sit_tree_path_free (path);

  g_object_unref (g_object_ref_sink (view));
}

static gboolean
test_row_separator_height_func (SitTreeModel *model,
                                SitTreeIter  *iter,
                                gpointer      data)
{
  gboolean ret = FALSE;
  SitTreePath *path;

  path = sit_tree_model_get_path (model, iter);
  if (sit_tree_path_get_indices (path)[0] == 2)
    ret = TRUE;
  sit_tree_path_free (path);

  return ret;
}

static void
test_row_separator_height (void)
{
  int height;
  SitTreeIter iter;
  SitTreePath *path;
  SitListStore *store;
  SitWidget *window;
  SitWidget *tree_view;
  GdkRectangle rect = { 0, }, cell_rect = { 0, };

  store = sit_list_store_new (1, G_TYPE_STRING);
  sit_list_store_insert_with_values (store, &iter, 0, 0, "Row content", -1);
  sit_list_store_insert_with_values (store, &iter, 1, 0, "Row content", -1);
  sit_list_store_insert_with_values (store, &iter, 2, 0, "Row content", -1);
  sit_list_store_insert_with_values (store, &iter, 3, 0, "Row content", -1);
  sit_list_store_insert_with_values (store, &iter, 4, 0, "Row content", -1);

  window = sit_window_new ();

  tree_view = sit_tree_view_new_with_model (SIT_TREE_MODEL (store));
  sit_tree_view_set_row_separator_func (SIT_TREE_VIEW (tree_view),
                                        test_row_separator_height_func,
                                        NULL,
                                        NULL);

  sit_tree_view_insert_column_with_attributes (SIT_TREE_VIEW (tree_view),
                                               0,
                                               "Test",
                                               sit_cell_renderer_text_new (),
                                               "text", 0,
                                               NULL);

  sit_window_set_child (SIT_WINDOW (window), tree_view);
  sit_window_present (SIT_WINDOW (window));

  sit_test_widget_wait_for_draw (window);

  path = sit_tree_path_new_from_indices (2, -1);
  sit_tree_view_get_background_area (SIT_TREE_VIEW (tree_view),
                                     path, NULL, &rect);
  sit_tree_view_get_cell_area (SIT_TREE_VIEW (tree_view),
                               path, NULL, &cell_rect);
  sit_tree_path_free (path);

  height = 2;

  g_assert_cmpint (rect.height, ==, height);
  g_assert_cmpint (cell_rect.height, ==, height);

  sit_window_destroy (SIT_WINDOW (window));
}

static void
test_selection_count (void)
{
  SitTreePath *path;
  SitListStore *list_store;
  SitTreeSelection *selection;
  SitWidget *view;

  /*http://bugzilla.gnome.org/show_bug.cgi?id=702957 */

  list_store = sit_list_store_new (1, G_TYPE_STRING);
  view = sit_tree_view_new_with_model (SIT_TREE_MODEL (list_store));

  sit_list_store_insert_with_values (list_store, NULL, 0, 0, "One", -1);
  sit_list_store_insert_with_values (list_store, NULL, 1, 0, "Two", -1);
  sit_list_store_insert_with_values (list_store, NULL, 2, 0, "Tree", -1);

  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (view));
  sit_tree_selection_set_mode (selection, SIT_SELECTION_MULTIPLE);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  path = sit_tree_path_new_from_indices (0, -1);
  sit_tree_selection_select_path (selection, path);
  sit_tree_path_free (path);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 1);

  path = sit_tree_path_new_from_indices (2, -1);
  sit_tree_selection_select_path (selection, path);
  sit_tree_path_free (path);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 2);

  path = sit_tree_path_new_from_indices (2, -1);
  sit_tree_selection_select_path (selection, path);
  sit_tree_path_free (path);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 2);

  path = sit_tree_path_new_from_indices (1, -1);
  sit_tree_selection_select_path (selection, path);
  sit_tree_path_free (path);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 3);

  sit_tree_selection_unselect_all (selection);

  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  g_object_unref (g_object_ref_sink (view));
}

static void G_GNUC_NORETURN
abort_cb (SitTreeModel *model,
          SitTreePath  *path,
          SitTreeIter  *iter,
          gpointer      data)
{
  g_assert_not_reached ();
}

static void
test_selection_empty (void)
{
  SitTreePath *path;
  SitListStore *list_store;
  SitTreeSelection *selection;
  SitWidget *view;
  SitTreeIter iter;

  /*http://bugzilla.gnome.org/show_bug.cgi?id=712760 */

  list_store = sit_list_store_new (1, G_TYPE_STRING);
  view = sit_tree_view_new_with_model (SIT_TREE_MODEL (list_store));
  selection = sit_tree_view_get_selection (SIT_TREE_VIEW (view));

  g_assert_false (sit_tree_selection_get_selected (selection, NULL, &iter));
  sit_tree_selection_selected_foreach (selection, abort_cb, NULL);
  g_assert_null (sit_tree_selection_get_selected_rows (selection, NULL));
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  path = sit_tree_path_new_from_indices (0, -1);

  sit_tree_selection_select_path (selection, path);
  sit_tree_selection_unselect_path (selection, path);
  g_assert_false (sit_tree_selection_path_is_selected (selection, path));

  sit_tree_selection_set_mode (selection, SIT_SELECTION_MULTIPLE);

  sit_tree_selection_select_all (selection);
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  sit_tree_selection_unselect_all (selection);
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  sit_tree_selection_select_range (selection, path, path);
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  sit_tree_selection_unselect_range (selection, path, path);
  g_assert_cmpint (sit_tree_selection_count_selected_rows (selection), ==, 0);

  sit_tree_path_free (path);

  g_object_unref (g_object_ref_sink (view));
}

int
main (int    argc,
      char **argv)
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/TreeView/cursor/bug-546005", test_bug_546005);
  g_test_add_func ("/TreeView/cursor/bug-539377", test_bug_539377);
  g_test_add_func ("/TreeView/cursor/select-collapsed_row",
                   test_select_collapsed_row);
  g_test_add_func ("/TreeView/sizing/row-separator-height",
                   test_row_separator_height);
  g_test_add_func ("/TreeView/selection/count", test_selection_count);
  g_test_add_func ("/TreeView/selection/empty", test_selection_empty);

  return g_test_run ();
}
