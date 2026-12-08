/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitcheckbutton.h"

#include "sitactionhelperprivate.h"
#include "sitboxlayout.h"
#include "sitbuiltiniconprivate.h"
#include "sitgestureclick.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitprivate.h"
#include "sitshortcuttrigger.h"
#include "sitcssnodeprivate.h"
#include "sitwidgetprivate.h"

/**
 * SitCheckButton:
 *
 * Places a label next to an indicator.
 *
 * <picture>
 *   <source srcset="check-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="Example SitCheckButtons" src="check-button.png">
 * </picture>
 *
 * A `SitCheckButton` is created by calling either [ctor@Sit.CheckButton.new]
 * or [ctor@Sit.CheckButton.new_with_label].
 *
 * The state of a `SitCheckButton` can be set specifically using
 * [method@Sit.CheckButton.set_active], and retrieved using
 * [method@Sit.CheckButton.get_active].
 *
 * # Inconsistent state
 *
 * In addition to "on" and "off", check buttons can be an
 * "in between" state that is neither on nor off. This can be used
 * e.g. when the user has selected a range of elements (such as some
 * text or spreadsheet cells) that are affected by a check button,
 * and the current values in that range are inconsistent.
 *
 * To set a `SitCheckButton` to inconsistent state, use
 * [method@Sit.CheckButton.set_inconsistent].
 *
 * # Grouping
 *
 * Check buttons can be grouped together, to form mutually exclusive
 * groups - only one of the buttons can be toggled at a time, and toggling
 * another one will switch the currently toggled one off.
 *
 * Grouped check buttons use a different indicator, and are commonly referred
 * to as *radio buttons*.
 *
 * <picture>
 *   <source srcset="radio-button-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="Example SitRadioButtons" src="radio-button.png">
 * </picture>
 *
 * To add a `SitCheckButton` to a group, use [method@Sit.CheckButton.set_group].
 *
 * When the code must keep track of the state of a group of radio buttons, it
 * is recommended to keep track of such state through a stateful
 * `GAction` with a target for each button. Using the `toggled` signals to keep
 * track of the group changes and state is discouraged.
 *
 * # Shortcuts and Gestures
 *
 * `SitCheckButton` supports the following keyboard shortcuts:
 *
 * - <kbd>␣</kbd> or <kbd>Enter</kbd> activates the button.
 *
 * # CSS nodes
 *
 * ```
 * checkbutton[.text-button][.grouped]
 * ├── check
 * ╰── [label]
 * ```
 *
 * A `SitCheckButton` has a main node with name checkbutton. If the
 * [property@Sit.CheckButton:label] or [property@Sit.CheckButton:child]
 * properties are set, it contains a child widget. The indicator node
 * is named check when no group is set, and radio if the checkbutton
 * is grouped together with other checkbuttons.
 *
 * # Accessibility
 *
 * `SitCheckButton` uses the [enum@Sit.AccessibleRole.checkbox] role.
 */

typedef struct {
  SitWidget *indicator_widget;
  SitWidget *child;

  guint inconsistent:  1;
  guint active:        1;
  guint use_underline: 1;
  guint child_type:    1;

  SitCheckButton *group_next;
  SitCheckButton *group_prev;

  SitActionHelper *action_helper;
} SitCheckButtonPrivate;

enum {
  PROP_0,
  PROP_ACTIVE,
  PROP_GROUP,
  PROP_LABEL,
  PROP_INCONSISTENT,
  PROP_USE_UNDERLINE,
  PROP_CHILD,

  /* actionable properties */
  PROP_ACTION_NAME,
  PROP_ACTION_TARGET,
  LAST_PROP = PROP_ACTION_NAME
};

enum {
  TOGGLED,
  ACTIVATE,
  LAST_SIGNAL
};

enum {
  LABEL_CHILD,
  WIDGET_CHILD
};

static void sit_check_button_actionable_iface_init (SitActionableInterface *iface);

static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *props[LAST_PROP] = { NULL, };

G_DEFINE_TYPE_WITH_CODE (SitCheckButton, sit_check_button, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitCheckButton)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTIONABLE, sit_check_button_actionable_iface_init))

static void
sit_check_button_dispose (GObject *object)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (SIT_CHECK_BUTTON (object));

  g_clear_object (&priv->action_helper);

  g_clear_pointer (&priv->indicator_widget, sit_widget_unparent);
  g_clear_pointer (&priv->child, sit_widget_unparent);

  sit_check_button_set_group (SIT_CHECK_BUTTON (object), NULL);

  G_OBJECT_CLASS (sit_check_button_parent_class)->dispose (object);
}

static void
force_set_accessible_role (SitCheckButton *button, SitAccessibleRole role)
{
  gboolean was_realized;
  SitWidget *widget = SIT_WIDGET (button);
  SitATContext *context = sit_accessible_get_at_context (SIT_ACCESSIBLE (widget));
  if (context)
    was_realized = sit_at_context_is_realized (context);
  else
    was_realized = FALSE;
  if (was_realized)
    sit_at_context_unrealize (context);
  sit_widget_set_accessible_role (widget, role);
  if (was_realized)
    sit_at_context_realize (context);
  if (context)
    g_object_unref (context);
}

static void
update_button_role (SitCheckButton *self,
                    SitButtonRole   role)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  if (priv->indicator_widget == NULL)
    return;

  if (role == SIT_BUTTON_ROLE_RADIO)
    {
      sit_css_node_set_name (sit_widget_get_css_node (priv->indicator_widget),
                             g_quark_from_static_string ("radio"));

      sit_widget_add_css_class (SIT_WIDGET (self), "grouped");

      force_set_accessible_role (self, SIT_ACCESSIBLE_ROLE_RADIO);
    }
  else
    {
      sit_css_node_set_name (sit_widget_get_css_node (priv->indicator_widget),
                             g_quark_from_static_string ("check"));

      sit_widget_remove_css_class (SIT_WIDGET (self), "grouped");

      force_set_accessible_role (self, SIT_ACCESSIBLE_ROLE_CHECKBOX);
    }
}

static void
button_role_changed (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  update_button_role (self, sit_action_helper_get_role (priv->action_helper));
}

static void
ensure_action_helper (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  if (priv->action_helper)
    return;

  priv->action_helper = sit_action_helper_new (SIT_ACTIONABLE (self));
  g_signal_connect_swapped (priv->action_helper, "notify::role",
                            G_CALLBACK (button_role_changed), self);
}

static void
sit_check_button_set_action_name (SitActionable *actionable,
                                  const char    *action_name)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (actionable);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  ensure_action_helper (self);

  sit_action_helper_set_action_name (priv->action_helper, action_name);
}

static void
sit_check_button_set_action_target_value (SitActionable *actionable,
                                          GVariant      *action_target)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (actionable);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  ensure_action_helper (self);

  sit_action_helper_set_action_target_value (priv->action_helper, action_target);
}

static void
sit_check_button_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_ACTIVE:
      sit_check_button_set_active (SIT_CHECK_BUTTON (object), g_value_get_boolean (value));
      break;
    case PROP_GROUP:
      sit_check_button_set_group (SIT_CHECK_BUTTON (object), g_value_get_object (value));
      break;
    case PROP_LABEL:
      sit_check_button_set_label (SIT_CHECK_BUTTON (object), g_value_get_string (value));
      break;
    case PROP_INCONSISTENT:
      sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (object), g_value_get_boolean (value));
      break;
    case PROP_USE_UNDERLINE:
      sit_check_button_set_use_underline (SIT_CHECK_BUTTON (object), g_value_get_boolean (value));
      break;
    case PROP_CHILD:
      sit_check_button_set_child (SIT_CHECK_BUTTON (object), g_value_get_object (value));
      break;
    case PROP_ACTION_NAME:
      sit_check_button_set_action_name (SIT_ACTIONABLE (object), g_value_get_string (value));
      break;
    case PROP_ACTION_TARGET:
      sit_check_button_set_action_target_value (SIT_ACTIONABLE (object), g_value_get_variant (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_check_button_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (SIT_CHECK_BUTTON (object));

  switch (prop_id)
    {
    case PROP_ACTIVE:
      g_value_set_boolean (value, sit_check_button_get_active (SIT_CHECK_BUTTON (object)));
      break;
    case PROP_LABEL:
      g_value_set_string (value, sit_check_button_get_label (SIT_CHECK_BUTTON (object)));
      break;
    case PROP_INCONSISTENT:
      g_value_set_boolean (value, sit_check_button_get_inconsistent (SIT_CHECK_BUTTON (object)));
      break;
    case PROP_USE_UNDERLINE:
      g_value_set_boolean (value, sit_check_button_get_use_underline (SIT_CHECK_BUTTON (object)));
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_check_button_get_child (SIT_CHECK_BUTTON (object)));
      break;
    case PROP_ACTION_NAME:
      g_value_set_string (value, sit_action_helper_get_action_name (priv->action_helper));
      break;
    case PROP_ACTION_TARGET:
      g_value_set_variant (value, sit_action_helper_get_action_target_value (priv->action_helper));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static const char *
sit_check_button_get_action_name (SitActionable *actionable)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (actionable);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  return sit_action_helper_get_action_name (priv->action_helper);
}

static GVariant *
sit_check_button_get_action_target_value (SitActionable *actionable)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (actionable);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  return sit_action_helper_get_action_target_value (priv->action_helper);
}

static void
sit_check_button_actionable_iface_init (SitActionableInterface *iface)
{
  iface->get_action_name = sit_check_button_get_action_name;
  iface->set_action_name = sit_check_button_set_action_name;
  iface->get_action_target_value = sit_check_button_get_action_target_value;
  iface->set_action_target_value = sit_check_button_set_action_target_value;
}

static void
click_pressed_cb (SitGestureClick *gesture,
                  guint            n_press,
                  double           x,
                  double           y,
                  SitWidget       *widget)
{
  if (sit_widget_get_focus_on_click (widget) && !sit_widget_has_focus (widget))
    sit_widget_grab_focus (widget);
}

static void
click_released_cb (SitGestureClick *gesture,
                   guint            n_press,
                   double           x,
                   double           y,
                   SitWidget       *widget)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (widget);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  if (priv->active && (priv->group_prev || priv->group_next))
    return;

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
  if  (sit_widget_is_sensitive (widget) &&
       sit_widget_contains (widget, x, y))
    {
      if (priv->action_helper)
        sit_action_helper_activate (priv->action_helper);
      else
        sit_check_button_set_active (self, !priv->active);
    }
}

static void
update_accessible_state (SitCheckButton *check_button)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (check_button);

  SitAccessibleTristate checked_state;

  if (priv->inconsistent)
    checked_state = SIT_ACCESSIBLE_TRISTATE_MIXED;
  else if (priv->active)
    checked_state = SIT_ACCESSIBLE_TRISTATE_TRUE;
  else
    checked_state = SIT_ACCESSIBLE_TRISTATE_FALSE;

  sit_accessible_update_state (SIT_ACCESSIBLE (check_button),
                               SIT_ACCESSIBLE_STATE_CHECKED, checked_state,
                               -1);
}


static SitCheckButton *
get_group_next (SitCheckButton *self)
{
  return ((SitCheckButtonPrivate *)sit_check_button_get_instance_private (self))->group_next;
}

static SitCheckButton *
get_group_prev (SitCheckButton *self)
{
  return ((SitCheckButtonPrivate *)sit_check_button_get_instance_private (self))->group_prev;
}

static SitCheckButton *
get_group_first (SitCheckButton *self)
{
  SitCheckButton *group_first = NULL;
  SitCheckButton *iter;

  /* Find first in group */
  iter = self;
  while (iter)
    {
      group_first = iter;

      iter = get_group_prev (iter);
      if (!iter)
        break;
    }

  g_assert (group_first);

  return group_first;
}

static SitCheckButton *
get_group_active_button (SitCheckButton *self)
{
  SitCheckButton *iter;

  for (iter = get_group_first (self); iter; iter = get_group_next (iter))
    {
      if (sit_check_button_get_active (iter))
        return iter;
    }

  return NULL;
}

static void
sit_check_button_state_flags_changed (SitWidget     *widget,
                                      SitStateFlags  previous_flags)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (widget);
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);
  SitStateFlags state = sit_widget_get_state_flags (SIT_WIDGET (self));

  sit_widget_set_state_flags (priv->indicator_widget, state, TRUE);

  SIT_WIDGET_CLASS (sit_check_button_parent_class)->state_flags_changed (widget, previous_flags);
}

static gboolean
sit_check_button_focus (SitWidget         *widget,
                        SitDirectionType   direction)
{
  SitCheckButton *self = SIT_CHECK_BUTTON (widget);

  if (sit_widget_is_focus (widget))
    {
      SitCheckButton *iter;
      GPtrArray *child_array;
      SitWidget *new_focus = NULL;
      guint index;
      gboolean found;
      guint i;

      if (direction == SIT_DIR_TAB_FORWARD ||
          direction == SIT_DIR_TAB_BACKWARD)
        return FALSE;

      child_array = g_ptr_array_new ();
      for (iter = get_group_first (self); iter; iter = get_group_next (iter))
        g_ptr_array_add (child_array, iter);

      sit_widget_focus_sort (widget, direction, child_array);
      found = g_ptr_array_find (child_array, widget, &index);

      if (found)
        {
          /* Start at the *next* widget in the list */
          if (index < child_array->len - 1)
            index ++;
        }
      else
        {
          /* Search from the start of the list */
          index = 0;
        }

      for (i = index; i < child_array->len; i ++)
        {
          SitWidget *child = g_ptr_array_index (child_array, i);

          if (sit_widget_get_mapped (child) && sit_widget_is_sensitive (child))
            {
              new_focus = child;
              break;
            }
        }

      g_ptr_array_free (child_array, TRUE);

      if (new_focus && new_focus != widget)
        {
          sit_widget_grab_focus (new_focus);
          sit_widget_activate (new_focus);
          return TRUE;
        }
      return FALSE;
    }
  else
    {
      SitCheckButton *active_button;

      active_button = get_group_active_button (self);
      if (active_button && active_button != self)
        return FALSE;

      sit_widget_grab_focus (widget);
      return TRUE;
    }
}

static void
sit_check_button_real_set_child (SitCheckButton *self,
                                 SitWidget      *child,
                                 guint           child_type)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_if_fail (SIT_IS_CHECK_BUTTON (self));

  g_clear_pointer (&priv->child, sit_widget_unparent);

  priv->child = child;

  if (priv->child)
    {
      sit_widget_set_parent (priv->child, SIT_WIDGET (self));
      sit_widget_insert_after (priv->child, SIT_WIDGET (self), priv->indicator_widget);
    }

  if (child_type == priv->child_type)
    return;

  priv->child_type = child_type;
  if (child_type != LABEL_CHILD)
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_LABEL]);
  else
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CHILD]);

}

static void
sit_check_button_real_activate (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  if (priv->active && (priv->group_prev || priv->group_next))
    return;

  if (priv->action_helper)
    sit_action_helper_activate (priv->action_helper);
  else
    sit_check_button_set_active (self, !sit_check_button_get_active (self));
}

static void
sit_check_button_class_init (SitCheckButtonClass *class)
{
  const guint activate_keyvals[] = {
    GDK_KEY_space,
    GDK_KEY_KP_Space,
    GDK_KEY_Return,
    GDK_KEY_ISO_Enter,
    GDK_KEY_KP_Enter
  };
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  SitShortcutAction *activate_action;

  object_class->dispose = sit_check_button_dispose;
  object_class->set_property = sit_check_button_set_property;
  object_class->get_property = sit_check_button_get_property;

  widget_class->state_flags_changed = sit_check_button_state_flags_changed;
  widget_class->focus = sit_check_button_focus;

  class->activate = sit_check_button_real_activate;

  /**
   * SitCheckButton:active:
   *
   * If the check button is active.
   *
   * Setting `active` to %TRUE will add the `:checked:` state to both
   * the check button and the indicator CSS node.
   */
  props[PROP_ACTIVE] =
      g_param_spec_boolean ("active", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitCheckButton:group:
   *
   * The check button whose group this widget belongs to.
   */
  props[PROP_GROUP] =
      g_param_spec_object ("group", NULL, NULL,
                           SIT_TYPE_CHECK_BUTTON,
                           SIT_PARAM_WRITABLE);

  /**
   * SitCheckButton:label:
   *
   * Text of the label inside the check button, if it contains a label widget.
   */
  props[PROP_LABEL] =
    g_param_spec_string ("label", NULL, NULL,
                         NULL,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitCheckButton:inconsistent:
   *
   * If the check button is in an “in between” state.
   *
   * The inconsistent state only affects visual appearance,
   * not the semantics of the button.
   */
  props[PROP_INCONSISTENT] =
      g_param_spec_boolean ("inconsistent", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitCheckButton:use-underline:
   *
   * If set, an underline in the text indicates that the following
   * character is to be used as mnemonic.
   */
  props[PROP_USE_UNDERLINE] =
      g_param_spec_boolean ("use-underline", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitCheckButton:child:
   *
   * The child widget.
   *
   * Since: 4.8
   */
  props[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  g_object_class_override_property (object_class, PROP_ACTION_NAME, "action-name");
  g_object_class_override_property (object_class, PROP_ACTION_TARGET, "action-target");

  /**
   * SitCheckButton::toggled:
   *
   * Emitted when the buttons's [property@Sit.CheckButton:active]
   * property changes.
   */
  signals[TOGGLED] =
    g_signal_new (I_("toggled"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitCheckButtonClass, toggled),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitCheckButton::activate:
   * @widget: the object which received the signal.
   *
   * Emitted to when the check button is activated.
   *
   * The `::activate` signal on `SitCheckButton` is an action signal and
   * emitting it causes the button to animate press then release.
   *
   * Applications should never connect to this signal, but use the
   * [signal@Sit.CheckButton::toggled] signal.
   *
   * The default bindings for this signal are all forms of the
   * <kbd>␣</kbd> and <kbd>Enter</kbd> keys.
   *
   * Since: 4.2
   */
  signals[ACTIVATE] =
      g_signal_new (I_ ("activate"),
                    G_OBJECT_CLASS_TYPE (object_class),
                    G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                    G_STRUCT_OFFSET (SitCheckButtonClass, activate),
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE, 0);

  sit_widget_class_set_activate_signal (widget_class, signals[ACTIVATE]);

  activate_action = sit_signal_action_new ("activate");
  for (guint i = 0; i < G_N_ELEMENTS (activate_keyvals); i++)
    {
      SitShortcut *activate_shortcut = sit_shortcut_new (sit_keyval_trigger_new (activate_keyvals[i], 0),
                                                         g_object_ref (activate_action));

      sit_widget_class_add_shortcut (widget_class, activate_shortcut);
      g_object_unref (activate_shortcut);
    }
  g_object_unref (activate_action);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("checkbutton"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_CHECKBOX);
}

static void
sit_check_button_init (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);
  SitGesture *gesture;

  sit_widget_set_receives_default (SIT_WIDGET (self), FALSE);
  priv->indicator_widget = sit_builtin_icon_new ("check");
  sit_widget_set_halign (priv->indicator_widget, SIT_ALIGN_CENTER);
  sit_widget_set_valign (priv->indicator_widget, SIT_ALIGN_CENTER);
  sit_widget_set_parent (priv->indicator_widget, SIT_WIDGET (self));

  update_accessible_state (self);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture), FALSE);
  sit_gesture_single_set_exclusive (SIT_GESTURE_SINGLE (gesture), TRUE);
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), GDK_BUTTON_PRIMARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (click_pressed_cb), self);
  g_signal_connect (gesture, "released", G_CALLBACK (click_released_cb), self);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture), SIT_PHASE_CAPTURE);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);
}

/**
 * sit_check_button_new:
 *
 * Creates a new `SitCheckButton`.
 *
 * Returns: a new `SitCheckButton`
 */
SitWidget *
sit_check_button_new (void)
{
  return g_object_new (SIT_TYPE_CHECK_BUTTON, NULL);
}

/**
 * sit_check_button_new_with_label:
 * @label: (nullable): the text for the check button.
 *
 * Creates a new `SitCheckButton` with the given text.
 *
 * Returns: a new `SitCheckButton`
 */
SitWidget*
sit_check_button_new_with_label (const char *label)
{
  return g_object_new (SIT_TYPE_CHECK_BUTTON, "label", label, NULL);
}

/**
 * sit_check_button_new_with_mnemonic:
 * @label: (nullable): The text of the button, with an underscore
 *   in front of the mnemonic character
 *
 * Creates a new `SitCheckButton` with the given text and a mnemonic.
 *
 * Returns: a new `SitCheckButton`
 */
SitWidget*
sit_check_button_new_with_mnemonic (const char *label)
{
  return g_object_new (SIT_TYPE_CHECK_BUTTON,
                       "label", label,
                       "use-underline", TRUE,
                       NULL);
}

/**
 * sit_check_button_set_inconsistent:
 * @check_button: a `SitCheckButton`
 * @inconsistent: %TRUE if state is inconsistent
 *
 * Sets the `SitCheckButton` to inconsistent state.
 *
 * You should turn off the inconsistent state again if the user checks
 * the check button. This has to be done manually.
 */
void
sit_check_button_set_inconsistent (SitCheckButton *check_button,
                                   gboolean        inconsistent)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (check_button);

  g_return_if_fail (SIT_IS_CHECK_BUTTON (check_button));

  inconsistent = !!inconsistent;
  if (priv->inconsistent != inconsistent)
    {
      priv->inconsistent = inconsistent;

      if (inconsistent)
        {
          sit_widget_set_state_flags (SIT_WIDGET (check_button), SIT_STATE_FLAG_INCONSISTENT, FALSE);
          sit_widget_set_state_flags (priv->indicator_widget, SIT_STATE_FLAG_INCONSISTENT, FALSE);
        }
      else
        {
          sit_widget_unset_state_flags (SIT_WIDGET (check_button), SIT_STATE_FLAG_INCONSISTENT);
          sit_widget_unset_state_flags (priv->indicator_widget, SIT_STATE_FLAG_INCONSISTENT);
        }

      update_accessible_state (check_button);

      g_object_notify_by_pspec (G_OBJECT (check_button), props[PROP_INCONSISTENT]);
    }
}

/**
 * sit_check_button_get_inconsistent:
 * @check_button: a `SitCheckButton`
 *
 * Returns whether the check button is in an inconsistent state.
 *
 * Returns: %TRUE if @check_button is currently in an inconsistent state
 */
gboolean
sit_check_button_get_inconsistent (SitCheckButton *check_button)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (check_button);

  g_return_val_if_fail (SIT_IS_CHECK_BUTTON (check_button), FALSE);

  return priv->inconsistent;
}

/**
 * sit_check_button_get_active:
 * @self: a `SitCheckButton`
 *
 * Returns whether the check button is active.
 *
 * Returns: whether the check button is active
 */
gboolean
sit_check_button_get_active (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_CHECK_BUTTON (self), FALSE);

  return priv->active;
}

/**
 * sit_check_button_set_active:
 * @self: a `SitCheckButton`
 * @setting: the new value to set
 *
 * Changes the check buttons active state.
 */
void
sit_check_button_set_active (SitCheckButton *self,
                             gboolean       setting)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_if_fail (SIT_IS_CHECK_BUTTON (self));

  setting = !!setting;

  if (setting == priv->active)
    return;

  if (setting)
    {
      sit_widget_set_state_flags (SIT_WIDGET (self), SIT_STATE_FLAG_CHECKED, FALSE);
      sit_widget_set_state_flags (priv->indicator_widget, SIT_STATE_FLAG_CHECKED, FALSE);
    }
  else
    {
      sit_widget_unset_state_flags (SIT_WIDGET (self), SIT_STATE_FLAG_CHECKED);
      sit_widget_unset_state_flags (priv->indicator_widget, SIT_STATE_FLAG_CHECKED);
    }

  if (setting && (priv->group_prev || priv->group_next))
    {
      SitCheckButton *group_first = NULL;
      SitCheckButton *iter;

      group_first = get_group_first (self);
      g_assert (group_first);

      /* Set all buttons in group to !active */
      for (iter = group_first; iter; iter = get_group_next (iter))
        sit_check_button_set_active (iter, FALSE);

      /* ... and the next code block will set this one to active */
    }

  priv->active = setting;
  update_accessible_state (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ACTIVE]);
  g_signal_emit (self, signals[TOGGLED], 0);
}

/**
 * sit_check_button_get_label:
 * @self: a `SitCheckButton`
 *
 * Returns the label of the check button or `NULL` if [property@CheckButton:child] is set.
 *
 * Returns: (nullable) (transfer none): The label @self shows next
 *   to the indicator. If no label is shown, %NULL will be returned.
 */
const char *
sit_check_button_get_label (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_CHECK_BUTTON (self), "");

  if (priv->child_type == LABEL_CHILD && priv->child != NULL)
    return sit_label_get_label (SIT_LABEL (priv->child));

  return NULL;
}

/**
 * sit_check_button_set_label:
 * @self: a `SitCheckButton`
 * @label: (nullable): The text shown next to the indicator, or %NULL
 *   to show no text
 *
 * Sets the text of @self.
 *
 * If [property@Sit.CheckButton:use-underline] is %TRUE, an underscore
 * in @label is interpreted as mnemonic indicator, see
 * [method@Sit.CheckButton.set_use_underline] for details on this behavior.
 */
void
sit_check_button_set_label (SitCheckButton *self,
                            const char     *label)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);
  SitWidget *child;

  g_return_if_fail (SIT_IS_CHECK_BUTTON (self));

  g_object_freeze_notify (G_OBJECT (self));

  if (label == NULL || label[0] == '\0')
    {
      sit_check_button_real_set_child (self, NULL, LABEL_CHILD);
      sit_widget_remove_css_class (SIT_WIDGET (self), "text-button");
    }
  else
    {
      if (priv->child_type != LABEL_CHILD || priv->child == NULL)
        {
          child = sit_label_new (NULL);
          sit_widget_set_hexpand (child, TRUE);
          sit_label_set_xalign (SIT_LABEL (child), 0.0f);
          if (priv->use_underline)
            sit_label_set_use_underline (SIT_LABEL (child), priv->use_underline);
          sit_check_button_real_set_child (self, SIT_WIDGET (child), LABEL_CHILD);
        }

      sit_widget_add_css_class (SIT_WIDGET (self), "text-button");
      sit_label_set_label (SIT_LABEL (priv->child), label);
    }

  /* Use the processed text from the label widget for accessibility,
   * which strips mnemonics when use_underline is enabled */
  if (priv->child_type == LABEL_CHILD && priv->child != NULL)
    {
      const char *text = sit_label_get_text (SIT_LABEL (priv->child));
      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, text,
                                      -1);
    }
  else
    {
      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, label,
                                      -1);
    }

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_LABEL]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_check_button_set_group:
 * @self: a `SitCheckButton`
 * @group: (nullable) (transfer none): another `SitCheckButton` to
 *   form a group with
 *
 * Adds @self to the group of @group.
 *
 * In a group of multiple check buttons, only one button can be active
 * at a time. The behavior of a checkbutton in a group is also commonly
 * known as a *radio button*.
 *
 * Setting the group of a check button also changes the css name of the
 * indicator widget's CSS node to 'radio'.
 *
 * Setting up groups in a cycle leads to undefined behavior.
 *
 * Note that the same effect can be achieved via the [iface@Sit.Actionable]
 * API, by using the same action with parameter type and state type 's'
 * for all buttons in the group, and giving each button its own target
 * value.
 */
void
sit_check_button_set_group (SitCheckButton *self,
                            SitCheckButton *group)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);
  SitCheckButtonPrivate *group_priv;

  g_return_if_fail (SIT_IS_CHECK_BUTTON (self));
  g_return_if_fail (self != group);

  if (!group)
    {
      if (priv->group_prev)
        {
          SitCheckButtonPrivate *p = sit_check_button_get_instance_private (priv->group_prev);
          p->group_next = priv->group_next;
        }
      if (priv->group_next)
        {
          SitCheckButtonPrivate *p = sit_check_button_get_instance_private (priv->group_next);
          p->group_prev = priv->group_prev;
        }

      priv->group_next = NULL;
      priv->group_prev = NULL;

      update_button_role (self, SIT_BUTTON_ROLE_CHECK);

      force_set_accessible_role (self, SIT_ACCESSIBLE_ROLE_CHECKBOX);

      return;
    }

  if (priv->group_next == group)
    return;

  group_priv = sit_check_button_get_instance_private (group);

  priv->group_prev = NULL;
  if (group_priv->group_prev)
    {
      SitCheckButtonPrivate *prev = sit_check_button_get_instance_private (group_priv->group_prev);

      prev->group_next = self;
      priv->group_prev = group_priv->group_prev;
    }

  group_priv->group_prev = self;
  priv->group_next = group;

  update_button_role (self, SIT_BUTTON_ROLE_RADIO);
  update_button_role (group, SIT_BUTTON_ROLE_RADIO);

  force_set_accessible_role (self, SIT_ACCESSIBLE_ROLE_RADIO);
  force_set_accessible_role (group, SIT_ACCESSIBLE_ROLE_RADIO);

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_GROUP]);
}

/**
 * sit_check_button_get_use_underline:
 * @self: a `SitCheckButton`
 *
 * Returns whether underlines in the label indicate mnemonics.
 *
 * Returns: The value of the [property@Sit.CheckButton:use-underline] property.
 *   See [method@Sit.CheckButton.set_use_underline] for details on how to set
 *   a new value.
 */
gboolean
sit_check_button_get_use_underline (SitCheckButton *self)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_CHECK_BUTTON (self), FALSE);

  return priv->use_underline;
}

/**
 * sit_check_button_set_use_underline:
 * @self: a `SitCheckButton`
 * @setting: the new value to set
 *
 * Sets whether underlines in the label indicate mnemonics.
 *
 * If @setting is %TRUE, an underscore character in @self's label
 * indicates a mnemonic accelerator key. This behavior is similar
 * to [property@Sit.Label:use-underline].
 */
void
sit_check_button_set_use_underline (SitCheckButton *self,
                                    gboolean       setting)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (self);

  g_return_if_fail (SIT_IS_CHECK_BUTTON (self));

  setting = !!setting;

  if (setting == priv->use_underline)
    return;

  priv->use_underline = setting;
  if (priv->child_type == LABEL_CHILD && priv->child != NULL)
    sit_label_set_use_underline (SIT_LABEL (priv->child), priv->use_underline);

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_USE_UNDERLINE]);
}

/**
 * sit_check_button_set_child:
 * @button: a `SitCheckButton`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @button.
 *
 * Note that by using this API, you take full responsibility for setting
 * up the proper accessibility label and description information for @button.
 * Most likely, you'll either set the accessibility label or description
 * for @button explicitly, or you'll set a labelled-by or described-by
 * relations from @child to @button.
 *
 * Since: 4.8
 */
void
sit_check_button_set_child (SitCheckButton *button,
                            SitWidget      *child)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (button);

  g_return_if_fail (SIT_IS_CHECK_BUTTON (button));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_object_freeze_notify (G_OBJECT (button));

  sit_widget_remove_css_class (SIT_WIDGET (button), "text-button");

  sit_check_button_real_set_child (button, child, WIDGET_CHILD);

  g_object_notify_by_pspec (G_OBJECT (button), props[PROP_CHILD]);

  g_object_thaw_notify (G_OBJECT (button));
}

/**
 * sit_check_button_get_child:
 * @button: a `SitCheckButton`
 *
 * Gets the child widget of @button or `NULL` if [property@CheckButton:label] is set.
 *
 * Returns: (nullable) (transfer none): the child widget of @button
 *
 * Since: 4.8
 */
SitWidget *
sit_check_button_get_child (SitCheckButton *button)
{
  SitCheckButtonPrivate *priv = sit_check_button_get_instance_private (button);

  g_return_val_if_fail (SIT_IS_CHECK_BUTTON (button), NULL);

  if (priv->child_type == WIDGET_CHILD)
    return priv->child;

  return NULL;
}
