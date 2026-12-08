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

#include "shortcuts.h"
#include "sitlabel.h"
#include "sitsizegroup.h"
#include "sitstack.h"
#include "sitshortcut.h"
#include "sitshortcuttrigger.h"
#include "sitshortcutcontroller.h"
#include "sitsignallistitemfactory.h"
#include "sitlistitem.h"
#include "sitcolumnview.h"
#include "sitcolumnviewcolumn.h"
#include "sitscrolledwindow.h"
#include "sitnoselection.h"
#include "sitbinlayout.h"


struct _SitInspectorShortcuts
{
  SitWidget parent;

  SitWidget *view;
};

G_DEFINE_TYPE (SitInspectorShortcuts, sit_inspector_shortcuts, SIT_TYPE_WIDGET)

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
bind_trigger (SitSignalListItemFactory *factory,
              SitListItem              *list_item,
              gpointer                  data)
{
  SitWidget *label;
  SitShortcut *shortcut;
  SitShortcutTrigger *trigger;
  char *str;

  label = sit_list_item_get_child (list_item);
  shortcut = sit_list_item_get_item (list_item);
  trigger = sit_shortcut_get_trigger (shortcut);
  str = sit_shortcut_trigger_to_label (trigger, sit_widget_get_display (label));
  sit_label_set_label (SIT_LABEL (label), str);
  g_free (str);
}

static void
bind_action (SitSignalListItemFactory *factory,
             SitListItem              *list_item,
             gpointer                  data)
{
  SitWidget *label;
  SitShortcut *shortcut;
  SitShortcutAction *action;
  char *str;

  label = sit_list_item_get_child (list_item);
  shortcut = sit_list_item_get_item (list_item);
  action = sit_shortcut_get_action (shortcut);
  str = sit_shortcut_action_to_string (action);
  sit_label_set_label (SIT_LABEL (label), str);
  g_free (str);
}

static void
sit_inspector_shortcuts_init (SitInspectorShortcuts *self)
{
  SitWidget *sw;
  SitListItemFactory *factory;
  SitColumnViewColumn *column;

  sw = sit_scrolled_window_new ();

  self->view = sit_column_view_new (NULL);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_trigger), NULL);

  column = sit_column_view_column_new ("Trigger", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_action), NULL);

  column = sit_column_view_column_new ("Action", factory);
  sit_column_view_append_column (SIT_COLUMN_VIEW (self->view), column);
  g_object_unref (column);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), self->view);

  sit_widget_set_parent (sw, SIT_WIDGET (self));
}

void
sit_inspector_shortcuts_set_object (SitInspectorShortcuts *self,
                                    GObject               *object)
{
  SitWidget *stack;
  SitStackPage *page;
  SitNoSelection *no_selection;

  stack = sit_widget_get_parent (SIT_WIDGET (self));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (self));

  if (!SIT_IS_SHORTCUT_CONTROLLER (object))
    {
      sit_column_view_set_model (SIT_COLUMN_VIEW (self->view), NULL);
      g_object_set (page, "visible", FALSE, NULL);
      return;
    }

  g_object_set (page, "visible", TRUE, NULL);

  no_selection = sit_no_selection_new (g_object_ref (G_LIST_MODEL (object)));
  sit_column_view_set_model (SIT_COLUMN_VIEW (self->view), SIT_SELECTION_MODEL (no_selection));
  g_object_unref (no_selection);
}

static void
dispose (GObject *object)
{
  SitInspectorShortcuts *self = SIT_INSPECTOR_SHORTCUTS (object);

  sit_widget_unparent (sit_widget_get_first_child (SIT_WIDGET (self)));

  G_OBJECT_CLASS (sit_inspector_shortcuts_parent_class)->dispose (object);
}

static void
sit_inspector_shortcuts_class_init (SitInspectorShortcutsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}
