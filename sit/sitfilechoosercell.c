/*
 * Copyright © 2022 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitfilechoosercellprivate.h"

#include "sitprivate.h"
#include "sitbinlayout.h"
#include "sitdragsource.h"
#include "sitgestureclick.h"
#include "sitgesturelongpress.h"
#include "siticontheme.h"
#include "sitlistitem.h"
#include "sitselectionmodel.h"
#include "sitfilechooserutils.h"
#include "sitfilechooserwidgetprivate.h"

struct _SitFileChooserCell
{
  SitWidget parent_instance;

  GFileInfo *item;
  SitListItem *list_item;
};

struct _SitFileChooserCellClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitFileChooserCell, sit_file_chooser_cell, SIT_TYPE_WIDGET)

enum
{
  PROP_POSITION = 1,
  PROP_ITEM,
  PROP_LIST_ITEM,
};

#define ICON_SIZE 16

static void
popup_menu (SitFileChooserCell *self,
            double              x,
            double              y)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitWidget *impl;
  graphene_point_t p;

  sit_widget_activate_action (SIT_WIDGET (self), "listitem.select", "(bb)", FALSE, FALSE);

  impl = sit_widget_get_ancestor (widget, SIT_TYPE_FILE_CHOOSER_WIDGET);

  if (!sit_widget_compute_point (widget, SIT_WIDGET (impl),
                                 &GRAPHENE_POINT_INIT (x, y), &p))
    return;

  if (self->list_item)
    sit_widget_activate_action (widget, "item.popup-file-list-menu",
                                "(udd)", sit_list_item_get_position (self->list_item), p.x, p.y);
}

static void
file_chooser_cell_clicked (SitEventController *controller,
                           int                 n_press,
                           double              x,
                           double              y)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitFileChooserCell *self = SIT_FILE_CHOOSER_CELL (widget);

  sit_gesture_set_state (SIT_GESTURE (controller), SIT_EVENT_SEQUENCE_CLAIMED);
  popup_menu (self, x, y);
}

static void
file_chooser_cell_long_pressed (SitEventController *controller,
                                double              x,
                                double              y)
{
  SitWidget *widget = sit_event_controller_get_widget (controller);
  SitFileChooserCell *self = SIT_FILE_CHOOSER_CELL (widget);

  sit_gesture_set_state (SIT_GESTURE (controller), SIT_EVENT_SEQUENCE_CLAIMED);
  popup_menu (self, x, y);
}

static SitContentProvider *
drag_prepare_cb (SitDragSource *source,
                 double         x,
                 double         y,
                 gpointer       user_data)
{
  SitContentProvider *provider;
  GSList *selection;
  SitFileChooserWidget *impl;
  SitIconTheme *icon_theme;
  GIcon *icon;
  int scale;
  SitIconPaintable *paintable;
  SitFileChooserCell *self = user_data;

  impl = SIT_FILE_CHOOSER_WIDGET (sit_widget_get_ancestor (SIT_WIDGET (self),
                                                           SIT_TYPE_FILE_CHOOSER_WIDGET));

  if (self->list_item && !sit_list_item_get_selected (self->list_item))
    {
      sit_widget_activate_action (SIT_WIDGET (self), "listitem.select", "(bb)", FALSE, FALSE);
    }

  selection = sit_file_chooser_widget_get_selected_files (impl);
  if (!selection)
    return NULL;

  scale = sit_widget_get_scale_factor (SIT_WIDGET (self));
  icon_theme = sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (self)));

  icon = _sit_file_info_get_icon (self->item, ICON_SIZE, scale, icon_theme);

  paintable = sit_icon_theme_lookup_by_gicon (icon_theme,icon, ICON_SIZE, scale, SIT_TEXT_DIR_NONE, 0);

  sit_drag_source_set_icon (source, SIT_PAINTABLE (paintable), x, y);

  provider = sit_content_provider_new_typed (SIT_TYPE_FILE_LIST, selection);
  g_slist_free_full (selection, g_object_unref);
  g_object_unref (paintable);
  g_object_unref (icon);

  return provider;
}

static void
sit_file_chooser_cell_init (SitFileChooserCell *self)
{
  SitGesture *gesture;
  SitDragSource *drag_source;

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), SIT_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (file_chooser_cell_clicked), NULL);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));

  gesture = sit_gesture_long_press_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), TRUE);
  g_signal_connect (gesture, "pressed", G_CALLBACK (file_chooser_cell_long_pressed), NULL);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));

  drag_source = sit_drag_source_new ();
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (drag_source));
  g_signal_connect (drag_source, "prepare", G_CALLBACK (drag_prepare_cb), self);
}

static void
sit_file_chooser_cell_dispose (GObject *object)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (object))))
    sit_widget_unparent (child);

  G_OBJECT_CLASS (sit_file_chooser_cell_parent_class)->dispose (object);
}

static gboolean
get_selectable (SitFileChooserCell *self)
{
  if (self->item)
    return g_file_info_get_attribute_boolean (self->item, "filechooser::selectable");

  return TRUE;
}

static void
sit_file_chooser_cell_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitFileChooserCell *self = SIT_FILE_CHOOSER_CELL (object);

  switch (prop_id)
    {
    case PROP_ITEM:
      self->item = g_value_get_object (value);

      if (get_selectable (self))
        sit_widget_remove_css_class (SIT_WIDGET (self), "dim-label");
      else
        sit_widget_add_css_class (SIT_WIDGET (self), "dim-label");

      break;

    case PROP_LIST_ITEM:
      self->list_item = g_value_get_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_file_chooser_cell_get_property (GObject    *object,
                                    guint       prop_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  SitFileChooserCell *self = SIT_FILE_CHOOSER_CELL (object);

  switch (prop_id)
    {
    case PROP_ITEM:
      g_value_set_object (value, self->item);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}


static void
sit_file_chooser_cell_class_init (SitFileChooserCellClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_file_chooser_cell_dispose;
  object_class->set_property = sit_file_chooser_cell_set_property;
  object_class->get_property = sit_file_chooser_cell_get_property;

  g_object_class_install_property (object_class, PROP_ITEM,
                                   g_param_spec_object ("item", NULL, NULL,
                                                        G_TYPE_FILE_INFO,
                                                        SIT_PARAM_READWRITE));

  g_object_class_install_property (object_class, PROP_LIST_ITEM,
                                   g_param_spec_object ("list-item", NULL, NULL,
                                                        SIT_TYPE_LIST_ITEM,
                                                        SIT_PARAM_WRITABLE));

  sit_widget_class_set_css_name (widget_class, I_("filelistcell"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

SitFileChooserCell *
sit_file_chooser_cell_new (void)
{
  return g_object_new (SIT_TYPE_FILE_CHOOSER_CELL, NULL);
}
