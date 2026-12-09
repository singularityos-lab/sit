/* testiconview-keynav.c
 * Copyright (C) 2010  Red Hat, Inc.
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
 *
 * Author: Matthias Clasen
 */

/*
 * This example demonstrates how to use the keynav-failed signal to
 * extend arrow keynav over adjacent icon views. This can be used when
 * grouping items.
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitTreeModel *
get_model (void)
{
  static SitListStore *store;
  SitTreeIter iter;

  if (store)
    return (SitTreeModel *) g_object_ref (store);

  store = sit_list_store_new (1, G_TYPE_STRING);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "One", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Two", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Three", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Four", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Five", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Six", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Seven", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Eight", -1);

  return (SitTreeModel *) store;
}

static gboolean
visible_func (SitTreeModel *model,
              SitTreeIter  *iter,
              gpointer      data)
{
  gboolean first = GPOINTER_TO_INT (data);
  gboolean visible;
  SitTreePath *path;

  path = sit_tree_model_get_path (model, iter);

  if (sit_tree_path_get_indices (path)[0] < 4)
    visible = first;
  else
    visible = !first;

  sit_tree_path_free (path);

  return visible;
}

static SitTreeModel *
get_filter_model (gboolean first)
{
  SitTreeModelFilter *model;

  model = (SitTreeModelFilter *)sit_tree_model_filter_new (get_model (), NULL);

  sit_tree_model_filter_set_visible_func (model, visible_func, GINT_TO_POINTER (first), NULL);

  return (SitTreeModel *) model;
}

static SitWidget *
get_view (gboolean first)
{
  SitWidget *view;

  view = sit_icon_view_new_with_model (get_filter_model (first));
  sit_icon_view_set_text_column (SIT_ICON_VIEW (view), 0);
  sit_widget_set_size_request (view, 0, -1);

  return view;
}

typedef struct
{
  SitWidget *header1;
  SitWidget *view1;
  SitWidget *header2;
  SitWidget *view2;
} Views;

static gboolean
keynav_failed (SitWidget        *view,
               SitDirectionType  direction,
               Views            *views)
{
  SitTreePath *path;
  SitTreeModel *model;
  SitTreeIter iter;
  int col;
  SitTreePath *sel;

  if (view == views->view1 && direction == SIT_DIR_DOWN)
    {
      if (sit_icon_view_get_cursor (SIT_ICON_VIEW (views->view1), &path, NULL))
        {
          col = sit_icon_view_get_item_column (SIT_ICON_VIEW (views->view1), path);
          sit_tree_path_free (path);

          sel = NULL;
          model = sit_icon_view_get_model (SIT_ICON_VIEW (views->view2));
          sit_tree_model_get_iter_first (model, &iter);
          do {
            path = sit_tree_model_get_path (model, &iter);
            if (sit_icon_view_get_item_column (SIT_ICON_VIEW (views->view2), path) == col)
              {
                sel = path;
                break;
              }
          } while (sit_tree_model_iter_next (model, &iter));

          sit_icon_view_set_cursor (SIT_ICON_VIEW (views->view2), sel, NULL, FALSE);
          sit_tree_path_free (sel);
        }
      sit_widget_grab_focus (views->view2);
      return TRUE;
    }

  if (view == views->view2 && direction == SIT_DIR_UP)
    {
      if (sit_icon_view_get_cursor (SIT_ICON_VIEW (views->view2), &path, NULL))
        {
          col = sit_icon_view_get_item_column (SIT_ICON_VIEW (views->view2), path);
          sit_tree_path_free (path);

          sel = NULL;
          model = sit_icon_view_get_model (SIT_ICON_VIEW (views->view1));
          sit_tree_model_get_iter_first (model, &iter);
          do {
            path = sit_tree_model_get_path (model, &iter);
            if (sit_icon_view_get_item_column (SIT_ICON_VIEW (views->view1), path) == col)
              {
                if (sel)
                  sit_tree_path_free (sel);
                sel = path;
              }
            else
              sit_tree_path_free (path);
          } while (sit_tree_model_iter_next (model, &iter));

          sit_icon_view_set_cursor (SIT_ICON_VIEW (views->view1), sel, NULL, FALSE);
          sit_tree_path_free (sel);
        }
      sit_widget_grab_focus (views->view1);
      return TRUE;
    }

  return FALSE;
}

static void
focus_changed (SitWidget  *view,
               GParamSpec *pspec,
                gpointer   data)
{
  if (sit_widget_has_focus (view))
    {
      SitTreePath *path;

      if (!sit_icon_view_get_cursor (SIT_ICON_VIEW (view), &path, NULL))
        {
          path = sit_tree_path_new_from_indices (0, -1);
          sit_icon_view_set_cursor (SIT_ICON_VIEW (view), path, NULL, FALSE);
        }

      sit_icon_view_select_path (SIT_ICON_VIEW (view), path);
      sit_tree_path_free (path);
    }
  else
    {
      sit_icon_view_unselect_all (SIT_ICON_VIEW (view));
    }
}

#define CSS \
  "SitWindow {\n" \
  "  background-color: @base_color;\n" \
  "}\n"

static void
set_styles (void)
{
  SitCssProvider *provider;

  provider = sit_css_provider_new ();

  sit_css_provider_load_from_data (provider, CSS, -1);

  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *vbox;
  Views views;

  sit_init ();

  set_styles ();

  window = sit_window_new ();
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), vbox);

  views.header1 = g_object_new (SIT_TYPE_LABEL,
                                "label", "<b>Group 1</b>",
                                "use-markup", TRUE,
                                "xalign", 0.0,
                                NULL);
  views.view1 = get_view (TRUE);
  views.header2 = g_object_new (SIT_TYPE_LABEL,
                                "label", "<b>Group 2</b>",
                                "use-markup", TRUE,
                                "xalign", 0.0,
                                NULL);
  views.view2 = get_view (FALSE);

  g_signal_connect (views.view1, "keynav-failed", G_CALLBACK (keynav_failed), &views);
  g_signal_connect (views.view2, "keynav-failed", G_CALLBACK (keynav_failed), &views);
  g_signal_connect (views.view1, "notify::has-focus", G_CALLBACK (focus_changed), &views);
  g_signal_connect (views.view2, "notify::has-focus", G_CALLBACK (focus_changed), &views);

  sit_box_append (SIT_BOX (vbox), views.header1);
  sit_box_append (SIT_BOX (vbox), views.view1);
  sit_box_append (SIT_BOX (vbox), views.header2);
  sit_box_append (SIT_BOX (vbox), views.view2);

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}

