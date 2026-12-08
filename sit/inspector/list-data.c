/*
 * Copyright (c) 2020 Red Hat, Inc.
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

#include "list-data.h"

#include "sitcolumnview.h"
#include "sittogglebutton.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sitboxlayout.h"
#include "sitorientable.h"
#include "sitnoselection.h"
#include "sitsignallistitemfactory.h"
#include "sitlistitem.h"
#include "window.h"


struct _SitInspectorListData
{
  SitWidget parent_instance;

  SitWidget *box;
  SitWidget *swin;
  GListModel *object;
  SitColumnView *view;
  SitWidget *items_label;
};

struct _SitInspectorListDataClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitInspectorListData, sit_inspector_list_data, SIT_TYPE_WIDGET)

static void
sit_inspector_list_data_init (SitInspectorListData *sl)
{
  sit_widget_init_template (SIT_WIDGET (sl));

  sit_orientable_set_orientation (SIT_ORIENTABLE (sit_widget_get_layout_manager (SIT_WIDGET (sl))),
                                  SIT_ORIENTATION_VERTICAL);
}

void
sit_inspector_list_data_set_object (SitInspectorListData *sl,
                                    GObject              *object)
{
  SitWidget *stack;
  SitStackPage *page;
  char *text;
  SitNoSelection *selection;

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));

  sit_column_view_set_model (sl->view, NULL);
  sl->object = NULL;

  if (!G_IS_LIST_MODEL (object))
    {
      g_object_set (page, "visible", FALSE, NULL);
      return;
    }

  text = g_strdup_printf ("%u items", g_list_model_get_n_items (G_LIST_MODEL (object)));
  sit_label_set_label (SIT_LABEL (sl->items_label), text);
  g_free (text);

  g_object_set (page, "visible", TRUE, NULL);

  sl->object = G_LIST_MODEL (object);
  selection = sit_no_selection_new (g_object_ref (sl->object));
  sit_column_view_set_model (sl->view, SIT_SELECTION_MODEL (selection));
  g_object_unref (selection);
}

static void
setup_object (SitSignalListItemFactory *factory,
              SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (item, label);
}

static void
bind_object (SitSignalListItemFactory *factory,
             SitListItem              *item)
{
  SitWidget *label;
  gpointer obj;
  char *text;

  label = sit_list_item_get_child (item);
  obj = sit_list_item_get_item (item);

  text = g_strdup_printf ("%p", obj);
  sit_label_set_label (SIT_LABEL (label), text);
  g_free (text);
}

static void
setup_type (SitSignalListItemFactory *factory,
            SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (item, label);
}

static void
bind_type (SitSignalListItemFactory *factory,
           SitListItem              *item)
{
  SitWidget *label;
  gpointer obj;

  label = sit_list_item_get_child (item);
  obj = sit_list_item_get_item (item);

  sit_label_set_label (SIT_LABEL (label), G_OBJECT_TYPE_NAME (obj));
}

static void
setup_props (SitSignalListItemFactory *factory,
             SitListItem              *item)
{
  SitWidget *button;

  button = sit_button_new_with_label ("Properties");
  sit_widget_add_css_class (button, "cell");
  sit_widget_set_halign (button, SIT_ALIGN_START);
  sit_list_item_set_child (item, button);
}

static void
object_properties (SitWidget   *button,
                   SitListItem *item)
{
  SitInspectorWindow *iw;
  GObject *obj;
  guint pos;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (button, SIT_TYPE_INSPECTOR_WINDOW));

  obj = sit_list_item_get_item (item);
  pos = sit_list_item_get_position (item);
  sit_inspector_window_push_object (iw, obj, CHILD_KIND_LISTITEM, pos);
}

static void
bind_props (SitSignalListItemFactory *factory,
            SitListItem              *item,
            SitInspectorListData     *sl)
{
  g_signal_connect (sit_list_item_get_child (item), "clicked",
                    G_CALLBACK (object_properties), item);
}

static void
unbind_props (SitSignalListItemFactory *factory,
              SitListItem              *item)
{
  g_signal_handlers_disconnect_by_func (sit_list_item_get_child (item), object_properties, item);
}

static void
dispose (GObject *object)
{
  SitInspectorListData *sl = SIT_INSPECTOR_LIST_DATA (object);

  sit_widget_dispose_template (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_LIST_DATA);

  G_OBJECT_CLASS (sit_inspector_list_data_parent_class)->dispose (object);
}

static void
sit_inspector_list_data_class_init (SitInspectorListDataClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/list-data.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorListData, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorListData, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorListData, view);
  sit_widget_class_bind_template_child (widget_class, SitInspectorListData, items_label);

  sit_widget_class_bind_template_callback (widget_class, setup_object);
  sit_widget_class_bind_template_callback (widget_class, bind_object);
  sit_widget_class_bind_template_callback (widget_class, setup_type);
  sit_widget_class_bind_template_callback (widget_class, bind_type);
  sit_widget_class_bind_template_callback (widget_class, setup_props);
  sit_widget_class_bind_template_callback (widget_class, bind_props);
  sit_widget_class_bind_template_callback (widget_class, unbind_props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
}

// vim: set et sw=2 ts=2:
