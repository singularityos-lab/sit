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

#include "size-groups.h"

#include "highlightoverlay.h"
#include "window.h"

#include "sitbinlayout.h"
#include "sitbox.h"
#include "sitdropdown.h"
#include "sitframe.h"
#include "sitlabel.h"
#include "sitlistbox.h"
#include "sitsizegroup.h"
#include "sitswitch.h"
#include "sitwidgetprivate.h"
#include "sitstack.h"
#include "sitstringlist.h"
#include "sitscrolledwindow.h"


typedef struct {
  SitListBoxRow parent;
  SitInspectorOverlay *highlight;
  SitWidget *widget;
} SizeGroupRow;

typedef struct {
  SitListBoxRowClass parent;
} SizeGroupRowClass;

enum {
  PROP_WIDGET = 1,
  LAST_PROPERTY
};

GParamSpec *properties[LAST_PROPERTY] = { NULL };

GType size_group_row_get_type (void);

G_DEFINE_TYPE (SizeGroupRow, size_group_row, SIT_TYPE_LIST_BOX_ROW)

static void
size_group_row_init (SizeGroupRow *row)
{
}

static void
size_group_row_get_property (GObject    *object,
                             guint       property_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  SizeGroupRow *row = (SizeGroupRow*)object;

  switch (property_id)
    {
    case PROP_WIDGET:
      g_value_set_pointer (value, row->widget);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
size_group_row_widget_destroyed (SitWidget *widget, SizeGroupRow *row)
{
  SitWidget *parent;

  parent = sit_widget_get_parent (SIT_WIDGET (row));
  if (parent)
    sit_box_remove (SIT_BOX (parent), SIT_WIDGET (row));
}

static void
set_widget (SizeGroupRow *row, SitWidget *widget)
{
  if (row->widget)
    g_signal_handlers_disconnect_by_func (row->widget,
                                          size_group_row_widget_destroyed, row);

  row->widget = widget;

  if (row->widget)
    g_signal_connect (row->widget, "destroy",
                      G_CALLBACK (size_group_row_widget_destroyed), row);
}

static void
size_group_row_set_property (GObject      *object,
                             guint         property_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SizeGroupRow *row = (SizeGroupRow*)object;

  switch (property_id)
    {
    case PROP_WIDGET:
      set_widget (row, g_value_get_pointer (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}
static void
size_group_row_finalize (GObject *object)
{
  SizeGroupRow *row = (SizeGroupRow *)object;

  set_widget (row, NULL);

  G_OBJECT_CLASS (size_group_row_parent_class)->finalize (object);
}

static void
size_group_state_flags_changed (SitWidget     *widget,
                                SitStateFlags  old_state)
{
  SizeGroupRow *row = (SizeGroupRow*)widget;
  SitStateFlags state;

  if (!row->widget)
    return;

  state = sit_widget_get_state_flags (widget);
  if ((state & SIT_STATE_FLAG_PRELIGHT) != (old_state & SIT_STATE_FLAG_PRELIGHT))
    {
      SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (sit_widget_get_root (widget));

      if (state & SIT_STATE_FLAG_PRELIGHT)
        {
          row->highlight = sit_highlight_overlay_new (row->widget);
          sit_inspector_window_add_overlay (iw, row->highlight);
        }
      else
        {
          sit_inspector_window_remove_overlay (iw, row->highlight);
          g_clear_object (&row->highlight);
        }
    }
}

static void
size_group_row_class_init (SizeGroupRowClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->finalize = size_group_row_finalize;
  object_class->get_property = size_group_row_get_property;
  object_class->set_property = size_group_row_set_property;

  widget_class->state_flags_changed = size_group_state_flags_changed;

  properties[PROP_WIDGET] =
    g_param_spec_pointer ("widget", NULL, NULL, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROPERTY, properties);

}

G_DEFINE_TYPE (SitInspectorSizeGroups, sit_inspector_size_groups, SIT_TYPE_WIDGET)

static void
clear_view (SitInspectorSizeGroups *sl)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (sl->groups))))
    sit_box_remove (SIT_BOX (sl->groups), child);
}

static void
add_widget (SitInspectorSizeGroups *sl,
            SitListBox             *listbox,
            SitWidget              *widget)
{
  SitWidget *row;
  SitWidget *label;
  char *text;

  row = g_object_new (size_group_row_get_type (), "widget", widget, NULL);
  text = g_strdup_printf ("%p (%s)", widget, g_type_name_from_instance ((GTypeInstance*)widget));
  label = sit_label_new (text);
  g_free (text);
  sit_widget_set_margin_start (label, 10);
  sit_widget_set_margin_end (label, 10);
  sit_widget_set_margin_top (label, 10);
  sit_widget_set_margin_bottom (label, 10);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), label);
  sit_list_box_insert (listbox, row, -1);
}

static void
add_size_group (SitInspectorSizeGroups *sl,
                SitSizeGroup           *group)
{
  SitWidget *frame, *box, *box2;
  SitWidget *label, *dropdown;
  GSList *widgets, *l;
  SitWidget *listbox;
  const char *modes[5];

  modes[0] = C_("sizegroup mode", "None");
  modes[1] = C_("sizegroup mode", "Horizontal");
  modes[2] = C_("sizegroup mode", "Vertical");
  modes[3] = C_("sizegroup mode", "Both");
  modes[4] = NULL;

  frame = sit_frame_new (NULL);
  sit_box_append (SIT_BOX (sl->groups), frame);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_add_css_class (box, "view");
  sit_frame_set_child (SIT_FRAME (frame), box);

  box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), box2);

  label = sit_label_new (_("Mode"));
  sit_widget_set_margin_start (label, 10);
  sit_widget_set_margin_end (label, 10);
  sit_widget_set_margin_top (label, 10);
  sit_widget_set_margin_bottom (label, 10);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_box_append (SIT_BOX (box2), label);

  dropdown = sit_drop_down_new_from_strings (modes);
  g_object_set (dropdown,
                "margin-start", 10,
                "margin-end", 10,
                "margin-top", 10,
                "margin-bottom", 10,
                NULL);
  sit_widget_set_halign (dropdown, SIT_ALIGN_END);
  sit_widget_set_valign (dropdown, SIT_ALIGN_BASELINE_FILL);
  g_object_bind_property (group, "mode",
                          dropdown, "selected",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
  sit_box_append (SIT_BOX (box2), dropdown);

  listbox = sit_list_box_new ();
  sit_box_append (SIT_BOX (box), listbox);
  sit_list_box_set_selection_mode (SIT_LIST_BOX (listbox), SIT_SELECTION_NONE);

  widgets = sit_size_group_get_widgets (group);
  for (l = widgets; l; l = l->next)
    add_widget (sl, SIT_LIST_BOX (listbox), SIT_WIDGET (l->data));
}

void
sit_inspector_size_groups_set_object (SitInspectorSizeGroups *sl,
                                      GObject                *object)
{
  GSList *groups, *l;
  SitWidget *stack;
  SitStackPage *page;

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));

  g_object_set (page, "visible", FALSE, NULL);

  clear_view (sl);

  if (!SIT_IS_WIDGET (object))
    return;

  groups = _sit_widget_get_sizegroups (SIT_WIDGET (object));
  if (groups)
    g_object_set (page, "visible", TRUE, NULL);
  for (l = groups; l; l = l->next)
    {
      SitSizeGroup *group = l->data;
      add_size_group (sl, group);
    }
}

static void
sit_inspector_size_groups_init (SitInspectorSizeGroups *sl)
{
  sl->sw = sit_scrolled_window_new ();
  sit_widget_set_parent (sl->sw, SIT_WIDGET (sl));
  sl->groups = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  g_object_set (sl->groups,
                "margin-start", 60,
                "margin-end", 60,
                "margin-top", 30,
                "margin-bottom", 30,
                NULL);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sl->sw), sl->groups);
}

static void
sit_inspector_size_groups_dispose (GObject *object)
{
  SitInspectorSizeGroups *sl = SIT_INSPECTOR_SIZE_GROUPS (object);

  g_clear_pointer (&sl->sw, sit_widget_unparent);

  G_OBJECT_CLASS (sit_inspector_size_groups_parent_class)->dispose (object);
}

static void
sit_inspector_size_groups_class_init (SitInspectorSizeGroupsClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = sit_inspector_size_groups_dispose;

  sit_widget_class_set_layout_manager_type (SIT_WIDGET_CLASS (klass), SIT_TYPE_BIN_LAYOUT);
}

// vim: set et sw=2 ts=2:
