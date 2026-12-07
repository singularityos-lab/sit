/*
 * Copyright (c) 2014 Red Hat, Inc.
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

#include "controllers.h"

#include "sitbinlayout.h"
#include "sitdropdown.h"
#include "sitbox.h"
#include "sitcustomsorter.h"
#include "sitgesture.h"
#include "sitlabel.h"
#include "sitscrolledwindow.h"
#include "sitsortlistmodel.h"
#include "sitstack.h"
#include "sitwidgetprivate.h"
#include "window.h"
#include "sitsignallistitemfactory.h"
#include "sitcolumnview.h"
#include "sitcolumnviewcolumn.h"
#include "sitlistitem.h"
#include "sitnoselection.h"

struct _SitInspectorControllers
{
  SitWidget parent_instance;

  SitWidget *view;
};

struct _SitInspectorControllersClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitInspectorControllers, sit_inspector_controllers, SIT_TYPE_WIDGET)

static void
row_activated (SitColumnView           *view,
               guint                    position,
               SitInspectorControllers *self)
{
  SitInspectorWindow *iw;
  GListModel *model;
  GObject *controller;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (self), SIT_TYPE_INSPECTOR_WINDOW));

  model = G_LIST_MODEL (sit_column_view_get_model (view));
  controller = g_list_model_get_item (model, position);
  sit_inspector_window_push_object (iw, controller, CHILD_KIND_CONTROLLER, 0);
  g_object_unref (controller);
}

static void
setup_row (SitSignalListItemFactory *factory,
           SitListItem              *list_item,
           gpointer                  data)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (label), 0);
  sit_list_item_set_child (list_item, label);
}

static void
bind_type (SitSignalListItemFactory *factory,
           SitListItem              *list_item,
           gpointer                  data)
{
  SitWidget *label;
  SitEventController *controller;

  label = sit_list_item_get_child (list_item);
  controller = sit_list_item_get_item (list_item);

  sit_label_set_label (SIT_LABEL (label), G_OBJECT_TYPE_NAME (controller));
}

static void
bind_name (SitSignalListItemFactory *factory,
           SitListItem              *list_item,
           gpointer                  data)
{
  SitWidget *label;
  SitEventController *controller;

  label = sit_list_item_get_child (list_item);
  controller = sit_list_item_get_item (list_item);

  sit_label_set_label (SIT_LABEL (label), sit_event_controller_get_name (controller));
}

static void
bind_phase (SitSignalListItemFactory *factory,
            SitListItem              *list_item,
            gpointer                  data)
{
  SitWidget *label;
  SitEventController *controller;
  const char *name;

  label = sit_list_item_get_child (list_item);
  controller = sit_list_item_get_item (list_item);

  switch (sit_event_controller_get_propagation_phase (controller))
    {
    case SIT_PHASE_NONE:
      name = C_("event phase", "None");
      break;
    case SIT_PHASE_CAPTURE:
      name = C_("event phase", "Capture");
      break;
    case SIT_PHASE_BUBBLE:
      name = C_("event phase", "Bubble");
      break;
    case SIT_PHASE_TARGET:
      name = C_("event phase", "Target");
      break;
    default:
      g_assert_not_reached ();
    }

  sit_label_set_label (SIT_LABEL (label), name);
}

static void
bind_limit (SitSignalListItemFactory *factory,
            SitListItem              *list_item,
            gpointer                  data)
{
  SitWidget *label;
  SitEventController *controller;

  label = sit_list_item_get_child (list_item);
  controller = sit_list_item_get_item (list_item);

  if (sit_event_controller_get_propagation_limit (controller) == SIT_LIMIT_SAME_NATIVE)
    sit_label_set_label (SIT_LABEL (label), C_("propagation limit", "Native"));
  else
    sit_label_set_label (SIT_LABEL (label), "");
}

static void
sit_inspector_controllers_init (SitInspectorControllers *self)
{
  SitWidget *sw;
  SitListItemFactory *factory;
  SitColumnViewColumn *column;

  sw = sit_scrolled_window_new ();

  self->view = sit_column_view_new (NULL);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_type), NULL);

  column = sit_column_view_column_new ("Type", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_name), NULL);

  column = sit_column_view_column_new ("Name", factory);
  sit_column_view_column_set_expand (column, TRUE);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_phase), NULL);

  column = sit_column_view_column_new ("Phase", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_limit), NULL);

  column = sit_column_view_column_new ("Limit", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  g_signal_connect (self->view, "activate", G_CALLBACK (row_activated), self);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), self->view);

  sit_widget_set_parent (sw, SIT_WIDGET (self));
}

static int
compare_phases (SitPropagationPhase first,
                SitPropagationPhase second)
{
  int priorities[] = {
    [SIT_PHASE_NONE] = 0,
    [SIT_PHASE_CAPTURE] = 1,
    [SIT_PHASE_BUBBLE] = 3,
    [SIT_PHASE_TARGET] = 2
  };

  return priorities[first] - priorities[second];
}

static int
compare_controllers (gconstpointer _first,
                     gconstpointer _second,
                     gpointer      unused)
{
  SitEventController *first = SIT_EVENT_CONTROLLER (_first);
  SitEventController *second = SIT_EVENT_CONTROLLER (_second);
  SitPropagationPhase first_phase, second_phase;
  SitWidget *first_widget, *second_widget;
  int result;

  
  first_phase = sit_event_controller_get_propagation_phase (first);
  second_phase = sit_event_controller_get_propagation_phase (second);
  result = compare_phases (first_phase, second_phase);
  if (result != 0)
    return result;

  first_widget = sit_event_controller_get_widget (first);
  second_widget = sit_event_controller_get_widget (second);
  if (first_widget == second_widget)
    return 0;

  if (sit_widget_is_ancestor (first_widget, second_widget))
    result = -1;
  else
    result = 1;

  if (first_phase == SIT_PHASE_BUBBLE)
    result = -result;

  return result;
}

void
sit_inspector_controllers_set_object (SitInspectorControllers *self,
                                      GObject                 *object)
{
  SitWidget *stack;
  SitStackPage *page;
  GListModel *model;
  SitSortListModel *sort_model;
  SitSorter *sorter;
  SitNoSelection *no_selection;

  stack = sit_widget_get_parent (SIT_WIDGET (self));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (self));

  if (!SIT_IS_WIDGET (object))
    {
      sit_column_view_set_model (SIT_COLUMN_VIEW (self->view), NULL);
      g_object_set (page, "visible", FALSE, NULL);
      return;
    }

  g_object_set (page, "visible", TRUE, NULL);

  model = sit_widget_observe_controllers (SIT_WIDGET (object));
  sorter = SIT_SORTER (sit_custom_sorter_new (compare_controllers, NULL, NULL));
  sort_model = sit_sort_list_model_new (model, sorter);
  no_selection = sit_no_selection_new (G_LIST_MODEL (sort_model));

  sit_column_view_set_model (SIT_COLUMN_VIEW (self->view), SIT_SELECTION_MODEL (no_selection));

  g_object_unref (no_selection);
}

static void
sit_inspector_controllers_dispose (GObject *object)
{
  SitInspectorControllers *self = SIT_INSPECTOR_CONTROLLERS (object);

  sit_widget_unparent (sit_widget_get_first_child (SIT_WIDGET (self)));

  G_OBJECT_CLASS (sit_inspector_controllers_parent_class)->dispose (object);
}

static void
sit_inspector_controllers_class_init (SitInspectorControllersClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_inspector_controllers_dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

// vim: set et sw=2 ts=2:
