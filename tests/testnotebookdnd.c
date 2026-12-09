/* -*- Mode: C; c-file-style: "gnu"; tab-width: 8 -*- */
/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2006  Carlos Garnacho Parro <carlosg@gnome.org>
 *
 * All rights reserved.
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

static gconstpointer GROUP_A = "GROUP_A";
static gconstpointer GROUP_B = "GROUP_B";

const char *tabs1 [] = {
  "aaaaaaaaaa",
  "bbbbbbbbbb",
  "cccccccccc",
  "dddddddddd",
  NULL
};

const char *tabs2 [] = {
  "1",
  "2",
  "3",
  "4",
  "55555",
  NULL
};

const char *tabs3 [] = {
  "foo",
  "bar",
  NULL
};

const char *tabs4 [] = {
  "beer",
  "water",
  "lemonade",
  "coffee",
  "tea",
  NULL
};

static SitNotebook*
window_creation_function (SitNotebook *source_notebook,
                          SitWidget   *child,
                          int          x,
                          int          y,
                          gpointer     data)
{
  SitWidget *window, *notebook;

  window = sit_window_new ();
  notebook = sit_notebook_new ();
  g_signal_connect (notebook, "create-window",
                    G_CALLBACK (window_creation_function), NULL);

  sit_notebook_set_group_name (SIT_NOTEBOOK (notebook),
                               sit_notebook_get_group_name (source_notebook));

  sit_window_set_child (SIT_WINDOW (window), notebook);

  sit_window_set_default_size (SIT_WINDOW (window), 300, 300);
  sit_window_present (SIT_WINDOW (window));

  return SIT_NOTEBOOK (notebook);
}

static void
on_page_reordered (SitNotebook *notebook, SitWidget *child, guint page_num, gpointer data)
{
  g_print ("page %d reordered\n", page_num);
}

static gboolean
remove_in_idle (gpointer data)
{
  SitNotebookPage *page = data;
  SitWidget *child = sit_notebook_page_get_child (page);
  SitWidget *parent = sit_widget_get_ancestor (child, SIT_TYPE_NOTEBOOK);
  SitWidget *tab_label;

  tab_label = sit_notebook_get_tab_label (SIT_NOTEBOOK (parent), child);
  g_print ("Removing tab: %s\n", sit_label_get_text (SIT_LABEL (tab_label)));
  sit_box_remove (SIT_BOX (parent), child);

  return G_SOURCE_REMOVE;
}

static gboolean
on_button_drag_drop (SitDropTarget *dest,
                     const GValue  *value,
                     double         x,
                     double         y,
                     gpointer       user_data)
{
  SitNotebookPage *page;

  page = g_value_get_object (value);
  g_idle_add (remove_in_idle, page);

  return TRUE;
}

static void
action_clicked_cb (SitWidget *button,
                   SitWidget *notebook)
{
  SitWidget *page, *title;

  page = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (page), "Addition");

  title = sit_label_new ("Addition");

  sit_notebook_append_page (SIT_NOTEBOOK (notebook), page, title);
  sit_notebook_set_tab_reorderable (SIT_NOTEBOOK (notebook), page, TRUE);
  sit_notebook_set_tab_detachable (SIT_NOTEBOOK (notebook), page, TRUE);
}

static SitWidget*
create_notebook (const char     **labels,
                 const char      *group,
                 SitPositionType   pos)
{
  SitWidget *notebook, *title, *page, *action_widget;

  notebook = sit_notebook_new ();
  sit_widget_set_vexpand (notebook, TRUE);
  sit_widget_set_hexpand (notebook, TRUE);

  action_widget = sit_button_new_from_icon_name ("list-add-symbolic");
  g_signal_connect (action_widget, "clicked", G_CALLBACK (action_clicked_cb), notebook);
  sit_notebook_set_action_widget (SIT_NOTEBOOK (notebook), action_widget, SIT_PACK_END);

  g_signal_connect (notebook, "create-window",
                    G_CALLBACK (window_creation_function), NULL);

  sit_notebook_set_tab_pos (SIT_NOTEBOOK (notebook), pos);
  sit_notebook_set_scrollable (SIT_NOTEBOOK (notebook), TRUE);
  sit_notebook_set_group_name (SIT_NOTEBOOK (notebook), group);

  while (*labels)
    {
      page = sit_entry_new ();
      sit_editable_set_text (SIT_EDITABLE (page), *labels);

      title = sit_label_new (*labels);

      sit_notebook_append_page (SIT_NOTEBOOK (notebook), page, title);
      sit_notebook_set_tab_reorderable (SIT_NOTEBOOK (notebook), page, TRUE);
      sit_notebook_set_tab_detachable (SIT_NOTEBOOK (notebook), page, TRUE);

      labels++;
    }

  g_signal_connect (SIT_NOTEBOOK (notebook), "page-reordered",
                    G_CALLBACK (on_page_reordered), NULL);
  return notebook;
}

static SitWidget*
create_notebook_non_dragable_content (const char      **labels,
                                      const char       *group,
                                      SitPositionType   pos)
{
  SitWidget *notebook, *title, *page, *action_widget;

  notebook = sit_notebook_new ();
  sit_widget_set_vexpand (notebook, TRUE);
  sit_widget_set_hexpand (notebook, TRUE);

  action_widget = sit_button_new_from_icon_name ("list-add-symbolic");
  g_signal_connect (action_widget, "clicked", G_CALLBACK (action_clicked_cb), notebook);
  sit_notebook_set_action_widget (SIT_NOTEBOOK (notebook), action_widget, SIT_PACK_END);

  g_signal_connect (notebook, "create-window",
                    G_CALLBACK (window_creation_function), NULL);

  sit_notebook_set_tab_pos (SIT_NOTEBOOK (notebook), pos);
  sit_notebook_set_scrollable (SIT_NOTEBOOK (notebook), TRUE);
  sit_notebook_set_group_name (SIT_NOTEBOOK (notebook), group);

  while (*labels)
    {
      SitWidget *button;
      button = sit_button_new_with_label ("example content");
      /* Use SitListBox since it bubbles up motion notify event, which can
       * experience more issues than SitBox. */
      page = sit_list_box_new ();
      sit_box_append (SIT_BOX (page), button);

      button = sit_button_new_with_label ("row 2");
      sit_box_append (SIT_BOX (page), button);

      button = sit_button_new_with_label ("third row");
      sit_box_append (SIT_BOX (page), button);

      title = sit_label_new (*labels);

      sit_notebook_append_page (SIT_NOTEBOOK (notebook), page, title);
      sit_notebook_set_tab_reorderable (SIT_NOTEBOOK (notebook), page, TRUE);
      sit_notebook_set_tab_detachable (SIT_NOTEBOOK (notebook), page, TRUE);

      labels++;
    }

  g_signal_connect (SIT_NOTEBOOK (notebook), "page-reordered",
                    G_CALLBACK (on_page_reordered), NULL);
  return notebook;
}

static SitWidget*
create_notebook_with_notebooks (const char      **labels,
                                const char       *group,
                                SitPositionType   pos)
{
  SitWidget *notebook, *title, *page;

  notebook = sit_notebook_new ();
  g_signal_connect (notebook, "create-window",
                    G_CALLBACK (window_creation_function), NULL);

  sit_notebook_set_tab_pos (SIT_NOTEBOOK (notebook), pos);
  sit_notebook_set_scrollable (SIT_NOTEBOOK (notebook), TRUE);
  sit_notebook_set_group_name (SIT_NOTEBOOK (notebook), group);

  while (*labels)
    {
      page = create_notebook (labels, group, pos);
      sit_notebook_popup_enable (SIT_NOTEBOOK (page));

      title = sit_label_new (*labels);

      sit_notebook_append_page (SIT_NOTEBOOK (notebook), page, title);
      sit_notebook_set_tab_reorderable (SIT_NOTEBOOK (notebook), page, TRUE);
      sit_notebook_set_tab_detachable (SIT_NOTEBOOK (notebook), page, TRUE);

      labels++;
    }

  g_signal_connect (SIT_NOTEBOOK (notebook), "page-reordered",
                    G_CALLBACK (on_page_reordered), NULL);
  return notebook;
}

static SitWidget*
create_trash_button (void)
{
  SitWidget *button;
  SitDropTarget *dest;

  button = sit_button_new_with_mnemonic ("_Delete");

  dest = sit_drop_target_new (SIT_TYPE_NOTEBOOK_PAGE, SIT_ACTION_MOVE);
  g_signal_connect (dest, "drop", G_CALLBACK (on_button_drag_drop), NULL);
  sit_widget_add_controller (button, SIT_EVENT_CONTROLLER (dest));

  return button;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window, *grid;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  grid = sit_grid_new ();

  sit_grid_attach (SIT_GRID (grid),
                   create_notebook_non_dragable_content (tabs1, GROUP_A, SIT_POS_TOP),
                   0, 0, 1, 1);

  sit_grid_attach (SIT_GRID (grid),
                   create_notebook (tabs2, GROUP_B, SIT_POS_BOTTOM),
                   0, 1, 1, 1);

  sit_grid_attach (SIT_GRID (grid),
                   create_notebook (tabs3, GROUP_B, SIT_POS_LEFT),
                   1, 0, 1, 1);

  sit_grid_attach (SIT_GRID (grid),
                   create_notebook_with_notebooks (tabs4, GROUP_A, SIT_POS_RIGHT),
                   1, 1, 1, 1);

  sit_grid_attach (SIT_GRID (grid),
                   create_trash_button (),
                   1, 2, 1, 1);

  sit_window_set_child (SIT_WINDOW (window), grid);
  sit_window_set_default_size (SIT_WINDOW (window), 400, 400);

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
