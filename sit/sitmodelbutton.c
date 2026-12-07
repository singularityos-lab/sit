/*
 * Copyright © 2014 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#include "config.h"

#include "sitmodelbuttonprivate.h"

#include "sitactionhelperprivate.h"
#include "sitboxlayout.h"
#include "sitgestureclick.h"
#include "sitwidgetprivate.h"
#include "sitmenutrackeritemprivate.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sitbox.h"
#include "sittypebuiltins.h"
#include "sitstack.h"
#include "sitpopovermenuprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcsstypesprivate.h"
#include "sitbuiltiniconprivate.h"
#include "sitsizegroup.h"
#include "sitactionable.h"
#include "siteventcontrollermotion.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollerfocus.h"
#include "sitnative.h"
#include "sitshortcuttrigger.h"
#include "sitshortcutcontroller.h"
#include "sitshortcut.h"
#include "sitaccessibleprivate.h"
#include "sitprivate.h"

/*< private >
 * SitModelButton:
 *
 * SitModelButton is a button class that can use a GAction as its model.
 * In contrast to SitToggleButton or SitCheckButton, which can also
 * be backed by a GAction via the SitActionable:action-name property,
 * SitModelButton will adapt its appearance according to the kind of
 * action it is backed by, and appear either as a plain, check or
 * radio button.
 *
 * Model buttons are used when popovers from a menu model with
 * sit_popover_menu_new_from_model(); they can also be used manually in
 * a SitPopoverMenu.
 *
 * When the action is specified via the SitActionable:action-name
 * and SitActionable:action-target properties, the role of the button
 * (i.e. whether it is a plain, check or radio button) is determined by
 * the type of the action and doesn't have to be explicitly specified
 * with the SitModelButton:role property.
 *
 * The content of the button is specified by the SitModelButton:text
 * and SitModelButton:icon properties.
 *
 * The appearance of model buttons can be influenced with the
 * SitModelButton:iconic property.
 *
 * Model buttons have built-in support for submenus in SitPopoverMenu.
 * To make a SitModelButton that opens a submenu when activated, set
 * the SitModelButton:menu-name property. To make a button that goes
 * back to the parent menu, you should set the SitModelButton:inverted
 * property to place the submenu indicator at the opposite side.
 *
 * # Example
 *
 * |[
 * <object class="SitPopoverMenu">
 *   <child>
 *     <object class="SitBox">
 *       <property name="visible">True</property>
 *       <property name="margin-start">10</property>
 *       <property name="margin-end">10</property>
 *       <property name="margin-top">10</property>
 *       <property name="margin-bottom">10</property>
 *       <child>
 *         <object class="SitModelButton">
 *           <property name="visible">True</property>
 *           <property name="action-name">view.cut</property>
 *           <property name="text" translatable="yes">Cut</property>
 *         </object>
 *       </child>
 *       <child>
 *         <object class="SitModelButton">
 *           <property name="visible">True</property>
 *           <property name="action-name">view.copy</property>
 *           <property name="text" translatable="yes">Copy</property>
 *         </object>
 *       </child>
 *       <child>
 *         <object class="SitModelButton">
 *           <property name="visible">True</property>
 *           <property name="action-name">view.paste</property>
 *           <property name="text" translatable="yes">Paste</property>
 *         </object>
 *       </child>
 *     </object>
 *   </child>
 * </object>
 * ]|
 *
 * # CSS nodes
 *
 * ```
 * modelbutton
 * ├── <child>
 * ╰── check
 * ```
 *
 * ```
 * modelbutton
 * ├── <child>
 * ╰── radio
 * ```
 *
 * ```
 * modelbutton
 * ├── <child>
 * ╰── arrow
 * ```
 *
 * SitModelButton has a main CSS node with name modelbutton, and a subnode,
 * which will have the name check, radio or arrow, depending on the role
 * of the button and whether it has a menu name set.
 *
 * The subnode is positioned before or after the content nodes and gets the
 * .left or .right style class, depending on where it is located.
 *
 * ```
 * button.model
 * ├── <child>
 * ╰── check
 * ```
 *
 * Iconic model buttons (see SitModelButton:iconic) change the name of
 * their main node to button and add a .model style class to it. The indicator
 * subnode is invisible in this case.
 */

struct _SitModelButton
{
  SitWidget parent_instance;

  SitWidget *box;
  SitWidget *image;
  SitWidget *label;
  SitWidget *accel_label;
  SitWidget *start_box;
  SitWidget *start_indicator;
  SitWidget *end_indicator;
  SitWidget *popover;
  SitActionHelper *action_helper;
  char *menu_name;
  SitButtonRole role;
  SitSizeGroup *indicators;
  char *accel;
  guint open_timeout;
  SitEventController *controller;

  guint active : 1;
  guint iconic : 1;
  guint keep_open : 1;
};

typedef struct _SitModelButtonClass SitModelButtonClass;

struct _SitModelButtonClass
{
  SitWidgetClass parent_class;

  void (* clicked) (SitModelButton *button);
};

static void sit_model_button_actionable_iface_init (SitActionableInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitModelButton, sit_model_button, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTIONABLE, sit_model_button_actionable_iface_init))

GType
sit_button_role_get_type (void)
{
  static gsize sit_button_role_type;

  if (g_once_init_enter (&sit_button_role_type))
    {
      static const GEnumValue values[] = {
        { SIT_BUTTON_ROLE_NORMAL, "SIT_BUTTON_ROLE_NORMAL", "normal" },
        { SIT_BUTTON_ROLE_CHECK, "SIT_BUTTON_ROLE_CHECK", "check" },
        { SIT_BUTTON_ROLE_RADIO, "SIT_BUTTON_ROLE_RADIO", "radio" },
        { SIT_BUTTON_ROLE_TITLE, "SIT_BUTTON_ROLE_RADIO", "title" },
        { 0, NULL, NULL }
      };
      GType type;

      type = g_enum_register_static (I_("SitButtonRole"), values);

      g_once_init_leave (&sit_button_role_type, type);
    }

  return sit_button_role_type;
}

enum
{
  PROP_0,
  PROP_ROLE,
  PROP_ICON,
  PROP_TEXT,
  PROP_USE_MARKUP,
  PROP_ACTIVE,
  PROP_MENU_NAME,
  PROP_POPOVER,
  PROP_ICONIC,
  PROP_ACCEL,
  PROP_INDICATOR_SIZE_GROUP,

  /* actionable properties */
  PROP_ACTION_NAME,
  PROP_ACTION_TARGET,
  LAST_PROP = PROP_ACTION_NAME
};

enum
{
  SIGNAL_CLICKED,
  LAST_SIGNAL
};

static GParamSpec *properties[LAST_PROP] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };

static void
sit_model_button_set_action_name (SitActionable *actionable,
                                  const char    *action_name)
{
  SitModelButton *self = SIT_MODEL_BUTTON (actionable);

  if (!self->action_helper)
    self->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_name (self->action_helper, action_name);
}

static void
sit_model_button_set_action_target_value (SitActionable *actionable,
                                          GVariant      *action_target)
{
  SitModelButton *self = SIT_MODEL_BUTTON (actionable);

  if (!self->action_helper)
    self->action_helper = sit_action_helper_new (actionable);

  sit_action_helper_set_action_target_value (self->action_helper, action_target);
}

static const char *
sit_model_button_get_action_name (SitActionable *actionable)
{
  SitModelButton *self = SIT_MODEL_BUTTON (actionable);

  return sit_action_helper_get_action_name (self->action_helper);
}

static GVariant *
sit_model_button_get_action_target_value (SitActionable *actionable)
{
  SitModelButton *self = SIT_MODEL_BUTTON (actionable);

  return sit_action_helper_get_action_target_value (self->action_helper);
}

static void
sit_model_button_actionable_iface_init (SitActionableInterface *iface)
{
  iface->get_action_name = sit_model_button_get_action_name;
  iface->set_action_name = sit_model_button_set_action_name;
  iface->get_action_target_value = sit_model_button_get_action_target_value;
  iface->set_action_target_value = sit_model_button_set_action_target_value;
}

static void
update_at_context (SitModelButton *button)
{
  SitAccessibleRole role;
  SitATContext *context;
  gboolean was_realized;

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (button));
  if (context == NULL)
    return;

  was_realized = sit_at_context_is_realized (context);

  sit_at_context_unrealize (context);

  switch (button->role)
    {
    default:
    case SIT_BUTTON_ROLE_NORMAL:
    case SIT_BUTTON_ROLE_TITLE:
      role = SIT_ACCESSIBLE_ROLE_MENU_ITEM;
      break;
    case SIT_BUTTON_ROLE_CHECK:
      role = SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX;
      break;
    case SIT_BUTTON_ROLE_RADIO:
      role = SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO;
      break;
    }

  sit_at_context_set_accessible_role (context, role);

  if (was_realized)
    sit_at_context_realize (context);

  g_object_unref (context);
}

static void
update_node_ordering (SitModelButton *button)
{
  SitWidget *child;

  if (sit_widget_get_direction (SIT_WIDGET (button)) == SIT_TEXT_DIR_LTR)
    {
      if (button->start_indicator)
        {
          sit_widget_add_css_class (button->start_indicator, "left");
          sit_widget_remove_css_class (button->start_indicator, "right");
        }

      if (button->end_indicator)
        {
          sit_widget_add_css_class (button->end_indicator, "right");
          sit_widget_remove_css_class (button->end_indicator, "left");
        }

      child = sit_widget_get_first_child (SIT_WIDGET (button));
     if (button->start_indicator && child != button->start_box)
        sit_widget_insert_before (button->start_box, SIT_WIDGET (button), child);

      child = sit_widget_get_last_child (SIT_WIDGET (button));
      if (button->end_indicator && child != button->end_indicator)
        sit_widget_insert_after (button->end_indicator, SIT_WIDGET (button), child);
    }
  else
    {
      if (button->start_indicator)
        {
          sit_widget_add_css_class (button->start_indicator, "right");
          sit_widget_remove_css_class (button->start_indicator, "left");
        }

      if (button->end_indicator)
        {
          sit_widget_add_css_class (button->end_indicator, "left");
          sit_widget_remove_css_class (button->end_indicator, "right");

        }

      child = sit_widget_get_first_child (SIT_WIDGET (button));
      if (button->end_indicator && child != button->end_indicator)
        sit_widget_insert_before (button->end_indicator, SIT_WIDGET (button), child);

      child = sit_widget_get_last_child (SIT_WIDGET (button));
      if (button->end_indicator && child != button->end_indicator)
        sit_widget_insert_after (button->end_indicator, SIT_WIDGET (button), child);
    }
}

static void
update_end_indicator (SitModelButton *self)
{
  const gboolean is_ltr = sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_LTR;

  if (!self->end_indicator)
    return;

  if (is_ltr)
    {
      sit_widget_add_css_class (self->end_indicator, "right");
      sit_widget_remove_css_class (self->end_indicator, "left");
    }
  else
    {
      sit_widget_add_css_class (self->end_indicator, "left");
      sit_widget_remove_css_class (self->end_indicator, "right");
    }
}

static SitStateFlags
get_start_indicator_state (SitModelButton *self)
{
  SitStateFlags state = sit_widget_get_state_flags (SIT_WIDGET (self));

  if (self->role == SIT_BUTTON_ROLE_CHECK ||
      self->role == SIT_BUTTON_ROLE_RADIO)
    {
      if (self->active)
        state |= SIT_STATE_FLAG_CHECKED;
      else
        state &= ~SIT_STATE_FLAG_CHECKED;
    }

  return state;
}

static void
update_start_indicator (SitModelButton *self)
{
  const gboolean is_ltr = sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_LTR;

  if (!self->start_indicator)
    return;

  sit_widget_set_state_flags (self->start_indicator, get_start_indicator_state (self), TRUE);

  if (is_ltr)
    {
      sit_widget_add_css_class (self->start_indicator, "left");
      sit_widget_remove_css_class (self->start_indicator, "right");
    }
  else
    {
      sit_widget_add_css_class (self->start_indicator, "right");
      sit_widget_remove_css_class (self->start_indicator, "left");
    }

}

static void
sit_model_button_update_state (SitModelButton *self)
{
  SitStateFlags indicator_state;

  update_start_indicator (self);
  update_end_indicator (self);

  indicator_state = get_start_indicator_state (self);
  if (self->iconic)
    sit_widget_set_state_flags (SIT_WIDGET (self), indicator_state, TRUE);
}

static void
sit_model_button_state_flags_changed (SitWidget     *widget,
                                      SitStateFlags  previous_flags)
{
  sit_model_button_update_state (SIT_MODEL_BUTTON (widget));

  SIT_WIDGET_CLASS (sit_model_button_parent_class)->state_flags_changed (widget, previous_flags);
}

static void
sit_model_button_direction_changed (SitWidget        *widget,
                                    SitTextDirection  previous_dir)
{
  SitModelButton *button = SIT_MODEL_BUTTON (widget);

  sit_model_button_update_state (button);
  update_node_ordering (button);

  SIT_WIDGET_CLASS (sit_model_button_parent_class)->direction_changed (widget, previous_dir);
}

static void
update_node_name (SitModelButton *self)
{
  const char *start_name;
  const char *end_name;

  switch (self->role)
    {
    case SIT_BUTTON_ROLE_TITLE:
      start_name = "arrow";
      end_name = "";
      break;
    case SIT_BUTTON_ROLE_NORMAL:
      start_name = NULL;
      if (self->menu_name || self->popover)
        end_name = "arrow";
      else
        end_name = NULL;
      break;

    case SIT_BUTTON_ROLE_CHECK:
      start_name = "check";
      end_name = NULL;
      break;

    case SIT_BUTTON_ROLE_RADIO:
      start_name = "radio";
      end_name = NULL;
      break;

    default:
      g_assert_not_reached ();
    }

  if (self->iconic)
    {
      start_name = NULL;
      end_name = NULL;
    }

  if (start_name && !self->start_indicator)
    {
      self->start_indicator = sit_builtin_icon_new (start_name);
      sit_widget_set_halign (self->start_indicator, SIT_ALIGN_CENTER);
      sit_widget_set_valign (self->start_indicator, SIT_ALIGN_CENTER);
      update_start_indicator (self);

      sit_box_append (SIT_BOX (self->start_box), self->start_indicator);
    }
  else if (start_name)
    {
      sit_css_node_set_name (sit_widget_get_css_node (self->start_indicator), g_quark_from_static_string (start_name));
    }
  else if (self->start_indicator)
    {
      sit_box_remove (SIT_BOX (self->start_box), self->start_indicator);
      self->start_indicator = NULL;
    }

  if (end_name && !self->end_indicator)
    {
      self->end_indicator = sit_builtin_icon_new (end_name);
      sit_widget_set_halign (self->end_indicator, SIT_ALIGN_CENTER);
      sit_widget_set_valign (self->end_indicator, SIT_ALIGN_CENTER);
      sit_widget_set_parent (self->end_indicator, SIT_WIDGET (self));
      update_end_indicator (self);
    }
  else if (end_name)
    {
      sit_css_node_set_name (sit_widget_get_css_node (self->end_indicator), g_quark_from_static_string (end_name));
    }
  else
    {
      g_clear_pointer (&self->end_indicator, sit_widget_unparent);
    }
}

static void
update_accessible_properties (SitModelButton *button)
{
  if (button->menu_name || button->popover)
    {
      sit_accessible_update_state (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                  -1);
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                      -1);
    }
  else
    {
      sit_accessible_reset_property (SIT_ACCESSIBLE (button),
                                     SIT_ACCESSIBLE_PROPERTY_HAS_POPUP);
      sit_accessible_reset_state (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_STATE_EXPANDED);
    }

  sit_accessible_reset_relation (SIT_ACCESSIBLE (button), SIT_ACCESSIBLE_RELATION_CONTROLS);
  if (button->popover)
    sit_accessible_update_relation (SIT_ACCESSIBLE (button),
                                    SIT_ACCESSIBLE_RELATION_CONTROLS, button->popover, NULL,
                                    -1);

  if (button->role == SIT_BUTTON_ROLE_CHECK ||
      button->role == SIT_BUTTON_ROLE_RADIO)
    sit_accessible_update_state (SIT_ACCESSIBLE (button),
                                 SIT_ACCESSIBLE_STATE_CHECKED, button->active,
                                 -1);
  else
    sit_accessible_reset_state (SIT_ACCESSIBLE (button),
                                SIT_ACCESSIBLE_STATE_CHECKED);

  sit_accessible_reset_relation (SIT_ACCESSIBLE (button), SIT_ACCESSIBLE_RELATION_LABELLED_BY);
  sit_accessible_update_relation (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, button->label, NULL,
                                  -1);

  if (button->accel)
    {
      guint key;
      GdkModifierType mods;
      char *text;

      sit_accelerator_parse (button->accel, &key, &mods);
      text = sit_accelerator_get_accessible_label (key, mods);
      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS, text,
                                      -1);
      g_free (text);
    }
  else
    sit_accessible_reset_property (SIT_ACCESSIBLE (button),
                                   SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS);
}

static void
sit_model_button_set_role (SitModelButton *self,
                           SitButtonRole   role)
{
  if (role == self->role)
    return;

  self->role = role;

  if (role == SIT_BUTTON_ROLE_TITLE)
    {
      sit_widget_add_css_class (SIT_WIDGET (self), "title");
      sit_widget_set_halign (self->label, SIT_ALIGN_CENTER);
    }
  else
    {
      sit_widget_remove_css_class (SIT_WIDGET (self), "title");
      sit_widget_set_halign (self->label, SIT_ALIGN_START);
    }

  update_node_name (self);
  sit_model_button_update_state (self);

  update_at_context (self);
  update_accessible_properties (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ROLE]);
}

static void
update_visibility (SitModelButton *self)
{
  gboolean has_icon;
  gboolean has_text;

  has_icon = self->image && sit_image_get_storage_type (SIT_IMAGE (self->image)) != SIT_IMAGE_EMPTY;
  has_text = sit_label_get_text (SIT_LABEL (self->label))[0] != '\0';

  sit_widget_set_visible (self->label, has_text && (!self->iconic || !has_icon));
  sit_widget_set_hexpand (self->label,
                          sit_widget_get_visible (self->label) && !has_icon);

  if (self->accel_label)
    sit_widget_set_visible (self->accel_label, has_text && (!self->iconic || !has_icon));

  if (self->image)
    {
      sit_widget_set_visible (self->image, has_icon && (self->iconic || !has_text));
      sit_widget_set_hexpand (self->image,
                              has_icon && (!has_text || !sit_widget_get_visible (self->label)));
    }
}

static void
update_tooltip (SitModelButton *self)
{
  if (self->iconic)
    {
      if (sit_label_get_use_markup (SIT_LABEL (self->label)))
        sit_widget_set_tooltip_markup (SIT_WIDGET (self), sit_label_get_text (SIT_LABEL (self->label)));
      else
        sit_widget_set_tooltip_text (SIT_WIDGET (self), sit_label_get_text (SIT_LABEL (self->label)));
    }
  else
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (self), NULL);
    }
}

static void
sit_model_button_set_icon (SitModelButton *self,
                           GIcon          *icon)
{
  if (!self->image && icon)
    {
      self->image = g_object_new (SIT_TYPE_IMAGE,
                                  "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                  "gicon", icon,
                                  NULL);
      sit_widget_insert_before (self->image, SIT_WIDGET (self), self->label);
    }
  else if (self->image && !icon)
    {
      g_clear_pointer (&self->image, sit_widget_unparent);
    }
  else if (icon)
    {
      sit_image_set_from_gicon (SIT_IMAGE (self->image), icon);
    }

  update_visibility (self);
  update_tooltip (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ICON]);
}

static void
sit_model_button_set_text (SitModelButton *button,
                           const char     *text)
{
  sit_label_set_text_with_mnemonic (SIT_LABEL (button->label), text ? text : "");
  update_visibility (button);
  update_tooltip (button);

  sit_accessible_reset_relation (SIT_ACCESSIBLE (button), SIT_ACCESSIBLE_RELATION_LABELLED_BY);
  sit_accessible_update_relation (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, button->label, NULL,
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_TEXT]);
}

static void
sit_model_button_set_use_markup (SitModelButton *button,
                                 gboolean        use_markup)
{
  use_markup = !!use_markup;
  if (sit_label_get_use_markup (SIT_LABEL (button->label)) == use_markup)
    return;

  sit_label_set_use_markup (SIT_LABEL (button->label), use_markup);
  update_visibility (button);
  update_tooltip (button);

  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_USE_MARKUP]);
}

static void
sit_model_button_set_active (SitModelButton *button,
                             gboolean        active)
{
  active = !!active;
  if (button->active == active)
    return;

  button->active = active;

  update_accessible_properties (button);

  sit_model_button_update_state (button);
  sit_widget_queue_draw (SIT_WIDGET (button));
  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_ACTIVE]);
}

static void
sit_model_button_set_menu_name (SitModelButton *button,
                                const char     *menu_name)
{
  g_free (button->menu_name);
  button->menu_name = g_strdup (menu_name);

  update_node_name (button);
  sit_model_button_update_state (button);

  update_accessible_properties (button);

  sit_widget_queue_resize (SIT_WIDGET (button));
  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_MENU_NAME]);
}

static void
sit_model_button_set_iconic (SitModelButton *self,
                             gboolean        iconic)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitCssNode *widget_node;

  iconic = !!iconic;
  if (self->iconic == iconic)
    return;

  self->iconic = iconic;

  widget_node = sit_widget_get_css_node (widget);
  sit_widget_set_visible (self->start_box, !iconic);
  if (iconic)
    {
      sit_css_node_set_name (widget_node, g_quark_from_static_string ("button"));
      sit_widget_add_css_class (widget, "model");
      sit_widget_add_css_class (widget, "image-button");
      sit_widget_remove_css_class (widget, "flat");
    }
  else
    {
      sit_css_node_set_name (widget_node, g_quark_from_static_string ("modelbutton"));
      sit_widget_remove_css_class (widget, "model");
      sit_widget_remove_css_class (widget, "image-button");
      sit_widget_add_css_class (widget, "flat");
    }

  if (!iconic)
    {
      if (self->start_indicator)
        {
          sit_box_remove (SIT_BOX (self->start_box), self->start_indicator);
          self->start_indicator = NULL;
        }
      g_clear_pointer (&self->end_indicator, sit_widget_unparent);
    }

  update_node_name (self);
  update_visibility (self);
  update_tooltip (self);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ICONIC]);
}

static void
sit_model_button_set_popover (SitModelButton *button,
                              SitWidget      *popover)
{
  if (button->popover)
    sit_widget_unparent (button->popover);

  button->popover = popover;

  if (button->popover)
    {
      sit_widget_set_parent (button->popover, SIT_WIDGET (button));
      sit_popover_set_position (SIT_POPOVER (button->popover), SIT_POS_RIGHT);
    }

  update_accessible_properties (button);

  update_node_name (button);
  sit_model_button_update_state (button);

  sit_widget_queue_resize (SIT_WIDGET (button));
  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_POPOVER]);
}

static void
update_accel (SitModelButton *self,
              const char     *accel)
{
  if (accel)
    {
      guint key;
      GdkModifierType mods;
      char *str;

      if (!self->accel_label)
        {
          self->accel_label = g_object_new (SIT_TYPE_LABEL,
                                            "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                                            "css-name", "accelerator",
                                            NULL);
          sit_widget_insert_before (self->accel_label, SIT_WIDGET (self), NULL);
          sit_widget_set_hexpand (self->accel_label, TRUE),
          sit_widget_set_halign (self->accel_label, SIT_ALIGN_END);
        }

      sit_accelerator_parse (accel, &key, &mods);
      str = sit_accelerator_get_label (key, mods);
      sit_label_set_label (SIT_LABEL (self->accel_label), str);
      g_free (str);

      if (SIT_IS_POPOVER (sit_widget_get_native (SIT_WIDGET (self))))
        {
          SitShortcutTrigger *trigger;
          SitShortcutAction *action;

          if (self->controller)
            {
              while (g_list_model_get_n_items (G_LIST_MODEL (self->controller)) > 0)
                {
                  SitShortcut *shortcut = g_list_model_get_item (G_LIST_MODEL (self->controller), 0);
                  sit_shortcut_controller_remove_shortcut (SIT_SHORTCUT_CONTROLLER (self->controller),
                                                           shortcut);
                  g_object_unref (shortcut);
                }
            }
          else
            {
              self->controller = sit_shortcut_controller_new ();
              sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (self->controller), SIT_SHORTCUT_SCOPE_MANAGED);
              sit_widget_add_controller (SIT_WIDGET (self), self->controller);
            }

          trigger = sit_keyval_trigger_new (key, mods);
          action = sit_signal_action_new ("clicked");
          sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (self->controller),
                                                sit_shortcut_new (trigger, action));
        }
    }
  else
    {
      g_clear_pointer (&self->accel_label, sit_widget_unparent);
      if (self->controller)
        {
          sit_widget_remove_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (self->controller));
          self->controller = NULL;
        }
    }

  update_accessible_properties (self);
}

static void
sit_model_button_set_accel (SitModelButton *button,
                            const char     *accel)
{
  g_free (button->accel);
  button->accel = g_strdup (accel);
  update_accel (button, button->accel);
  update_visibility (button);

  g_object_notify_by_pspec (G_OBJECT (button), properties[PROP_ACCEL]);
}

static void
sit_model_button_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitModelButton *self = SIT_MODEL_BUTTON (object);

  switch (prop_id)
    {
    case PROP_ROLE:
      g_value_set_enum (value, self->role);
      break;

    case PROP_ICON:
      g_value_set_object (value, self->image ? sit_image_get_gicon (SIT_IMAGE (self->image)) : NULL);
      break;

    case PROP_TEXT:
      g_value_set_string (value, sit_label_get_text (SIT_LABEL (self->label)));
      break;

    case PROP_USE_MARKUP:
      g_value_set_boolean (value, sit_label_get_use_markup (SIT_LABEL (self->label)));
      break;

    case PROP_ACTIVE:
      g_value_set_boolean (value, self->active);
      break;

    case PROP_MENU_NAME:
      g_value_set_string (value, self->menu_name);
      break;

    case PROP_POPOVER:
      g_value_set_object (value, self->popover);
      break;

    case PROP_ICONIC:
      g_value_set_boolean (value, self->iconic);
      break;

    case PROP_ACCEL:
      g_value_set_string (value, self->accel);
      break;

    case PROP_INDICATOR_SIZE_GROUP:
      g_value_set_object (value, self->indicators);
      break;

    case PROP_ACTION_NAME:
      g_value_set_string (value, sit_action_helper_get_action_name (self->action_helper));
      break;

    case PROP_ACTION_TARGET:
      g_value_set_variant (value, sit_action_helper_get_action_target_value (self->action_helper));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_model_button_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitModelButton *button = SIT_MODEL_BUTTON (object);

  switch (prop_id)
    {
    case PROP_ROLE:
      sit_model_button_set_role (button, g_value_get_enum (value));
      break;

    case PROP_ICON:
      sit_model_button_set_icon (button, g_value_get_object (value));
      break;

    case PROP_TEXT:
      sit_model_button_set_text (button, g_value_get_string (value));
      break;

    case PROP_USE_MARKUP:
      sit_model_button_set_use_markup (button, g_value_get_boolean (value));
      break;

    case PROP_ACTIVE:
      sit_model_button_set_active (button, g_value_get_boolean (value));
      break;

    case PROP_MENU_NAME:
      sit_model_button_set_menu_name (button, g_value_get_string (value));
      break;

    case PROP_POPOVER:
      sit_model_button_set_popover (button, (SitWidget *)g_value_get_object (value));
      break;

    case PROP_ICONIC:
      sit_model_button_set_iconic (button, g_value_get_boolean (value));
      break;

    case PROP_ACCEL:
      sit_model_button_set_accel (button, g_value_get_string (value));
      break;

    case PROP_INDICATOR_SIZE_GROUP:
      if (button->indicators)
        sit_size_group_remove_widget (button->indicators, button->start_box);
      button->indicators = SIT_SIZE_GROUP (g_value_get_object (value));
      if (button->indicators)
        sit_size_group_add_widget (button->indicators, button->start_box);
      break;

    case PROP_ACTION_NAME:
      sit_model_button_set_action_name (SIT_ACTIONABLE (button), g_value_get_string (value));
      break;

    case PROP_ACTION_TARGET:
      sit_model_button_set_action_target_value (SIT_ACTIONABLE (button), g_value_get_variant (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_model_button_dispose (GObject *object)
{
  SitModelButton *model_button = SIT_MODEL_BUTTON (object);

  g_clear_pointer (&model_button->menu_name, g_free);

  G_OBJECT_CLASS (sit_model_button_parent_class)->dispose (object);
}

static void
switch_menu (SitModelButton *button)
{
  SitWidget *stack;

  stack = sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_STACK);
  if (stack != NULL)
    {
      if (button->role == SIT_BUTTON_ROLE_NORMAL)
        {
          SitWidget *title_button = sit_widget_get_first_child (sit_stack_get_child_by_name (SIT_STACK (stack), button->menu_name));
          sit_accessible_update_state (SIT_ACCESSIBLE (button),
                                       SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                       -1);
          sit_accessible_update_state (SIT_ACCESSIBLE (title_button),
                                       SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                       -1);
          g_object_set_data (G_OBJECT (title_button), "-gtk-model-button-parent", button);
        }
      else if (button->role == SIT_BUTTON_ROLE_TITLE)
        {
          SitWidget *parent_button = g_object_get_data (G_OBJECT (button), "-gtk-model-button-parent");
          sit_accessible_update_state (SIT_ACCESSIBLE (parent_button),
                                        SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                        -1);
          sit_accessible_update_state (SIT_ACCESSIBLE (button),
                                        SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                        -1);
          g_object_set_data (G_OBJECT (button), "-gtk-model-button-parent", NULL);
        }
      sit_stack_set_visible_child_name (SIT_STACK (stack), button->menu_name);
    }
}

static void
sit_model_button_clicked (SitModelButton *self)
{
  if (self->menu_name != NULL)
    {
      switch_menu (self);
    }
  else if (self->popover != NULL)
    {
      SitPopoverMenu *menu;
      SitWidget *submenu;

      menu = (SitPopoverMenu *)sit_widget_get_ancestor (SIT_WIDGET (self), SIT_TYPE_POPOVER_MENU);
      submenu = self->popover;
      sit_popover_popup (SIT_POPOVER (submenu));
      sit_popover_menu_set_open_submenu (menu, submenu);
      sit_popover_menu_set_parent_menu (SIT_POPOVER_MENU (submenu), SIT_WIDGET (menu));

      sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                   SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                   -1);
    }
  else if (!self->keep_open)
    {
      SitWidget *popover;

      popover = sit_widget_get_ancestor (SIT_WIDGET (self), SIT_TYPE_POPOVER);
      if (popover)
        sit_popover_popdown (SIT_POPOVER (popover));

      sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                   SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                   -1);
    }

  if (self->action_helper)
    sit_action_helper_activate (self->action_helper);
}

static gboolean
toggle_cb (SitWidget *widget,
           GVariant  *args,
           gpointer   user_data)
{
  SitModelButton *self = SIT_MODEL_BUTTON (widget);

  self->keep_open = self->role != SIT_BUTTON_ROLE_NORMAL;
  g_signal_emit (widget, signals[SIGNAL_CLICKED], 0);
  self->keep_open = FALSE;

  return TRUE;
}

static void
sit_model_button_finalize (GObject *object)
{
  SitModelButton *button = SIT_MODEL_BUTTON (object);

  g_clear_pointer (&button->image, sit_widget_unparent);
  g_clear_pointer (&button->label, sit_widget_unparent);
  g_clear_pointer (&button->start_box, sit_widget_unparent);
  g_clear_pointer (&button->accel_label, sit_widget_unparent);
  g_clear_pointer (&button->end_indicator, sit_widget_unparent);
  g_clear_object (&button->action_helper);
  g_free (button->accel);
  g_clear_pointer (&button->popover, sit_widget_unparent);

  if (button->open_timeout)
    g_source_remove (button->open_timeout);

  G_OBJECT_CLASS (sit_model_button_parent_class)->finalize (object);
}

static gboolean
sit_model_button_focus (SitWidget        *widget,
                        SitDirectionType  direction)
{
  SitModelButton *button = SIT_MODEL_BUTTON (widget);

  if (sit_widget_is_focus (widget))
    {
      if (direction == SIT_DIR_LEFT &&
          button->role == SIT_BUTTON_ROLE_TITLE &&
          button->menu_name != NULL)
        {
          switch_menu (button);
          return TRUE;
        }
      else if (direction == SIT_DIR_RIGHT &&
               button->role == SIT_BUTTON_ROLE_NORMAL &&
               button->menu_name != NULL)
        {
          switch_menu (button);
          return TRUE;
        }
      else if (direction == SIT_DIR_RIGHT &&
               button->role == SIT_BUTTON_ROLE_NORMAL &&
               button->popover != NULL)
        {
          SitPopoverMenu *menu;
          SitWidget *submenu;

          menu = SIT_POPOVER_MENU (sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_POPOVER_MENU));
          submenu = button->popover;
          sit_popover_popup (SIT_POPOVER (submenu));
          sit_popover_menu_set_open_submenu (menu, submenu);
          sit_popover_menu_set_parent_menu (SIT_POPOVER_MENU (submenu), SIT_WIDGET (menu));
          return TRUE;
        }
    }
  else
    {
      sit_widget_grab_focus (widget);
      return TRUE;
    }

  return FALSE;
}

static void
sit_model_button_class_init (SitModelButtonClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  SitShortcutAction *action;
  guint activate_keyvals[] = {
    GDK_KEY_Return, GDK_KEY_ISO_Enter, GDK_KEY_KP_Enter
  };
  guint toggle_keyvals[] = {
    GDK_KEY_space, GDK_KEY_KP_Space
  };
  int i;

  object_class->dispose = sit_model_button_dispose;
  object_class->finalize = sit_model_button_finalize;
  object_class->get_property = sit_model_button_get_property;
  object_class->set_property = sit_model_button_set_property;

  widget_class->state_flags_changed = sit_model_button_state_flags_changed;
  widget_class->direction_changed = sit_model_button_direction_changed;
  widget_class->focus = sit_model_button_focus;

  class->clicked = sit_model_button_clicked;

  /**
   * SitModelButton:role:
   *
   * Specifies whether the button is a plain, check or radio button.
   * When SitActionable:action-name is set, the role will be determined
   * from the action and does not have to be set explicitly.
   */
  properties[PROP_ROLE] =
    g_param_spec_enum ("role", NULL, NULL,
                       SIT_TYPE_BUTTON_ROLE,
                       SIT_BUTTON_ROLE_NORMAL,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:icon:
   *
   * A GIcon that will be used if iconic appearance for the button is
   * desired.
   */
  properties[PROP_ICON] =
    g_param_spec_object ("icon", NULL, NULL,
                         G_TYPE_ICON,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:text:
   *
   * The label for the button.
   */
  properties[PROP_TEXT] =
    g_param_spec_string ("text", NULL, NULL,
                         "",
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:use-markup:
   *
   * If %TRUE, XML tags in the text of the button are interpreted as by
   * pango_parse_markup() to format the enclosed spans of text. If %FALSE, the
   * text will be displayed verbatim.
   */
  properties[PROP_USE_MARKUP] =
    g_param_spec_boolean ("use-markup", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:active:
   *
   * The state of the button. This is reflecting the state of the associated
   * GAction.
   */
  properties[PROP_ACTIVE] =
    g_param_spec_boolean ("active", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:menu-name:
   *
   * The name of a submenu to open when the button is activated.  * If this is set, the button should not have an action associated with it.
   */
  properties[PROP_MENU_NAME] =
    g_param_spec_string ("menu-name", NULL, NULL,
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

 properties[PROP_POPOVER] =
   g_param_spec_object ("popover", NULL, NULL,
                        SIT_TYPE_POPOVER,
                        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:iconic:
   *
   * If this property is set, the button will show an icon if one is set.
   * If no icon is set, the text will be used. This is typically used for
   * horizontal sections of linked buttons.
   */
  properties[PROP_ICONIC] =
    g_param_spec_boolean ("iconic", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitModelButton:indicator-size-group:
   *
   * Containers like SitPopoverMenu can provide a size group
   * in this property to align the checks and radios of all
   * the model buttons in a menu.
   */
  properties[PROP_INDICATOR_SIZE_GROUP] =
    g_param_spec_object ("indicator-size-group", NULL, NULL,
                          SIT_TYPE_SIZE_GROUP,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);
  properties[PROP_ACCEL] =
    g_param_spec_string ("accel", NULL, NULL,
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);
  g_object_class_install_properties (object_class, LAST_PROP, properties);

  g_object_class_override_property (object_class, PROP_ACTION_NAME, "action-name");
  g_object_class_override_property (object_class, PROP_ACTION_TARGET, "action-target");

  signals[SIGNAL_CLICKED] = g_signal_new (I_("clicked"),
                                          G_OBJECT_CLASS_TYPE (object_class),
                                          G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                                          G_STRUCT_OFFSET (SitModelButtonClass, clicked),
                                          NULL, NULL,
                                          NULL,
                                          G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[SIGNAL_CLICKED]);
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("modelbutton"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_MENU_ITEM);

  action = sit_signal_action_new ("clicked");
  for (i = 0; i < G_N_ELEMENTS (activate_keyvals); i++)
    {
      SitShortcut *shortcut;

      shortcut = sit_shortcut_new (sit_keyval_trigger_new (activate_keyvals[i], 0),
                                   g_object_ref (action));
      sit_widget_class_add_shortcut (widget_class, shortcut);
      g_object_unref (shortcut);
    }
  g_object_unref (action);

  action = sit_callback_action_new (toggle_cb, NULL, NULL);
  for (i = 0; i < G_N_ELEMENTS (toggle_keyvals); i++)
    {
      SitShortcut *shortcut;

      shortcut = sit_shortcut_new (sit_keyval_trigger_new (toggle_keyvals[i], 0),
                                   g_object_ref (action));
      sit_widget_class_add_shortcut (widget_class, shortcut);
      g_object_unref (shortcut);
    }
  g_object_unref (action);
}

static gboolean
open_submenu (gpointer data)
{
  SitModelButton *button = data;
  SitPopover *popover;

  popover = (SitPopover*)sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_POPOVER);

  if (SIT_IS_POPOVER_MENU (popover))
    {
      sit_popover_menu_set_active_item (SIT_POPOVER_MENU (popover), SIT_WIDGET (button));

      if (button->popover)
        {
          SitWidget *submenu = button->popover;

          if (sit_popover_menu_get_open_submenu (SIT_POPOVER_MENU (popover)) != submenu)
            sit_popover_menu_close_submenus (SIT_POPOVER_MENU (popover));

          sit_popover_popup (SIT_POPOVER (submenu));
          sit_popover_menu_set_open_submenu (SIT_POPOVER_MENU (popover), submenu);
          sit_popover_menu_set_parent_menu (SIT_POPOVER_MENU (submenu), SIT_WIDGET (popover));
        }
      else
        {
          sit_popover_menu_close_submenus (SIT_POPOVER_MENU (popover));
        }
    }

  button->open_timeout = 0;

  return G_SOURCE_REMOVE;
}

#define OPEN_TIMEOUT 80

static void
start_open (SitModelButton *button)
{
  if (button->open_timeout)
    g_source_remove (button->open_timeout);

  if (button->popover &&
      sit_widget_get_visible (button->popover))
    return;

  button->open_timeout = g_timeout_add (OPEN_TIMEOUT, open_submenu, button);
  gdk_source_set_static_name_by_id (button->open_timeout, "[gtk] open_submenu");
}

static void
stop_open (SitModelButton *button)
{
  if (button->open_timeout)
    {
      g_source_remove (button->open_timeout);
      button->open_timeout = 0;
    }
}

static void
pointer_cb (GObject    *object,
            GParamSpec *pspec,
            gpointer    data)
{
  SitWidget *target = SIT_WIDGET (data);
  SitWidget *popover;
  gboolean contains;

  contains = sit_event_controller_motion_contains_pointer (SIT_EVENT_CONTROLLER_MOTION (object));

  popover = sit_widget_get_ancestor (target, SIT_TYPE_POPOVER_MENU);

  if (contains)
    {
      if (popover)
        {
          if (sit_popover_menu_get_open_submenu (SIT_POPOVER_MENU (popover)) != NULL)
            start_open (SIT_MODEL_BUTTON (target));
          else
            open_submenu (target);
        }
    }
  else
    {
      SitModelButton *button = data;

      stop_open (button);
      if (popover)
        sit_popover_menu_set_active_item (SIT_POPOVER_MENU (popover), NULL);
    }
}

static void
motion_cb (SitEventController *controller,
           double              x,
           double              y,
           gpointer            data)
{
  start_open (SIT_MODEL_BUTTON (data));
}

static void
focus_in_cb (SitEventController   *controller,
             gpointer              data)
{
  SitWidget *target;
  SitWidget *popover;

  target = sit_event_controller_get_widget (controller);
  popover = sit_widget_get_ancestor (target, SIT_TYPE_POPOVER_MENU);

  if (popover)
    sit_popover_menu_set_active_item (SIT_POPOVER_MENU (popover), target);
}

static void
gesture_pressed (SitGestureClick *gesture,
                 guint            n_press,
                 double           x,
                 double           y,
                 SitWidget       *widget)
{
  if (sit_widget_get_focus_on_click (widget) && !sit_widget_has_focus (widget))
    sit_widget_grab_focus (widget);

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
gesture_released (SitGestureClick *gesture,
                  guint            n_press,
                  double           x,
                  double           y,
                  SitWidget       *widget)
{
  if (sit_widget_contains (widget, x, y))
    g_signal_emit (widget, signals[SIGNAL_CLICKED], 0);
}

static void
gesture_unpaired_release (SitGestureClick  *gesture,
                          double            x,
                          double            y,
                          guint             button,
                          GdkEventSequence *sequence,
                          SitWidget        *widget)
{
  if (sit_widget_contains (widget, x, y))
    g_signal_emit (widget, signals[SIGNAL_CLICKED], 0);
}

static void
sit_model_button_init (SitModelButton *self)
{
  SitEventController *controller;
  SitGesture *gesture;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  self->role = SIT_BUTTON_ROLE_NORMAL;
  self->label = g_object_new (SIT_TYPE_LABEL, "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION, NULL);
  sit_widget_set_halign (self->label, SIT_ALIGN_START);
  sit_widget_set_parent (self->label, SIT_WIDGET (self));

  self->start_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_insert_after (self->start_box, SIT_WIDGET (self), NULL);
  update_node_ordering (self);

  sit_widget_add_css_class (SIT_WIDGET (self), "flat");

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "notify::contains-pointer", G_CALLBACK (pointer_cb), self);
  g_signal_connect (controller, "motion", G_CALLBACK (motion_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  controller = sit_event_controller_focus_new ();
  sit_event_controller_set_propagation_limit (controller, SIT_LIMIT_NONE);
  g_signal_connect (controller, "enter", G_CALLBACK (focus_in_cb), NULL);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), FALSE);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (gesture), TRUE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), GDK_BUTTON_PRIMARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (gesture_pressed), self);
  g_signal_connect (gesture, "released", G_CALLBACK (gesture_released), self);
  g_signal_connect (gesture, "unpaired-release", G_CALLBACK (gesture_unpaired_release), self);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture), SIT_PHASE_CAPTURE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));
}

/**
 * sit_model_button_new:
 *
 * Creates a new SitModelButton.
 *
 * Returns: the newly created SitModelButton widget
 */
SitWidget *
sit_model_button_new (void)
{
  return g_object_new (SIT_TYPE_MODEL_BUTTON, NULL);
}
