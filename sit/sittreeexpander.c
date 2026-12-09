/*
 * Copyright © 2019 Benjamin Otte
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

#include "sittreeexpander.h"

#include "sitaccessible.h"
#include "sitboxlayout.h"
#include "sitbuiltiniconprivate.h"
#include "sitdropcontrollermotion.h"
#include "sitenums.h"
#include "sitgestureclick.h"
#include <glib/gi18n-lib.h>
#include "sittreelistmodel.h"
#include "sitprivate.h"

/**
 * SitTreeExpander:
 *
 * Provides an expander for a tree-like list.
 *
 * It is typically placed as a bottommost child into a `SitListView`
 * to allow users to expand and collapse children in a list with a
 * [class@Sit.TreeListModel]. `SitTreeExpander` provides the common UI
 * elements, gestures and keybindings for this purpose.
 *
 * On top of this, the "listitem.expand", "listitem.collapse" and
 * "listitem.toggle-expand" actions are provided to allow adding custom
 * UI for managing expanded state.
 *
 * It is important to mention that you want to set the
 * [property@Sit.ListItem:focusable] property to FALSE when using this
 * widget, as you want the keyboard focus to be in the treexpander, and not
 * inside the list to make use of the keybindings.
 *
 * The `SitTreeListModel` must be set to not be passthrough. Then it
 * will provide [class@Sit.TreeListRow] items which can be set via
 * [method@Sit.TreeExpander.set_list_row] on the expander.
 * The expander will then watch that row item automatically.
 * [method@Sit.TreeExpander.set_child] sets the widget that displays
 * the actual row contents.
 *
 * `SitTreeExpander` can be modified with properties such as
 * [property@Sit.TreeExpander:indent-for-icon],
 * [property@Sit.TreeExpander:indent-for-depth], and
 * [property@Sit.TreeExpander:hide-expander] to achieve a different appearance.
 * This can even be done to influence individual rows, for example by binding
 * the [property@Sit.TreeExpander:hide-expander] property to the item count of
 * the model of the treelistrow, to hide the expander for rows without children,
 * even if the row is expandable.
 *
 * ## Shortcuts and Gestures
 *
 * `SitTreeExpander` supports the following keyboard shortcuts:
 *
 * - <kbd>+</kbd> or <kbd>*</kbd> expands the expander.
 * - <kbd>-</kbd> or <kbd>/</kbd> collapses the expander.
 * - Left and right arrow keys, when combined with <kbd>Shift</kbd> or
 *   <kbd>Ctrl</kbd>+<kbd>Shift</kbd>, will expand or collapse, depending on
 *   the locale's text direction.
 * - <kbd>Ctrl</kbd>+<kbd>␣</kbd> toggles the expander state.
 *
 * The row can also expand on drag gestures.
 *
 * ## Actions
 *
 * `SitTreeExpander` defines a set of built-in actions:
 *
 * - `listitem.expand` expands the expander if it can be expanded.
 * - `listitem.collapse` collapses the expander.
 * - `listitem.toggle-expand` tries to expand the expander if it was collapsed
 *   or collapses it if it was expanded.
 *
 * ## CSS nodes
 *
 * ```
 * treeexpander
 * ├── [indent]*
 * ├── [expander]
 * ╰── <child>
 * ```
 *
 * `SitTreeExpander` has zero or one CSS nodes with the name "expander" that
 * should display the expander icon. The node will be `:checked` when it
 * is expanded. If the node is not expandable, an "indent" node will be
 * displayed instead.
 *
 * For every level of depth, another "indent" node is prepended.
 *
 * ## Accessibility
 *
 * Until SIT 4.10, `SitTreeExpander` used the [enum@Sit.AccessibleRole.group] role.
 *
 * Since SIT 4.12, `SitTreeExpander` uses the [enum@Sit.AccessibleRole.button] role.
 * Toggling it will change the `SIT_ACCESSIBLE_STATE_EXPANDED` state.
 */

struct _SitTreeExpander
{
  SitWidget parent_instance;

  SitTreeListRow *list_row;
  SitWidget *child;

  SitWidget *expander_icon;
  guint notify_handler;

  gboolean hide_expander;
  gboolean indent_for_depth;
  gboolean indent_for_icon;

  guint expand_timer;
};

enum
{
  PROP_0,
  PROP_CHILD,
  PROP_HIDE_EXPANDER,
  PROP_INDENT_FOR_DEPTH,
  PROP_INDENT_FOR_ICON,
  PROP_ITEM,
  PROP_LIST_ROW,

  N_PROPS
};

G_DEFINE_TYPE (SitTreeExpander, sit_tree_expander, SIT_TYPE_WIDGET)

static GParamSpec *properties[N_PROPS] = { NULL, };


static void
sit_tree_expander_click_gesture_released (SitGestureClick *gesture,
                                          int              n_press,
                                          double           x,
                                          double           y,
                                          gpointer         unused)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));

  if (sit_widget_contains (widget, x, y))
    {
      sit_widget_activate_action (widget, "listitem.toggle-expand", NULL);
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
    }
}

static void
sit_tree_expander_update_for_list_row (SitTreeExpander *self)
{
  if (self->list_row == NULL)
    {
      SitWidget *child;

      for (child = sit_widget_get_first_child (SIT_WIDGET (self));
           child != self->child;
           child = sit_widget_get_first_child (SIT_WIDGET (self)))
        {
          sit_widget_unparent (child);
        }
      self->expander_icon = NULL;

      sit_accessible_reset_state (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_STATE_EXPANDED);
    }
  else
    {
      SitWidget *child;
      guint i, depth;

      depth = self->indent_for_depth ? sit_tree_list_row_get_depth (self->list_row) : 0;
      if (sit_tree_list_row_is_expandable (self->list_row) && !self->hide_expander)
        {
          if (self->expander_icon == NULL)
            {
              SitGesture *gesture;

              self->expander_icon =
                g_object_new (SIT_TYPE_BUILTIN_ICON,
                              "css-name", "expander",
                              "accessible-role", SIT_ACCESSIBLE_ROLE_NONE,
                              NULL);

              gesture = sit_gesture_click_new ();
              sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                                          SIT_PHASE_BUBBLE);
              sit_gesture_single_set_touch_only (SIT_GESTURE_SINGLE (gesture),
                                                 FALSE);
              sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture),
                                             SIT_BUTTON_PRIMARY);
              g_signal_connect (gesture, "released",
                                G_CALLBACK (sit_tree_expander_click_gesture_released), NULL);
              sit_widget_add_controller (self->expander_icon, SIT_EVENT_CONTROLLER (gesture));

              sit_widget_insert_before (self->expander_icon,
                                        SIT_WIDGET (self),
                                        self->child);
            }

          if (sit_tree_list_row_get_expanded (self->list_row))
            {
              sit_widget_set_state_flags (self->expander_icon, SIT_STATE_FLAG_CHECKED, FALSE);
              sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                           SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                           -1);
            }
          else
            {
              sit_widget_unset_state_flags (self->expander_icon, SIT_STATE_FLAG_CHECKED);
              sit_accessible_update_state (SIT_ACCESSIBLE (self),
                                           SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                           -1);
            }

          child = sit_widget_get_prev_sibling (self->expander_icon);
        }
      else
        {
          g_clear_pointer (&self->expander_icon, sit_widget_unparent);

          if (self->indent_for_icon)
            depth++;

          if (self->child)
            child = sit_widget_get_prev_sibling (self->child);
          else
            child = sit_widget_get_last_child (SIT_WIDGET (self));
        }

      for (i = 0; i < depth; i++)
        {
          if (child)
            child = sit_widget_get_prev_sibling (child);
          else
            {
              SitWidget *indent =
                g_object_new (SIT_TYPE_BUILTIN_ICON,
                              "css-name", "indent",
                              "accessible-role", SIT_ACCESSIBLE_ROLE_PRESENTATION,
                              NULL);

              sit_widget_insert_after (indent, SIT_WIDGET (self), NULL);
            }
        }

      /* The level property is >= 1 */
      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_LEVEL, depth + 1,
                                      -1);

      while (child)
        {
          SitWidget *prev = sit_widget_get_prev_sibling (child);
          sit_widget_unparent (child);
          child = prev;
        }
    }
}

static void
sit_tree_expander_list_row_notify_cb (SitTreeListRow  *list_row,
                                      GParamSpec      *pspec,
                                      SitTreeExpander *self)
{
  if (pspec->name == g_intern_static_string ("expanded"))
    {
      if (self->expander_icon)
        {
          if (sit_tree_list_row_get_expanded (list_row))
            {
              sit_widget_set_state_flags (self->expander_icon, SIT_STATE_FLAG_CHECKED, FALSE);
              sit_accessible_update_state (SIT_ACCESSIBLE (self->expander_icon),
                                           SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                                           -1);
            }
          else
            {
              sit_widget_unset_state_flags (self->expander_icon, SIT_STATE_FLAG_CHECKED);
              sit_accessible_update_state (SIT_ACCESSIBLE (self->expander_icon),
                                           SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                                           -1);
            }
        }
    }
  else if (pspec->name == g_intern_static_string ("item"))
    {
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ITEM]);
    }
  else
    {
      /* can this happen other than when destroying the row? */
      sit_tree_expander_update_for_list_row (self);
    }
}

static gboolean
sit_tree_expander_focus (SitWidget        *widget,
                         SitDirectionType  direction)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  /* The idea of this function is the following:
   * 1. If any child can take focus, do not ever attempt
   *    to take focus.
   * 2. Otherwise, if this item is selectable or activatable,
   *    allow focusing this widget.
   *
   * This makes sure every item in a list is focusable for
   * activation and selection handling, but no useless widgets
   * get focused and moving focus is as fast as possible.
   */
  if (self->child)
    {
      if (sit_widget_get_focus_child (widget))
        return FALSE;
      if (sit_widget_child_focus (self->child, direction))
        return TRUE;
    }

  if (sit_widget_is_focus (widget))
    return FALSE;

  if (!sit_widget_get_focusable (widget))
    return FALSE;

  sit_widget_grab_focus (widget);

  return TRUE;
}

static gboolean
sit_tree_expander_grab_focus (SitWidget *widget)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  if (self->child && sit_widget_grab_focus (self->child))
    return TRUE;

  return SIT_WIDGET_CLASS (sit_tree_expander_parent_class)->grab_focus (widget);
}

static void
sit_tree_expander_clear_list_row (SitTreeExpander *self)
{
  if (self->list_row == NULL)
    return;

  g_signal_handler_disconnect (self->list_row, self->notify_handler);
  self->notify_handler = 0;
  g_clear_object (&self->list_row);
}

static void
sit_tree_expander_dispose (GObject *object)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (object);

  if (self->expand_timer)
    {
      g_source_remove (self->expand_timer);
      self->expand_timer = 0;
    }

  sit_tree_expander_clear_list_row (self);
  sit_tree_expander_update_for_list_row (self);

  g_clear_pointer (&self->child, sit_widget_unparent);

  g_assert (self->expander_icon == NULL);

  G_OBJECT_CLASS (sit_tree_expander_parent_class)->dispose (object);
}

static void
sit_tree_expander_get_property (GObject    *object,
                                guint       property_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (object);

  switch (property_id)
    {
    case PROP_CHILD:
      g_value_set_object (value, self->child);
      break;

    case PROP_HIDE_EXPANDER:
      g_value_set_boolean (value, sit_tree_expander_get_hide_expander (self));
      break;

    case PROP_INDENT_FOR_DEPTH:
      g_value_set_boolean (value, sit_tree_expander_get_indent_for_depth (self));
      break;

    case PROP_INDENT_FOR_ICON:
      g_value_set_boolean (value, sit_tree_expander_get_indent_for_icon (self));
      break;

    case PROP_ITEM:
      g_value_take_object (value, sit_tree_expander_get_item (self));
      break;

    case PROP_LIST_ROW:
      g_value_set_object (value, self->list_row);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_tree_expander_set_property (GObject      *object,
                                guint         property_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (object);

  switch (property_id)
    {
    case PROP_CHILD:
      sit_tree_expander_set_child (self, g_value_get_object (value));
      break;

    case PROP_HIDE_EXPANDER:
      sit_tree_expander_set_hide_expander (self, g_value_get_boolean (value));
      break;

    case PROP_INDENT_FOR_DEPTH:
      sit_tree_expander_set_indent_for_depth (self, g_value_get_boolean (value));
      break;

    case PROP_INDENT_FOR_ICON:
      sit_tree_expander_set_indent_for_icon (self, g_value_get_boolean (value));
      break;

    case PROP_LIST_ROW:
      sit_tree_expander_set_list_row (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_tree_expander_expand (SitWidget  *widget,
                          const char *action_name,
                          GVariant   *parameter)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  if (self->list_row == NULL)
    return;

  sit_tree_list_row_set_expanded (self->list_row, TRUE);
}

static void
sit_tree_expander_collapse (SitWidget  *widget,
                            const char *action_name,
                            GVariant   *parameter)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  if (self->list_row == NULL)
    return;

  sit_tree_list_row_set_expanded (self->list_row, FALSE);
}

static void
sit_tree_expander_toggle_expand (SitWidget  *widget,
                                 const char *action_name,
                                 GVariant   *parameter)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);
  gboolean expand;

  if (self->list_row == NULL)
    return;

  expand = !sit_tree_list_row_get_expanded (self->list_row);

  if (expand)
    sit_widget_activate_action (widget, "listitem.scroll-to", NULL);

  sit_tree_list_row_set_expanded (self->list_row, expand);
}

static gboolean
expand_collapse_right (SitWidget *widget,
                       GVariant  *args,
                       gpointer   unused)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  if (self->list_row == NULL)
    return FALSE;

  sit_tree_list_row_set_expanded (self->list_row, sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL);

  return TRUE;
}

static gboolean
expand_collapse_left (SitWidget *widget,
                      GVariant  *args,
                      gpointer   unused)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (widget);

  if (self->list_row == NULL)
    return FALSE;

  sit_tree_list_row_set_expanded (self->list_row, sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL);

  return TRUE;
}

static void
sit_tree_expander_class_init (SitTreeExpanderClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  widget_class->focus = sit_tree_expander_focus;
  widget_class->grab_focus = sit_tree_expander_grab_focus;

  gobject_class->dispose = sit_tree_expander_dispose;
  gobject_class->get_property = sit_tree_expander_get_property;
  gobject_class->set_property = sit_tree_expander_set_property;

  /**
   * SitTreeExpander:child:
   *
   * The child widget with the actual contents.
   */
  properties[PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitTreeExpander:hide-expander:
   *
   * Whether the expander icon should be hidden in a SitTreeListRow.
   * Note that this property simply hides the icon.  The actions and keybinding
   * (i.e. collapse and expand) are not affected by this property.
   *
   * A common use for this property would be to bind to the number of children in a
   * SitTreeListRow's model in order to hide the expander when a row has no children.
   *
   * Since: 4.10
   */
  properties[PROP_HIDE_EXPANDER] =
      g_param_spec_boolean ("hide-expander", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitTreeExpander:indent-for-depth:
   *
   * TreeExpander indents the child according to its depth.
   *
   * Since: 4.10
   */
  properties[PROP_INDENT_FOR_DEPTH] =
      g_param_spec_boolean ("indent-for-depth", NULL, NULL,
                            TRUE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitTreeExpander:indent-for-icon:
   *
   * TreeExpander indents the child by the width of an expander-icon if it is not expandable.
   *
   * Since: 4.6
   */
  properties[PROP_INDENT_FOR_ICON] =
      g_param_spec_boolean ("indent-for-icon", NULL, NULL,
                            TRUE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitTreeExpander:item:
   *
   * The item held by this expander's row.
   */
  properties[PROP_ITEM] =
      g_param_spec_object ("item", NULL, NULL,
                           G_TYPE_OBJECT,
                           G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitTreeExpander:list-row:
   *
   * The list row to track for expander state.
   */
  properties[PROP_LIST_ROW] =
    g_param_spec_object ("list-row", NULL, NULL,
                         SIT_TYPE_TREE_LIST_ROW,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  /**
   * SitTreeExpander|listitem.expand:
   *
   * Expands the expander if it can be expanded.
   */
  sit_widget_class_install_action (widget_class,
                                   "listitem.expand",
                                   NULL,
                                   sit_tree_expander_expand);

  /**
   * SitTreeExpander|listitem.collapse:
   *
   * Collapses the expander.
   */
  sit_widget_class_install_action (widget_class,
                                   "listitem.collapse",
                                   NULL,
                                   sit_tree_expander_collapse);

  /**
   * SitTreeExpander|listitem.toggle-expand:
   *
   * Tries to expand the expander if it was collapsed or collapses it if
   * it was expanded.
   */
  sit_widget_class_install_action (widget_class,
                                   "listitem.toggle-expand",
                                   NULL,
                                   sit_tree_expander_toggle_expand);

  sit_widget_class_add_binding_action (widget_class, SIT_KEY_plus, 0,
                                       "listitem.expand", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_KP_Add, 0,
                                       "listitem.expand", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_asterisk, 0,
                                       "listitem.expand", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_KP_Multiply, 0,
                                       "listitem.expand", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_minus, 0,
                                       "listitem.collapse", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_KP_Subtract, 0,
                                       "listitem.collapse", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_slash, 0,
                                       "listitem.collapse", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_KP_Divide, 0,
                                       "listitem.collapse", NULL);

  sit_widget_class_add_binding (widget_class, SIT_KEY_Right, SIT_SHIFT_MASK,
                                expand_collapse_right, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_KP_Right, SIT_SHIFT_MASK,
                                expand_collapse_right, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_Right, SIT_CONTROL_MASK | SIT_SHIFT_MASK,
                                expand_collapse_right, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_KP_Right, SIT_CONTROL_MASK | SIT_SHIFT_MASK,
                                expand_collapse_right, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_Left, SIT_SHIFT_MASK,
                                expand_collapse_left, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_KP_Left, SIT_SHIFT_MASK,
                                expand_collapse_left, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_Left, SIT_CONTROL_MASK | SIT_SHIFT_MASK,
                                expand_collapse_left, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_KP_Left, SIT_CONTROL_MASK | SIT_SHIFT_MASK,
                                expand_collapse_left, NULL);

  sit_widget_class_add_binding_action (widget_class, SIT_KEY_space, SIT_CONTROL_MASK,
                                       "listitem.toggle-expand", NULL);
  sit_widget_class_add_binding_action (widget_class, SIT_KEY_KP_Space, SIT_CONTROL_MASK,
                                       "listitem.toggle-expand", NULL);

#if 0
  /* These can't be implements yet. */
  sit_widget_class_add_binding (widget_class, SIT_KEY_BackSpace, 0, go_to_parent_row, NULL, NULL);
  sit_widget_class_add_binding (widget_class, SIT_KEY_BackSpace, SIT_CONTROL_MASK, go_to_parent_row, NULL, NULL);
#endif

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("treeexpander"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_BUTTON);
}

static gboolean
sit_tree_expander_expand_timeout (gpointer data)
{
  SitTreeExpander *self = SIT_TREE_EXPANDER (data);

  if (self->list_row != NULL)
    sit_tree_list_row_set_expanded (self->list_row, TRUE);

  self->expand_timer = 0;

  return G_SOURCE_REMOVE;
}

#define TIMEOUT_EXPAND 500

static void
sit_tree_expander_drag_enter (SitDropControllerMotion *motion,
                              double                   x,
                              double                   y,
                              SitTreeExpander         *self)
{
  if (self->list_row == NULL)
    return;

  if (!sit_tree_list_row_get_expanded (self->list_row) &&
      !self->expand_timer)
    {
      self->expand_timer = g_timeout_add (TIMEOUT_EXPAND, (GSourceFunc) sit_tree_expander_expand_timeout, self);
      sit_source_set_static_name_by_id (self->expand_timer, "[sit] sit_tree_expander_expand_timeout");
    }
}

static void
sit_tree_expander_drag_leave (SitDropControllerMotion *motion,
                              SitTreeExpander         *self)
{
  if (self->expand_timer)
    {
      g_source_remove (self->expand_timer);
      self->expand_timer = 0;
    }
}

static void
sit_tree_expander_init (SitTreeExpander *self)
{
  SitEventController *controller;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);
  self->indent_for_icon = TRUE;
  self->indent_for_depth = TRUE;

  controller = sit_drop_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (sit_tree_expander_drag_enter), self);
  g_signal_connect (controller, "leave", G_CALLBACK (sit_tree_expander_drag_leave), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);
}

/**
 * sit_tree_expander_new:
 *
 * Creates a new `SitTreeExpander`
 *
 * Returns: a new `SitTreeExpander`
 **/
SitWidget *
sit_tree_expander_new (void)
{
  return g_object_new (SIT_TYPE_TREE_EXPANDER,
                       NULL);
}

/**
 * sit_tree_expander_get_child:
 * @self: a `SitTreeExpander`
 *
 * Gets the child widget displayed by @self.
 *
 * Returns: (nullable) (transfer none): The child displayed by @self
 **/
SitWidget *
sit_tree_expander_get_child (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), NULL);

  return self->child;
}

/**
 * sit_tree_expander_set_child:
 * @self: a `SitTreeExpander`
 * @child: (nullable): a `SitWidget`
 *
 * Sets the content widget to display.
 */
void
sit_tree_expander_set_child (SitTreeExpander *self,
                             SitWidget       *child)
{
  g_return_if_fail (SIT_IS_TREE_EXPANDER (self));
  g_return_if_fail (child == NULL || self->child == child || sit_widget_get_parent (child) == NULL);

  if (self->child == child)
    return;

  g_clear_pointer (&self->child, sit_widget_unparent);

  if (child)
    {
      self->child = child;
      sit_widget_set_parent (child, SIT_WIDGET (self));

      sit_accessible_update_relation (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, self->child, NULL,
                                      -1);
    }
  else
    {
      sit_accessible_reset_relation (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_RELATION_LABELLED_BY);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CHILD]);
}

/**
 * sit_tree_expander_get_item:
 * @self: a `SitTreeExpander`
 *
 * Forwards the item set on the `SitTreeListRow` that @self is managing.
 *
 * This call is essentially equivalent to calling:
 *
 * ```c
 * sit_tree_list_row_get_item (sit_tree_expander_get_list_row (@self));
 * ```
 *
 * Returns: (nullable) (transfer full) (type GObject): The item of the row
 */
gpointer
sit_tree_expander_get_item (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), NULL);

  if (self->list_row == NULL)
    return NULL;

  return sit_tree_list_row_get_item (self->list_row);
}

/**
 * sit_tree_expander_get_list_row:
 * @self: a `SitTreeExpander`
 *
 * Gets the list row managed by @self.
 *
 * Returns: (nullable) (transfer none): The list row displayed by @self
 */
SitTreeListRow *
sit_tree_expander_get_list_row (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), NULL);

  return self->list_row;
}

/**
 * sit_tree_expander_set_list_row:
 * @self: a `SitTreeExpander` widget
 * @list_row: (nullable): a `SitTreeListRow`
 *
 * Sets the tree list row that this expander should manage.
 */
void
sit_tree_expander_set_list_row (SitTreeExpander *self,
                                SitTreeListRow  *list_row)
{
  g_return_if_fail (SIT_IS_TREE_EXPANDER (self));
  g_return_if_fail (list_row == NULL || SIT_IS_TREE_LIST_ROW (list_row));

  if (self->list_row == list_row)
    return;

  g_object_freeze_notify (G_OBJECT (self));

  sit_tree_expander_clear_list_row (self);

  if (list_row)
    {
      self->list_row = g_object_ref (list_row);
      self->notify_handler = g_signal_connect (list_row,
                                               "notify",
                                               G_CALLBACK (sit_tree_expander_list_row_notify_cb),
                                               self);
    }

  sit_tree_expander_update_for_list_row (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LIST_ROW]);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ITEM]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_tree_expander_get_indent_for_depth:
 * @self: a `SitTreeExpander`
 *
 * TreeExpander indents each level of depth with an additional indent.
 *
 * Returns: TRUE if the child should be indented . Otherwise FALSE.
 *
 * Since: 4.10
 */
gboolean
sit_tree_expander_get_indent_for_depth (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), FALSE);

  return self->indent_for_depth;
}

/**
 * sit_tree_expander_set_indent_for_depth:
 * @self: a `SitTreeExpander` widget
 * @indent_for_depth: TRUE if the child should be indented. Otherwise FALSE.
 *
 * Sets if the TreeExpander should indent the child according to its depth.
 *
 * Since: 4.10
 */
void
sit_tree_expander_set_indent_for_depth (SitTreeExpander *self,
                                        gboolean         indent_for_depth)
{
  g_return_if_fail (SIT_IS_TREE_EXPANDER (self));

  if (indent_for_depth == self->indent_for_depth)
    return;

  self->indent_for_depth = indent_for_depth;

  sit_tree_expander_update_for_list_row (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INDENT_FOR_DEPTH]);
}

/**
 * sit_tree_expander_get_indent_for_icon:
 * @self: a `SitTreeExpander`
 *
 * TreeExpander indents the child by the width of an expander-icon if it is not expandable.
 *
 * Returns: TRUE if the child should be indented when not expandable. Otherwise FALSE.
 *
 * Since: 4.6
 */
gboolean
sit_tree_expander_get_indent_for_icon (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), FALSE);

  return self->indent_for_icon;
}

/**
 * sit_tree_expander_set_indent_for_icon:
 * @self: a `SitTreeExpander` widget
 * @indent_for_icon: TRUE if the child should be indented without expander. Otherwise FALSE.
 *
 * Sets if the TreeExpander should indent the child by the width of an expander-icon when it is not expandable.
 *
 * Since: 4.6
 */
void
sit_tree_expander_set_indent_for_icon (SitTreeExpander *self,
                                       gboolean         indent_for_icon)
{
  g_return_if_fail (SIT_IS_TREE_EXPANDER (self));

  if (indent_for_icon == self->indent_for_icon)
    return;

  self->indent_for_icon = indent_for_icon;

  sit_tree_expander_update_for_list_row (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INDENT_FOR_ICON]);
}

/**
 * sit_tree_expander_get_hide_expander:
 * @self: a `SitTreeExpander`
 *
 * Gets whether the TreeExpander should be hidden in a SitTreeListRow.
 *
 * Returns: TRUE if the expander icon should be hidden. Otherwise FALSE.
 *
 * Since: 4.10
 */
gboolean
sit_tree_expander_get_hide_expander (SitTreeExpander *self)
{
  g_return_val_if_fail (SIT_IS_TREE_EXPANDER (self), FALSE);

  return self->hide_expander;
}

/**
 * sit_tree_expander_set_hide_expander:
 * @self: a `SitTreeExpander` widget
 * @hide_expander: TRUE if the expander should be hidden. Otherwise FALSE.
 *
 * Sets whether the expander icon should be visible in a SitTreeListRow.
 *
 * Since: 4.10
 */
void
sit_tree_expander_set_hide_expander (SitTreeExpander *self,
                                     gboolean         hide_expander)
{
  g_return_if_fail (SIT_IS_TREE_EXPANDER (self));

  if (hide_expander == self->hide_expander)
    return;

  self->hide_expander = hide_expander;

  sit_tree_expander_update_for_list_row (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HIDE_EXPANDER]);
}
