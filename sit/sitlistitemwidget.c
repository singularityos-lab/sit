/*
 * Copyright © 2018 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitlistitemwidgetprivate.h"

#include "sitbinlayout.h"
#include "siteventcontrollermotion.h"
#include "sitgestureclick.h"
#include "sitlistitemfactoryprivate.h"
#include "sitlistitemprivate.h"
#include "sitlistbaseprivate.h"
#include "sitwidget.h"
#include "sitwidgetprivate.h"

G_DEFINE_TYPE (SitListItemWidget, sit_list_item_widget, SIT_TYPE_LIST_FACTORY_WIDGET)

static gboolean
sit_list_item_widget_focus (SitWidget        *widget,
                            SitDirectionType  direction)
{
  SitWidget *child = sit_widget_get_first_child (widget);
  SitWidget *focus_child = sit_widget_get_focus_child (widget);

  if (focus_child)
    {
      /* focus is in the child */
      if (sit_widget_child_focus (focus_child, direction))
        return TRUE;
      else if (direction == SIT_DIR_TAB_BACKWARD)
        return sit_widget_grab_focus_self (widget);
      else
        return FALSE;
    }
  else if (sit_widget_is_focus (widget))
    {
      /* The widget has focus */
      if (direction == SIT_DIR_TAB_FORWARD)
        {
          if (child)
            return sit_widget_child_focus (child, direction);
        }

      return FALSE;
    }
  else
    {
      /* focus coming in from the outside */
      if (direction == SIT_DIR_TAB_BACKWARD)
        {
          if (child &&
              sit_widget_child_focus (child, direction))
            return TRUE;

          return sit_widget_grab_focus_self (widget);
        }
      else
        {
          if (sit_widget_grab_focus_self (widget))
            return TRUE;

          if (child &&
              sit_widget_child_focus (child, direction))
            return TRUE;

          return FALSE;
        }
    }
}

static gboolean
sit_list_item_widget_grab_focus (SitWidget *widget)
{
  SitWidget *child;

  if (SIT_WIDGET_CLASS (sit_list_item_widget_parent_class)->grab_focus (widget))
    return TRUE;

  child = sit_widget_get_first_child (widget);
  if (child && sit_widget_grab_focus (child))
    return TRUE;

  return FALSE;
}

static gpointer
sit_list_item_widget_create_object (SitListFactoryWidget *fw)
{
  return sit_list_item_new ();
}

static void
sit_list_item_widget_setup_object (SitListFactoryWidget *fw,
                                   gpointer              object)
{
  SitListItemWidget *self = SIT_LIST_ITEM_WIDGET (fw);
  SitListItem *list_item = object;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_list_item_widget_parent_class)->setup_object (fw, object);

  list_item->owner = self;

  sit_list_item_widget_set_child (self, list_item->child);

  sit_list_factory_widget_set_activatable (fw, list_item->activatable);
  sit_list_factory_widget_set_selectable (fw, list_item->selectable);
  sit_widget_set_focusable (SIT_WIDGET (self), list_item->focusable);

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, list_item->accessible_label,
                                  SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, list_item->accessible_description,
                                  -1);

  sit_list_item_do_notify (list_item,
                           sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                           sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                           sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));
}

static void
sit_list_item_widget_teardown_object (SitListFactoryWidget *fw,
                                      gpointer              object)
{
  SitListItemWidget *self = SIT_LIST_ITEM_WIDGET (fw);
  SitListItem *list_item = object;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_list_item_widget_parent_class)->teardown_object (fw, object);

  list_item->owner = NULL;

  sit_list_item_widget_set_child (self, NULL);

  sit_list_factory_widget_set_activatable (fw, FALSE);
  sit_list_factory_widget_set_selectable (fw, FALSE);
  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  sit_accessible_reset_property (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_PROPERTY_LABEL);
  sit_accessible_reset_property (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_PROPERTY_DESCRIPTION);

  sit_list_item_do_notify (list_item,
                           sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                           sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                           sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));

  /* FIXME: This is technically not correct, the child is user code, isn't it? */
  sit_list_item_set_child (list_item, NULL);
}

static void
sit_list_item_widget_update_object (SitListFactoryWidget *fw,
                                    gpointer              object,
                                    guint                 position,
                                    gpointer              item,
                                    gboolean              selected)
{
  SitListItemWidget *self = SIT_LIST_ITEM_WIDGET (fw);
  SitListItemBase *base = SIT_LIST_ITEM_BASE (self);
  SitListItem *list_item = object;
  /* Track notify manually instead of freeze/thaw_notify for performance reasons. */
  gboolean notify_item = FALSE, notify_position = FALSE, notify_selected = FALSE;

  /* FIXME: It's kinda evil to notify external objects from here... */
  notify_item = sit_list_item_base_get_item (base) != item;
  notify_position = sit_list_item_base_get_position (base) != position;
  notify_selected = sit_list_item_base_get_selected (base) != selected;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_list_item_widget_parent_class)->update_object (fw,
                                                                                    object,
                                                                                    position,
                                                                                    item,
                                                                                    selected);

  if (list_item)
    sit_list_item_do_notify (list_item, notify_item, notify_position, notify_selected);
}

static void
sit_list_item_widget_class_init (SitListItemWidgetClass *klass)
{
  SitListFactoryWidgetClass *factory_class = SIT_LIST_FACTORY_WIDGET_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  factory_class->create_object = sit_list_item_widget_create_object;
  factory_class->setup_object = sit_list_item_widget_setup_object;
  factory_class->update_object = sit_list_item_widget_update_object;
  factory_class->teardown_object = sit_list_item_widget_teardown_object;

  widget_class->focus = sit_list_item_widget_focus;
  widget_class->grab_focus = sit_list_item_widget_grab_focus;

  /* This gets overwritten by sit_list_item_widget_new() but better safe than sorry */
  sit_widget_class_set_css_name (widget_class, I_("row"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static void
sit_list_item_widget_init (SitListItemWidget *self)
{
  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);
}

SitWidget *
sit_list_item_widget_new (SitListItemFactory *factory,
                          const char         *css_name,
                          SitAccessibleRole   role)
{
  g_return_val_if_fail (css_name != NULL, NULL);

  return g_object_new (SIT_TYPE_LIST_ITEM_WIDGET,
                       "css-name", css_name,
                       "accessible-role", role,
                       "factory", factory,
                       NULL);
}

void
sit_list_item_widget_set_child (SitListItemWidget *self,
                                SitWidget         *child)
{
  SitWidget *cur_child = sit_widget_get_first_child (SIT_WIDGET (self));

  if (cur_child == child)
    return;

  g_clear_pointer (&cur_child, sit_widget_unparent);

  if (child)
    sit_widget_set_parent (child, SIT_WIDGET (self));
}

