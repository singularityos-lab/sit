/*
 * Copyright © 2023 Benjamin Otte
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

#include "sitlistfactorywidgetprivate.h"

#include "sitbinlayout.h"
#include "siteventcontrollermotion.h"
#include "sitgestureclick.h"
#include "sitlistitemfactoryprivate.h"
#include "sitlistbaseprivate.h"
#include "sitwidget.h"

typedef struct _SitListFactoryWidgetPrivate SitListFactoryWidgetPrivate;
struct _SitListFactoryWidgetPrivate
{
  SitListItemFactory *factory;

  gpointer object;
  gboolean single_click_activate;
  gboolean selectable;
  gboolean activatable;
};

enum {
  PROP_0,
  PROP_ACTIVATABLE,
  PROP_FACTORY,
  PROP_SELECTABLE,
  PROP_SINGLE_CLICK_ACTIVATE,

  N_PROPS
};

enum
{
  ACTIVATE_SIGNAL,
  LAST_SIGNAL
};

G_DEFINE_TYPE_WITH_PRIVATE (SitListFactoryWidget, sit_list_factory_widget, SIT_TYPE_LIST_ITEM_BASE)

static GParamSpec *properties[N_PROPS] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };

static void
sit_list_factory_widget_activate_signal (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (!priv->activatable)
    return;

  sit_widget_activate_action (SIT_WIDGET (self),
                              "list.activate-item",
                              "u",
                              sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)));
}

static gpointer
sit_list_factory_widget_default_create_object (SitListFactoryWidget *self)
{
  g_assert_not_reached ();
  return NULL;
}

static void
sit_list_factory_widget_default_setup_object (SitListFactoryWidget *self,
                                              gpointer              object)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  priv->object = object;
}

static void
sit_list_factory_widget_setup_func (gpointer object,
                                    gpointer data)
{
  SIT_LIST_FACTORY_WIDGET_GET_CLASS (data)->setup_object (data, object);
}

static void
sit_list_factory_widget_setup_factory (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);
  gpointer object;

  object = SIT_LIST_FACTORY_WIDGET_GET_CLASS (self)->create_object (self);

  sit_list_item_factory_setup (priv->factory,
                               object,
                               sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                               sit_list_factory_widget_setup_func,
                               self);

  g_assert (priv->object == object);
}

static void
sit_list_factory_widget_default_teardown_object (SitListFactoryWidget *self,
                                                 gpointer              object)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  priv->object = NULL;
}

static void
sit_list_factory_widget_teardown_func (gpointer object,
                                       gpointer data)
{
  SIT_LIST_FACTORY_WIDGET_GET_CLASS (data)->teardown_object (data, object);
}

static void
sit_list_factory_widget_teardown_factory (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);
  gpointer item = priv->object;

  sit_list_item_factory_teardown (priv->factory,
                                  item,
                                  sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                                  sit_list_factory_widget_teardown_func,
                                  self);

  g_assert (priv->object == NULL);
  g_object_unref (item);
}

static void
sit_list_factory_widget_default_update_object (SitListFactoryWidget *self,
                                               gpointer              object,
                                               guint                 position,
                                               gpointer              item,
                                               gboolean              selected)
{
  SIT_LIST_ITEM_BASE_CLASS (sit_list_factory_widget_parent_class)->update (SIT_LIST_ITEM_BASE (self),
                                                                           position,
                                                                           item,
                                                                           selected);
}

typedef struct {
  SitListFactoryWidget *widget;
  guint position;
  gpointer item;
  gboolean selected;
} SitListFactoryWidgetUpdate;

static void
sit_list_factory_widget_update_func (gpointer object,
                                     gpointer data)
{
  SitListFactoryWidgetUpdate *update = data;

  SIT_LIST_FACTORY_WIDGET_GET_CLASS (update->widget)->update_object (update->widget,
                                                                     object,
                                                                     update->position,
                                                                     update->item,
                                                                     update->selected);
}

static void
sit_list_factory_widget_update (SitListItemBase *base,
                                guint            position,
                                gpointer         item,
                                gboolean         selected)
{
  SitListFactoryWidget *self = SIT_LIST_FACTORY_WIDGET (base);
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);
  SitListFactoryWidgetUpdate update = { self, position, item, selected };

  if (priv->object)
    {
      gpointer old_item = sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self));

      sit_list_item_factory_update (priv->factory,
                                    priv->object,
                                    item != old_item && old_item != NULL,
                                    item != old_item && item != NULL,
                                    sit_list_factory_widget_update_func,
                                    &update);
    }
  else
    {
      sit_list_factory_widget_update_func (NULL, &update);
    }
}

static void
sit_list_factory_widget_set_property (GObject      *object,
                                      guint         property_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitListFactoryWidget *self = SIT_LIST_FACTORY_WIDGET (object);

  switch (property_id)
    {
    case PROP_ACTIVATABLE:
      sit_list_factory_widget_set_activatable (self, g_value_get_boolean (value));
      break;

    case PROP_FACTORY:
      sit_list_factory_widget_set_factory (self, g_value_get_object (value));
      break;

    case PROP_SELECTABLE:
      sit_list_factory_widget_set_selectable (self, g_value_get_boolean (value));
      break;

    case PROP_SINGLE_CLICK_ACTIVATE:
      sit_list_factory_widget_set_single_click_activate (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_list_factory_widget_clear_factory (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->factory == NULL)
    return;

  if (priv->object)
    sit_list_factory_widget_teardown_factory (self);

  g_clear_object (&priv->factory);
}
static void
sit_list_factory_widget_dispose (GObject *object)
{
  SitListFactoryWidget *self = SIT_LIST_FACTORY_WIDGET (object);

  sit_list_factory_widget_clear_factory (self);

  G_OBJECT_CLASS (sit_list_factory_widget_parent_class)->dispose (object);
}

static void
sit_list_factory_widget_select_action (SitWidget  *widget,
                                       const char *action_name,
                                       GVariant   *parameter)
{
  SitListFactoryWidget *self = SIT_LIST_FACTORY_WIDGET (widget);
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);
  gboolean modify, extend;

  if (!priv->selectable)
    return;

  g_variant_get (parameter, "(bb)", &modify, &extend);

  sit_widget_activate_action (SIT_WIDGET (self),
                              "list.select-item",
                              "(ubb)",
                              sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)), modify, extend);
}

static void
sit_list_factory_widget_scroll_to_action (SitWidget  *widget,
                                          const char *action_name,
                                          GVariant   *parameter)
{
  sit_widget_activate_action (widget,
                              "list.scroll-to-item",
                              "u",
                              sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (widget)));
}

static void
sit_list_factory_widget_class_init (SitListFactoryWidgetClass *klass)
{
  SitListItemBaseClass *base_class = SIT_LIST_ITEM_BASE_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  klass->activate_signal = sit_list_factory_widget_activate_signal;
  klass->create_object = sit_list_factory_widget_default_create_object;
  klass->setup_object = sit_list_factory_widget_default_setup_object;
  klass->update_object = sit_list_factory_widget_default_update_object;
  klass->teardown_object = sit_list_factory_widget_default_teardown_object;

  base_class->update = sit_list_factory_widget_update;

  gobject_class->set_property = sit_list_factory_widget_set_property;
  gobject_class->dispose = sit_list_factory_widget_dispose;

  properties[PROP_ACTIVATABLE] =
    g_param_spec_boolean ("activatable", NULL, NULL,
                          FALSE,
                          G_PARAM_WRITABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_FACTORY] =
    g_param_spec_object ("factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_WRITABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_SELECTABLE] =
    g_param_spec_boolean ("selectable", NULL, NULL,
                          FALSE,
                          G_PARAM_WRITABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_SINGLE_CLICK_ACTIVATE] =
    g_param_spec_boolean ("single-click-activate", NULL, NULL,
                          FALSE,
                          G_PARAM_WRITABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  signals[ACTIVATE_SIGNAL] =
    g_signal_new (I_("activate-keybinding"),
                  G_OBJECT_CLASS_TYPE (gobject_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitListFactoryWidgetClass, activate_signal),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE_SIGNAL]);

  /**
   * SitListItem|listitem.select:
   * @modify: %TRUE to toggle the existing selection, %FALSE to select
   * @extend: %TRUE to extend the selection
   *
   * Changes selection if the item is selectable.
   * If the item is not selectable, nothing happens.
   *
   * This function will emit the list.select-item action and the resulting
   * behavior, in particular the interpretation of @modify and @extend
   * depends on the view containing this listitem. See for example
   * SitListView|list.select-item or SitGridView|list.select-item.
   */
  sit_widget_class_install_action (widget_class,
                                   "listitem.select",
                                   "(bb)",
                                   sit_list_factory_widget_select_action);

  /**
   * SitListItem|listitem.scroll-to:
   *
   * Moves the visible area of the list to this item with the minimum amount
   * of scrolling required. If the item is already visible, nothing happens.
   */
  sit_widget_class_install_action (widget_class,
                                   "listitem.scroll-to",
                                   NULL,
                                   sit_list_factory_widget_scroll_to_action);

  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_Return, 0,
                                       "activate-keybinding", 0);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_ISO_Enter, 0,
                                       "activate-keybinding", 0);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_KP_Enter, 0,
                                       "activate-keybinding", 0);

  /* note that some of these may get overwritten by child widgets,
   * such as SitTreeExpander */
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_space, 0,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_space, GDK_CONTROL_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_space, GDK_SHIFT_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_space, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_KP_Space, 0,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_KP_Space, GDK_CONTROL_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_KP_Space, GDK_SHIFT_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);
  sit_widget_class_add_binding_action (widget_class, GDK_KEY_KP_Space, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
                                       "listitem.select", "(bb)", TRUE, FALSE);

  /* This gets overwritten by sit_list_factory_widget_new() but better safe than sorry */
  sit_widget_class_set_css_name (widget_class, I_("row"));
}

static void
sit_list_factory_widget_click_gesture_pressed (SitGestureClick      *gesture,
                                               int                   n_press,
                                               double                x,
                                               double                y,
                                               SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);
  SitWidget *widget = SIT_WIDGET (self);

  if (!priv->selectable && !priv->activatable)
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_DENIED);
      return;
    }

  if (priv->activatable)
    {
      if (n_press == 2 && !priv->single_click_activate)
        {
          sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
          sit_widget_activate_action (SIT_WIDGET (self),
                                      "list.activate-item",
                                      "u",
                                      sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)));
        }
    }

  if (sit_widget_get_focus_on_click (widget))
    sit_widget_grab_focus (widget);
}

static void
sit_list_factory_widget_click_gesture_released (SitGestureClick      *gesture,
                                                int                   n_press,
                                                double                x,
                                                double                y,
                                                SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->selectable)
    {
      GdkModifierType state;
      GdkEvent *event;
      gboolean extend, modify;

      event = sit_gesture_get_last_event (SIT_GESTURE (gesture),
                                          sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture)));
      state = gdk_event_get_modifier_state (event);
      extend = (state & GDK_SHIFT_MASK) != 0;
      modify = (state & GDK_CONTROL_MASK) != 0;
#ifdef __APPLE__
      modify = modify | ((state & GDK_META_MASK) != 0);
#endif

      sit_widget_activate_action (SIT_WIDGET (self),
                                  "list.select-item",
                                  "(ubb)",
                                  sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)), modify, extend);
    }

  if (priv->activatable)
    {
      if (n_press == 1 && priv->single_click_activate)
        {
          sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
          sit_widget_activate_action (SIT_WIDGET (self),
                                      "list.activate-item",
                                      "u",
                                      sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)));
        }
    }

}

static void
sit_list_factory_widget_hover_cb (SitEventControllerMotion *controller,
                                  double                    x,
                                  double                    y,
                                  SitListFactoryWidget     *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (!priv->single_click_activate)
    return;

  if (priv->selectable)
    {
      sit_widget_activate_action (SIT_WIDGET (self),
                                  "list.select-item",
                                  "(ubb)",
                                  sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)), FALSE, FALSE);
    }
}

static void
sit_list_factory_widget_init (SitListFactoryWidget *self)
{
  SitEventController *controller;
  SitGesture *gesture;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  gesture = sit_gesture_click_new ();
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_BUBBLE);
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture),
                                     FALSE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture),
                                 GDK_BUTTON_PRIMARY);
  g_signal_connect (gesture, "pressed",
                    G_CALLBACK (sit_list_factory_widget_click_gesture_pressed), self);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (sit_list_factory_widget_click_gesture_released), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (sit_list_factory_widget_hover_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);
}

gpointer
sit_list_factory_widget_get_object (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  return priv->object;
}

void
sit_list_factory_widget_set_factory (SitListFactoryWidget *self,
                                     SitListItemFactory   *factory)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->factory == factory)
    return;

  sit_list_factory_widget_clear_factory (self);

  if (factory)
    {
      priv->factory = g_object_ref (factory);

      sit_list_factory_widget_setup_factory (self);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FACTORY]);
}

void
sit_list_factory_widget_set_single_click_activate (SitListFactoryWidget *self,
                                                   gboolean              single_click_activate)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->single_click_activate == single_click_activate)
    return;

  priv->single_click_activate = single_click_activate;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SINGLE_CLICK_ACTIVATE]);
}

gboolean
sit_list_factory_widget_get_single_click_activate (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  return priv->single_click_activate;
}

void
sit_list_factory_widget_set_activatable (SitListFactoryWidget *self,
                                         gboolean              activatable)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->activatable == activatable)
    return;

  priv->activatable = activatable;

  if (activatable)
    sit_widget_add_css_class (SIT_WIDGET (self), "activatable");
  else
    sit_widget_remove_css_class (SIT_WIDGET (self), "activatable");

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ACTIVATABLE]);
}

gboolean
sit_list_factory_widget_get_activatable (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  return priv->activatable;
}

void
sit_list_factory_widget_set_selectable (SitListFactoryWidget *self,
                                        gboolean              selectable)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  if (priv->selectable == selectable)
    return;

  priv->selectable = selectable;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SELECTABLE]);
}

gboolean
sit_list_factory_widget_get_selectable (SitListFactoryWidget *self)
{
  SitListFactoryWidgetPrivate *priv = sit_list_factory_widget_get_instance_private (self);

  return priv->selectable;
}
