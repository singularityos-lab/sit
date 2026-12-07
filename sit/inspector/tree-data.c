/*
 * Copyright (c) 2014, 2020 Red Hat, Inc.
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

#include "config.h"
#include <glib/gi18n-lib.h>

#include "tree-data.h"

#include "object-tree.h"

#include "deprecated/sittreeview.h"
#include "deprecated/sitcellrenderertext.h"
#include "sittogglebutton.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sitboxlayout.h"
#include "sitorientable.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

struct _SitInspectorTreeData
{
  SitWidget parent_instance;

  SitWidget *box;
  SitWidget *swin;
  SitTreeModel *object;
  SitTreeModel *types;
  SitTreeView *view;
  SitWidget *object_title;
  gboolean show_data;
};

typedef struct _SitInspectorTreeDataClass SitInspectorTreeDataClass;
struct _SitInspectorTreeDataClass
{
  SitWidgetClass parent_class;
};


G_DEFINE_TYPE (SitInspectorTreeData, sit_inspector_tree_data, SIT_TYPE_WIDGET)

static void
sit_inspector_tree_data_init (SitInspectorTreeData *sl)
{
  sit_widget_init_template (SIT_WIDGET (sl));

  sit_orientable_set_orientation (SIT_ORIENTABLE (sit_widget_get_layout_manager (SIT_WIDGET (sl))),
                                  SIT_ORIENTATION_VERTICAL);
}

static void
cell_data_func (SitTreeViewColumn *col,
                SitCellRenderer   *cell,
                SitTreeModel      *model,
                SitTreeIter       *iter,
                gpointer           data)
{
  int num;
  GValue gvalue = { 0, };
  char *value;

  num = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (col), "num"));
  sit_tree_model_get_value (model, iter, num, &gvalue);
  value = g_strdup_value_contents (&gvalue);
  g_object_set (cell, "text", value ? value : "", NULL);
  g_free (value);
  g_value_unset (&gvalue);
}

static void
add_columns (SitInspectorTreeData *sl)
{
  int n_columns;
  SitCellRenderer *cell;
  GType type;
  char *title;
  SitTreeViewColumn *col;
  int i;

  n_columns = sit_tree_model_get_n_columns (sl->object);
  for (i = 0; i < n_columns; i++)
    {
      cell = sit_cell_renderer_text_new ();
      type = sit_tree_model_get_column_type (sl->object, i);
      title = g_strdup_printf ("%d: %s", i, g_type_name (type));
      col = sit_tree_view_column_new_with_attributes (title, cell, NULL);
      g_object_set_data (G_OBJECT (col), "num", GINT_TO_POINTER (i));
      sit_tree_view_column_set_cell_data_func (col, cell, cell_data_func, sl, NULL);
      sit_tree_view_append_column (sl->view, col);
      g_free (title);
    }
}

static void
show_types (SitInspectorTreeData *sl)
{
  sit_tree_view_set_model (sl->view, NULL);
  sl->show_data = FALSE;
}

static void
show_data (SitInspectorTreeData *sl)
{
  sit_tree_view_set_model (sl->view, sl->object);
  sl->show_data = TRUE;
}

static void
clear_view (SitInspectorTreeData *sl)
{
  sit_tree_view_set_model (sl->view, NULL);
  while (sit_tree_view_get_n_columns (sl->view) > 0)
    sit_tree_view_remove_column (sl->view,
                                 sit_tree_view_get_column (sl->view, 0));
}

void
sit_inspector_tree_data_set_object (SitInspectorTreeData *sl,
                                    GObject              *object)
{
  SitWidget *stack;
  SitStackPage *page;
  char *title;

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));

  clear_view (sl);
  sl->object = NULL;
  sl->show_data = FALSE;

  if (!SIT_IS_TREE_MODEL (object))
    {
      g_object_set (page, "visible", FALSE, NULL);
      return;
    }

  title = sit_inspector_get_object_title (object);
  sit_label_set_label (SIT_LABEL (sl->object_title), title);
  g_free (title);

  g_object_set (page, "visible", TRUE, NULL);

  sl->object = SIT_TREE_MODEL (object);
  add_columns (sl);
  show_types (sl);
}

static void
toggle_show (SitToggleButton      *button,
             SitInspectorTreeData *sl)
{
  if (sit_toggle_button_get_active (button) == sl->show_data)
    return;

  if (sit_toggle_button_get_active (button))
    show_data (sl);
  else
    show_types (sl);
}

static void
dispose (GObject *object)
{
  SitInspectorTreeData *sl = SIT_INSPECTOR_TREE_DATA (object);

  sit_widget_dispose_template (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_TREE_DATA);

  G_OBJECT_CLASS (sit_inspector_tree_data_parent_class)->dispose (object);
}

static void
sit_inspector_tree_data_class_init (SitInspectorTreeDataClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/tree-data.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorTreeData, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorTreeData, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorTreeData, view);
  sit_widget_class_bind_template_child (widget_class, SitInspectorTreeData, object_title);
  sit_widget_class_bind_template_callback (widget_class, toggle_show);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
}

// vim: set et sw=2 ts=2:
