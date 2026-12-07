/* sitpopoverbin.c: A single-child container with a popover
 *
 * SPDX-FileCopyrightText: 2025  Emmanuele Bassi
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "config.h"

#include "sitpopoverbin.h"

#include "sitbinlayout.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitpopovermenu.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitgestureclick.h"
#include "sitgesturelongpress.h"
#include "sitshortcutcontroller.h"
#include "sitshortcutaction.h"
#include "sitshortcuttrigger.h"

/**
 * SitPopoverBin:
 *
 * A single child container with a popover.
 *
 * You should use `SitPopoverBin` whenever you need to present a [class@Sit.Popover]
 * to the user.
 *
 * ## Actions
 *
 * `SitPopoverBin` defines the `menu.popup` action, which can be activated
 * to present the popover to the user.
 *
 * ## CSS nodes
 *
 * `SitPopoverBin` has a single CSS node with the name `popoverbin`.
 *
 * Since: 4.22
 */

struct _SitPopoverBin
{
  SitWidget parent_instance;

  SitWidget *child;
  SitWidget *popover;

  GMenuModel *menu_model;

  gboolean handle_input;
  SitEventController *click_gesture;
  SitEventController *long_press_gesture;
  SitEventController *shortcut_controller;
};

enum
{
  PROP_CHILD = 1,
  PROP_POPOVER,
  PROP_MENU_MODEL,
  PROP_HANDLE_INPUT,
  N_PROPS
};

static GParamSpec *obj_props[N_PROPS];

static SitBuildableIface *parent_buildable_iface;

static void sit_popover_bin_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (SitPopoverBin, sit_popover_bin, SIT_TYPE_WIDGET,
                               G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                      sit_popover_bin_buildable_iface_init))

static void
sit_popover_bin_buildable_add_child (SitBuildable *buildable,
                                     SitBuilder   *builder,
                                     GObject      *child,
                                     const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      if (SIT_IS_POPOVER (child))
        {
          sit_buildable_child_deprecation_warning (buildable, builder, NULL, "popover");
          sit_popover_bin_set_popover (SIT_POPOVER_BIN (buildable), SIT_WIDGET (child));
        }
      else
        {
          sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
          sit_popover_bin_set_child (SIT_POPOVER_BIN (buildable), SIT_WIDGET (child));
        }
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_popover_bin_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_popover_bin_buildable_add_child;
}

static void
on_popover_destroy (SitPopoverBin *self)
{
  sit_popover_bin_set_popover (self, NULL);
}

static void
on_popover_map (SitPopoverBin *self)
{
  sit_widget_add_css_class (self->child, "has-open-popup");
}

static void
on_popover_unmap (SitPopoverBin *self)
{
  sit_widget_remove_css_class (self->child, "has-open-popup");
}

static void
sit_popover_bin_popup_at_position (SitPopoverBin   *self,
                                   gdouble          x,
                                   gdouble          y)
{
  GdkRectangle rect;

  if (self->popover == NULL)
    return;

  if (x > -0.5 && y > -0.5) {
    rect.x = x;
    rect.y = y;
  } else {
    if (sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL)
      rect.x = sit_widget_get_width (SIT_WIDGET (self));
    else
      rect.x = 0.0;

    rect.y = sit_widget_get_height (SIT_WIDGET (self));
  }

  rect.width = 0.0;
  rect.height = 0.0;

  sit_popover_set_pointing_to (SIT_POPOVER (self->popover), &rect);

  sit_popover_popup (SIT_POPOVER (self->popover));
}

static void
pressed_cb (SitPopoverBin *self,
            int            n_press,
            double         x,
            double         y,
            SitGesture    *gesture)
{
  GdkEventSequence *current = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  GdkEvent *event = sit_gesture_get_last_event (gesture, current);

  if (gdk_event_triggers_context_menu (event))
    {
      sit_popover_bin_popup_at_position (self, x, y);
      sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_CLAIMED);
      sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));

      return;
    }

  sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_DENIED);
}

static void
long_pressed_cb (SitPopoverBin *self,
                 double         x,
                 double         y,
                 SitGesture    *gesture)
{
  sit_gesture_set_state (gesture, SIT_EVENT_SEQUENCE_CLAIMED);
  sit_popover_bin_popup_at_position (self, x, y);
}

static void
popup_action (SitWidget  *widget,
              const char *action_name,
              GVariant   *parameters)
{
  SitPopoverBin *self = SIT_POPOVER_BIN (widget);

  sit_popover_bin_popup (self);
}

static void
sit_popover_bin_dispose (GObject *gobject)
{
  SitPopoverBin *self = SIT_POPOVER_BIN (gobject);

  if (self->popover != NULL)
    {
      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_destroy,
                                            self);
      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_map,
                                            self);
      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_unmap,
                                            self);
    }

  g_clear_pointer (&self->popover, sit_widget_unparent);
  g_clear_pointer (&self->child, sit_widget_unparent);

  g_clear_object (&self->menu_model);

  G_OBJECT_CLASS (sit_popover_bin_parent_class)->dispose (gobject);
}

static void
sit_popover_bin_set_property (GObject *gobject,
                              unsigned int prop_id,
                              const GValue *value,
                              GParamSpec *pspec)
{
  SitPopoverBin *self = SIT_POPOVER_BIN (gobject);

  switch (prop_id)
    {
      case PROP_MENU_MODEL:
        sit_popover_bin_set_menu_model (self, g_value_get_object (value));
        break;

      case PROP_POPOVER:
        sit_popover_bin_set_popover (self, g_value_get_object (value));
        break;

      case PROP_CHILD:
        sit_popover_bin_set_child (self, g_value_get_object (value));
        break;

      case PROP_HANDLE_INPUT:
        sit_popover_bin_set_handle_input (self, g_value_get_boolean (value));
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_popover_bin_get_property (GObject *gobject,
                              unsigned int prop_id,
                              GValue *value,
                              GParamSpec *pspec)
{
  SitPopoverBin *self = SIT_POPOVER_BIN (gobject);

  switch (prop_id)
    {
      case PROP_MENU_MODEL:
        g_value_set_object (value, self->menu_model);
        break;

      case PROP_POPOVER:
        g_value_set_object (value, self->popover);
        break;

      case PROP_CHILD:
        g_value_set_object (value, self->child);
        break;

      case PROP_HANDLE_INPUT:
        g_value_set_boolean (value, self->handle_input);
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_popover_bin_compute_expand (SitWidget *widget,
                                gboolean *hexpand_p,
                                gboolean *vexpand_p)
{
  SitPopoverBin *self = SIT_POPOVER_BIN (widget);
  gboolean hexpand = FALSE, vexpand = FALSE;

  if (self->child != NULL)
    {
      hexpand = sit_widget_compute_expand (self->child, SIT_ORIENTATION_HORIZONTAL);
      vexpand = sit_widget_compute_expand (self->child, SIT_ORIENTATION_VERTICAL);
    }

  if (hexpand_p != NULL)
    *hexpand_p = hexpand;
  if (vexpand_p != NULL)
    *vexpand_p = vexpand;
}

static void
sit_popover_bin_class_init (SitPopoverBinClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->set_property = sit_popover_bin_set_property;
  gobject_class->get_property = sit_popover_bin_get_property;
  gobject_class->dispose = sit_popover_bin_dispose;

  widget_class->focus = sit_widget_focus_child;
  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->compute_expand = sit_popover_bin_compute_expand;

  /**
   * SitPopoverBin:menu-model:
   *
   * The `GMenuModel` from which the popup will be created.
   *
   * See [method@Sit.PopoverBin.set_menu_model] for the interaction
   * with the [property@Sit.PopoverBin:popover] property.
   *
   * Since: 4.22
   */
  obj_props[PROP_MENU_MODEL] =
      g_param_spec_object ("menu-model", NULL, NULL,
                           G_TYPE_MENU_MODEL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopoverBin:popover:
   *
   * The `SitPopover` that will be popped up when calling
   * [method@Sit.PopoverBin.popup].
   *
   * Since: 4.22
   */
  obj_props[PROP_POPOVER] =
      g_param_spec_object ("popover", NULL, NULL,
                           SIT_TYPE_POPOVER,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopoverBin:child:
   *
   * The child widget of the popover bin.
   *
   * Since: 4.22
   */
  obj_props[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopoverBin:handle-input:
   *
   * Whether the popover bin will handle input
   * to trigger the popup.
   *
   * Since: 4.22
   */
  obj_props[PROP_HANDLE_INPUT] =
      g_param_spec_boolean ("handle-input", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_PROPS, obj_props);

  sit_widget_class_install_action (widget_class, "menu.popup", NULL, popup_action);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);

  sit_widget_class_set_css_name (widget_class, "popoverbin");
}

static void
sit_popover_bin_init (SitPopoverBin *self)
{
}

/**
 * sit_popover_bin_new:
 *
 * Creates a new popover bin widget.
 *
 * Returns: (transfer floating): the newly created popover bin
 *
 * Since: 4.22
 */
SitWidget *
sit_popover_bin_new (void)
{
  return g_object_new (SIT_TYPE_POPOVER_BIN, NULL);
}

/**
 * sit_popover_bin_set_child:
 * @self: a popover bin
 * @child: (nullable): the child of the popover bin
 *
 * Sets the child of the popover bin.
 *
 * Since: 4.22
 */
void
sit_popover_bin_set_child (SitPopoverBin *self,
                           SitWidget     *child)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));
  g_return_if_fail (child == NULL || SIT_IS_WIDGET (child));

  if (self->child == child)
    return;

  g_clear_pointer (&self->child, sit_widget_unparent);

  if (child != NULL)
    {
      sit_widget_set_parent (child, SIT_WIDGET (self));
      self->child = child;
    }

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_CHILD]);
}

/**
 * sit_popover_bin_get_child:
 * @self: a popover bin
 *
 * Retrieves the child widget of the popover bin.
 *
 * Returns: (transfer none) (nullable): the child widget
 *
 * Since: 4.22
 */
SitWidget *
sit_popover_bin_get_child (SitPopoverBin *self)
{
  g_return_val_if_fail (SIT_IS_POPOVER_BIN (self), NULL);

  return self->child;
}

/**
 * sit_popover_bin_set_menu_model:
 * @self: a popover bin
 * @model: (nullable): a menu model
 *
 * Sets the menu model used to create the popover that will be
 * presented when calling [method@Sit.PopoverBin.popup].
 *
 * If @model is `NULL`, the popover will be unset.
 *
 * A [class@Sit.Popover] will be created from the menu model with
 * [ctor@Sit.PopoverMenu.new_from_model]. Actions will be connected
 * as documented for this function.
 *
 * If [property@Sit.PopoverBin:popover] is already set, it will be
 * dissociated from the popover bin, and the property is set to `NULL`.
 *
 * See: [method@Sit.PopoverBin.set_popover]
 *
 * Since: 4.22
 */
void
sit_popover_bin_set_menu_model (SitPopoverBin *self,
                                GMenuModel    *model)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));
  g_return_if_fail (model == NULL || G_IS_MENU_MODEL (model));

  if (self->menu_model == model)
    return;

  g_object_freeze_notify (G_OBJECT (self));

  if (model != NULL)
    g_object_ref (model);

  if (model != NULL)
    {
      SitWidget *popover;

      popover = sit_popover_menu_new_from_model (model);
      sit_popover_set_position (SIT_POPOVER (popover), SIT_POS_BOTTOM);
      sit_popover_bin_set_popover (self, popover);
    }
  else
    {
      sit_popover_bin_set_popover (self, NULL);
    }

  self->menu_model = model;
  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_MENU_MODEL]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_popover_bin_get_menu_model:
 * @self: a popover bin
 *
 * Retrieves the menu model set using [method@Sit.PopoverBin.set_menu_model].
 *
 * Returns: (transfer none) (nullable): the menu model for the popover
 *
 * Since: 4.22
 */
GMenuModel *
sit_popover_bin_get_menu_model (SitPopoverBin *self)
{
  g_return_val_if_fail (SIT_IS_POPOVER_BIN (self), NULL);

  return self->menu_model;
}

/**
 * sit_popover_bin_set_popover:
 * @self: a popover bin
 * @popover: (nullable) (type Sit.Popover): a `SitPopover`
 *
 * Sets the `SitPopover` that will be presented when calling
 * [method@Sit.PopoverBin.popup].
 *
 * If @popover is `NULL`, the popover will be unset.
 *
 * If [property@Sit.PopoverBin:menu-model] is set before calling
 * this function, then the menu model property will be unset.
 *
 * See: [method@Sit.PopoverBin.set_menu_model]
 *
 * Since: 4.22
 */
void
sit_popover_bin_set_popover (SitPopoverBin *self,
                             SitWidget     *popover)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));
  g_return_if_fail (popover == NULL || SIT_IS_POPOVER (popover));

  g_object_freeze_notify (G_OBJECT (self));

  g_clear_object (&self->menu_model);

  if (self->popover != NULL)
    {
      sit_widget_set_visible (self->popover, FALSE);

      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_destroy,
                                            self);
      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_map,
                                            self);
      g_signal_handlers_disconnect_by_func (self->popover,
                                            on_popover_unmap,
                                            self);

      sit_widget_unparent (self->popover);
    }

  self->popover = popover;

  if (popover != NULL)
    {
      sit_widget_set_parent (self->popover, SIT_WIDGET (self));
      g_signal_connect_swapped (self->popover, "destroy",
                                G_CALLBACK (on_popover_destroy),
                                self);
      g_signal_connect_swapped (self->popover, "map",
                                G_CALLBACK (on_popover_map),
                                self);
      g_signal_connect_swapped (self->popover, "unmap",
                                G_CALLBACK (on_popover_unmap),
                                self);
    }

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_POPOVER]);
  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_MENU_MODEL]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_popover_bin_get_popover:
 * @self: a popover bin
 *
 * Retrieves the `SitPopover` set using [method@Sit.PopoverBin.set_popover].
 *
 * Returns: (transfer none) (nullable) (type Sit.Popover): a popover widget
 *
 * Since: 4.22
 */
SitWidget *
sit_popover_bin_get_popover (SitPopoverBin *self)
{
  g_return_val_if_fail (SIT_IS_POPOVER_BIN (self), NULL);

  return self->popover;
}

/**
 * sit_popover_bin_set_handle_input:
 * @self: a popover bin
 * @handle_input: whether to handle input
 *
 * Enables or disables input handling.
 *
 * If enabled, the popover bin will pop up the
 * popover on right-click or long press, as expected
 * for a context menu.
 *
 * Since: 4.22
 */
void
sit_popover_bin_set_handle_input (SitPopoverBin *self,
                                  gboolean       handle_input)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));

  if (self->handle_input == handle_input)
    return;

  self->handle_input = handle_input;

  if (handle_input)
    {
      SitShortcutTrigger *trigger;
      SitShortcutAction *action;

      self->click_gesture = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (self->click_gesture), 0);
      sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (self->click_gesture), TRUE);
      g_signal_connect_swapped (self->click_gesture, "pressed",
                                G_CALLBACK (pressed_cb), self);
      sit_widget_add_controller (SIT_WIDGET (self), self->click_gesture);

      self->long_press_gesture = SIT_EVENT_CONTROLLER (sit_gesture_long_press_new ());
      sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (self->long_press_gesture), TRUE);
      sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (self->long_press_gesture), TRUE);
      g_signal_connect_swapped (self->long_press_gesture, "pressed", G_CALLBACK (long_pressed_cb), self);
      sit_widget_add_controller (SIT_WIDGET (self), self->long_press_gesture);

      self->shortcut_controller = SIT_EVENT_CONTROLLER (sit_shortcut_controller_new ());
      trigger = sit_alternative_trigger_new (
                  sit_keyval_trigger_new (GDK_KEY_Menu, GDK_NO_MODIFIER_MASK),
                  sit_keyval_trigger_new (GDK_KEY_F10, GDK_SHIFT_MASK));
      action = sit_named_action_new ("menu.popup");
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (self->shortcut_controller),
                                            sit_shortcut_new (trigger, action));

      sit_widget_add_controller (SIT_WIDGET (self), self->shortcut_controller);
    }
  else
    {
      sit_widget_remove_controller (SIT_WIDGET (self), self->click_gesture);
      self->click_gesture = NULL;
      sit_widget_remove_controller (SIT_WIDGET (self), self->long_press_gesture);
      self->long_press_gesture = NULL;
      sit_widget_remove_controller (SIT_WIDGET (self), self->shortcut_controller);
      self->shortcut_controller = NULL;
    }

  g_object_notify_by_pspec (G_OBJECT (self), obj_props[PROP_HANDLE_INPUT]);
}

gboolean
sit_popover_bin_get_handle_input (SitPopoverBin *self)
{
  g_return_val_if_fail (SIT_IS_POPOVER_BIN (self), FALSE);

  return self->handle_input;
}

/**
 * sit_popover_bin_popup:
 * @self: a popover bin
 *
 * Presents the popover to the user.
 *
 * Use [method@Sit.PopoverBin.set_popover] or
 * [method@Sit.PopoverBin.set_menu_model] to define the popover.
 *
 * See: [method@Sit.PopoverBin.popdown]
 *
 * Since: 4.22
 */
void
sit_popover_bin_popup (SitPopoverBin *self)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));

  if (self->popover == NULL)
    return;

  sit_popover_set_pointing_to (SIT_POPOVER (self->popover), NULL);
  sit_popover_popup (SIT_POPOVER (self->popover));
}

/**
 * sit_popover_bin_popdown:
 * @self: a popover bin
 *
 * Hides the popover from the user.
 *
 * See: [method@Sit.PopoverBin.popup]
 *
 * Since: 4.22
 */
void
sit_popover_bin_popdown (SitPopoverBin *self)
{
  g_return_if_fail (SIT_IS_POPOVER_BIN (self));

  if (self->popover != NULL)
    sit_popover_popdown (SIT_POPOVER (self->popover));
}
