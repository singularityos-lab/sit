/* GTK - The GIMP Toolkit
 * Copyright (C) 2020, Red Hat, Inc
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

#include "sitdragsource.h"
#include "sitdroptarget.h"
#include "siteditablelabel.h"
#include "siteditable.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sittext.h"
#include "sitbinlayout.h"
#include "sitgestureclick.h"
#include "sitprivate.h"
#include "sitshortcut.h"
#include "sitshortcuttrigger.h"
#include "sitpopovermenu.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollerfocus.h"

#include <glib/gi18n-lib.h>

/**
 * SitEditableLabel:
 *
 * Allows users to edit the displayed text by switching to an “edit mode”.
 *
 * <picture>
 *   <source srcset="editable-label-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitEditableLabel" src="editable-label.png">
 * </picture>
 *
 * `SitEditableLabel` does not have API of its own, but it
 * implements the [iface@Sit.Editable] interface.
 *
 * The default bindings for activating the edit mode is
 * to click or press the Enter key. The default bindings
 * for leaving the edit mode are the Enter key (to save
 * the results) or the Escape key (to cancel the editing).
 *
 * # Shortcuts and Gestures
 *
 * `SitEditableLabel` supports the following keyboard shortcuts:
 *
 * - <kbd>Enter</kbd> starts editing.
 * - <kbd>Escape</kbd> stops editing.
 *
 * # Actions
 *
 * `SitEditableLabel` defines a set of built-in actions:
 *
 * - `editing.starts` switches the widget into editing mode.
 * - `editing.stop` switches the widget out of editing mode.
 *
 * # CSS nodes
 *
 * ```
 * editablelabel[.editing]
 * ╰── stack
 *     ├── label
 *     ╰── text
 * ```
 *
 * `SitEditableLabel` has a main node with the name editablelabel.
 * When the entry is in editing mode, it gets the .editing style
 * class.
 *
 * For all the subnodes added to the text node in various situations,
 * see [class@Sit.Text].
 */

struct _SitEditableLabel
{
  SitWidget parent_instance;

  SitWidget *stack;
  SitWidget *label;
  SitWidget *entry;
  SitWidget *popup_menu;

  guint stop_editing_soon_id;
};

struct _SitEditableLabelClass
{
  SitWidgetClass parent_class;
};

enum
{
  PROP_EDITING = 1,
  NUM_PROPERTIES
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static SitEditable *
sit_editable_label_get_delegate (SitEditable *editable)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (editable);

  return SIT_EDITABLE (self->entry);
}

static void
sit_editable_label_editable_init (SitEditableInterface *iface)
{
  iface->get_delegate = sit_editable_label_get_delegate;
}


G_DEFINE_TYPE_WITH_CODE (SitEditableLabel, sit_editable_label, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_EDITABLE,
                                                sit_editable_label_editable_init))

static void
start_editing (SitWidget  *widget,
               const char *action_name,
               GVariant   *parameters)
{
  sit_editable_label_start_editing (SIT_EDITABLE_LABEL (widget));
}

static void
stop_editing (SitWidget  *widget,
              const char *action_name,
              GVariant   *parameters)
{
  sit_editable_label_stop_editing (SIT_EDITABLE_LABEL (widget),
                                   g_variant_get_boolean (parameters));
}

static void
clipboard_copy (SitWidget  *widget,
                const char *name,
                GVariant   *parameter)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (widget);
  SitClipboard *clipboard;
  const char *text;

  clipboard = sit_widget_get_clipboard (widget);
  text = sit_label_get_label (SIT_LABEL (self->label));

  sit_clipboard_set_text (clipboard, text);
}

static GMenuModel *
create_menu (void)
{
  GMenu *menu;

  menu = g_menu_new ();

  g_menu_append (menu, _("_Edit"), "editing.start");
  g_menu_append (menu, _("_Copy"), "clipboard.copy");

  return G_MENU_MODEL (menu);
}

static void
do_popup (SitEditableLabel *self,
          double            x,
          double            y)
{
  if (x != -1 && y != -1)
    {
      SitRectangle rect = { x, y, 1, 1 };
      sit_popover_set_pointing_to (SIT_POPOVER (self->popup_menu), &rect);
    }
  else
    {
      sit_popover_set_pointing_to (SIT_POPOVER (self->popup_menu), NULL);
    }

  sit_popover_popup (SIT_POPOVER (self->popup_menu));
}

static void
clicked_cb (SitGestureClick  *gesture,
            int               n_press,
            double            x,
            double            y,
            SitEditableLabel *self)
{
  guint button;
  SitEventSequence *sequence;
  SitEvent *event;

  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);

  if (button == SIT_BUTTON_PRIMARY)
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
      sit_widget_activate_action (SIT_WIDGET (self), "editing.start", NULL);
    }
  else if (sit_event_triggers_context_menu (event))
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
      do_popup (self, x, y);
    }
}

static void
popup_menu (SitWidget  *widget,
            const char *action_name,
            GVariant   *parameters)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (widget);

  do_popup (self, -1, -1);
}

static void
activate_cb (SitWidget *self)
{
  sit_widget_activate_action (self, "editing.stop", "b", TRUE);
}

static void
text_changed (SitEditableLabel *self)
{
  /* Sync the entry text to the label, unless we are editing.
   *
   * This is necessary to catch apis like sit_editable_insert_text(),
   * which don't go through the text property.
   */
  if (!sit_editable_label_get_editing (self))
    {
      const char *text = sit_editable_get_text (SIT_EDITABLE (self->entry));
      sit_label_set_label (SIT_LABEL (self->label), text);
    }
}

static gboolean
sit_editable_label_drag_accept (SitDropTarget    *dest,
                                SitDropOperation          *drop,
                                SitEditableLabel *self)
{
  if (!sit_editable_get_editable (SIT_EDITABLE (self)))
    return FALSE;

  if ((sit_drop_operation_get_actions (drop) & sit_drop_target_get_actions (dest)) == SIT_ACTION_NONE)
    return FALSE;

  return sit_content_formats_match (sit_drop_target_get_formats (dest), sit_drop_operation_get_formats (drop));
}

static gboolean
sit_editable_label_drag_drop (SitDropTarget    *dest,
                              const GValue     *value,
                              double            x,
                              double            y,
                              SitEditableLabel *self)
{
  if (!sit_editable_get_editable (SIT_EDITABLE (self)))
    return FALSE;

  sit_editable_set_text (SIT_EDITABLE (self), g_value_get_string (value));

  return TRUE;
}

static SitContentProvider *
sit_editable_label_prepare_drag (SitDragSource    *source,
                                 double            x,
                                 double            y,
                                 SitEditableLabel *self)
{
  if (!sit_editable_get_editable (SIT_EDITABLE (self)))
    return NULL;

  return sit_content_provider_new_typed (G_TYPE_STRING,
                                         sit_label_get_label (SIT_LABEL (self->label)));
}

static gboolean
stop_editing_soon (gpointer data)
{
  SitEventController *controller = data;
  SitEditableLabel *self = SIT_EDITABLE_LABEL (sit_event_controller_get_widget (controller));

  if (!sit_event_controller_focus_contains_focus (SIT_EVENT_CONTROLLER_FOCUS (controller)))
    sit_editable_label_stop_editing (self, TRUE);

  self->stop_editing_soon_id = 0;

  return FALSE;
}

static void
sit_editable_label_focus_out (SitEventController *controller,
                              SitEditableLabel   *self)
{
  if (!sit_editable_label_get_editing (self))
    return;

  if (self->stop_editing_soon_id == 0)
    self->stop_editing_soon_id = g_timeout_add (100, stop_editing_soon, controller);
}

static void
sit_editable_label_init (SitEditableLabel *self)
{
  SitGesture *gesture;
  SitDropTarget *target;
  SitDragSource *source;
  SitEventController *controller;
  GMenuModel *model;

  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  self->stack = sit_stack_new ();
  self->label = sit_label_new ("");
  sit_label_set_xalign (SIT_LABEL (self->label), 0.0);
  self->entry = sit_text_new ();

  model = create_menu ();
  self->popup_menu = sit_popover_menu_new_from_model (model);
  sit_widget_set_parent (self->popup_menu, SIT_WIDGET (self));
  sit_popover_set_position (SIT_POPOVER (self->popup_menu), SIT_POS_BOTTOM);

  sit_popover_set_has_arrow (SIT_POPOVER (self->popup_menu), FALSE);
  sit_widget_set_halign (self->popup_menu, SIT_ALIGN_START);

  sit_accessible_update_property (SIT_ACCESSIBLE (self->popup_menu),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Context menu"),
                                  -1);

  g_object_unref (model);

  sit_stack_add_named (SIT_STACK (self->stack), self->label, "label");
  sit_stack_add_named (SIT_STACK (self->stack), self->entry, "entry");

  sit_widget_set_parent (self->stack, SIT_WIDGET (self));

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  g_signal_connect (gesture, "pressed", G_CALLBACK (clicked_cb), self);
  sit_widget_add_controller (self->label, SIT_EVENT_CONTROLLER (gesture));

  g_signal_connect_swapped (self->entry, "activate", G_CALLBACK (activate_cb), self);
  g_signal_connect_swapped (self->entry, "notify::text", G_CALLBACK (text_changed), self);

  target = sit_drop_target_new (G_TYPE_STRING, SIT_ACTION_COPY | SIT_ACTION_MOVE);
  g_signal_connect (target, "accept", G_CALLBACK (sit_editable_label_drag_accept), self);
  g_signal_connect (target, "drop", G_CALLBACK (sit_editable_label_drag_drop), self);
  sit_widget_add_controller (self->label, SIT_EVENT_CONTROLLER (target));

  source = sit_drag_source_new ();
  g_signal_connect (source, "prepare", G_CALLBACK (sit_editable_label_prepare_drag), self);
  sit_widget_add_controller (self->label, SIT_EVENT_CONTROLLER (source));

  controller = sit_event_controller_focus_new ();
  g_signal_connect (controller, "leave", G_CALLBACK (sit_editable_label_focus_out), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  sit_editable_init_delegate (SIT_EDITABLE (self));
}

static gboolean
sit_editable_label_grab_focus (SitWidget *widget)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (widget);

  if (sit_editable_label_get_editing (self))
    return sit_widget_grab_focus (self->entry);
  else
    return sit_widget_grab_focus_self (widget);
}

static void
sit_editable_label_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (object);

  if (sit_editable_delegate_set_property (object, prop_id, value, pspec))
    {
      switch (prop_id)
        {
        case NUM_PROPERTIES + SIT_EDITABLE_PROP_TEXT:
          sit_label_set_label (SIT_LABEL (self->label), g_value_get_string (value));
          break;

        case NUM_PROPERTIES + SIT_EDITABLE_PROP_WIDTH_CHARS:
          sit_label_set_width_chars (SIT_LABEL (self->label), g_value_get_int (value));
          break;

        case NUM_PROPERTIES + SIT_EDITABLE_PROP_MAX_WIDTH_CHARS:
          sit_label_set_max_width_chars (SIT_LABEL (self->label), g_value_get_int (value));
          break;

        case NUM_PROPERTIES + SIT_EDITABLE_PROP_XALIGN:
          sit_label_set_xalign (SIT_LABEL (self->label), g_value_get_float (value));
          break;

        case NUM_PROPERTIES + SIT_EDITABLE_PROP_EDITABLE:
          {
            gboolean editable;

            editable = g_value_get_boolean (value);
            if (!editable)
              sit_editable_label_stop_editing (self, FALSE);

            sit_widget_action_set_enabled (SIT_WIDGET (self), "editing.start", editable);
            sit_widget_action_set_enabled (SIT_WIDGET (self), "editing.stop", editable);
          }
          break;

         default: ;
        }
      return;
    }

  switch (prop_id)
    {
    case PROP_EDITING:
      if (g_value_get_boolean (value))
        sit_editable_label_start_editing (self);
      else
        sit_editable_label_stop_editing (self, FALSE);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_editable_label_get_property (GObject     *object,
                                 guint        prop_id,
                                 GValue      *value,
                                 GParamSpec  *pspec)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (object);

  if (sit_editable_delegate_get_property (object, prop_id, value, pspec))
    return;

  switch (prop_id)
    {
    case PROP_EDITING:
      g_value_set_boolean (value, sit_editable_label_get_editing (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_editable_label_dispose (GObject *object)
{
  SitEditableLabel *self = SIT_EDITABLE_LABEL (object);

  sit_editable_finish_delegate (SIT_EDITABLE (self));

  g_clear_pointer (&self->popup_menu, sit_widget_unparent);
  g_clear_pointer (&self->stack, sit_widget_unparent);

  self->entry = NULL;
  self->label = NULL;

  g_clear_handle_id (&self->stop_editing_soon_id, g_source_remove);

  G_OBJECT_CLASS (sit_editable_label_parent_class)->dispose (object);
}

static void
sit_editable_label_class_init (SitEditableLabelClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  SitShortcut *shortcut;
  SitShortcutTrigger *trigger;
  SitShortcutAction *action;

  object_class->set_property = sit_editable_label_set_property;
  object_class->get_property = sit_editable_label_get_property;
  object_class->dispose = sit_editable_label_dispose;

  widget_class->grab_focus = sit_editable_label_grab_focus;

  /**
   * SitEditableLabel:editing:
   *
   * This property is %TRUE while the widget is in edit mode.
   */
  properties[PROP_EDITING] =
    g_param_spec_boolean ("editing", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  sit_editable_install_properties (object_class, NUM_PROPERTIES);

  /**
   * SitEditableLabel|editing.start:
   *
   * Switch the widget into editing mode, so that the
   * user can make changes to the text.
   *
   * The default bindings for this action are clicking
   * on the widget and the <kbd>Enter</kbd> key.
   *
   * This action is disabled when `SitEditableLabel:editing`
   * is %TRUE.
   */
  sit_widget_class_install_action (widget_class, "editing.start", NULL, start_editing);

  /**
   * SitEditableLabel|editing.stop:
   * @commit: Whether the make changes permanent
   *
   * Switch the widget out of editing mode. If @commit
   * is %TRUE, then the results of the editing are taken
   * as the new value of `SitEditable:text`.
   *
   * The default binding for this action is the Escape
   * key.
   *
   * This action is disabled when `SitEditableLabel:editing`
   * is %FALSE.
   */
  sit_widget_class_install_action (widget_class, "editing.stop", "b", stop_editing);

  trigger = sit_alternative_trigger_new (
                sit_alternative_trigger_new (
                    sit_keyval_trigger_new (SIT_KEY_Return, 0),
                    sit_keyval_trigger_new (SIT_KEY_ISO_Enter, 0)),
                    sit_keyval_trigger_new (SIT_KEY_KP_Enter, 0));
  action = sit_named_action_new ("editing.start");
  shortcut = sit_shortcut_new (trigger, action);
  sit_widget_class_add_shortcut (widget_class, shortcut);
  g_object_unref (shortcut);

  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_Escape, 0,
                                       "editing.stop",
                                       "b", FALSE);

  sit_widget_class_install_action (widget_class, "clipboard.copy", NULL, clipboard_copy);
  sit_widget_class_install_action (widget_class, "menu.popup", NULL, popup_menu);

  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_F10, SIT_SHIFT_MASK,
                                       "menu.popup",
                                       NULL);
  sit_widget_class_add_binding_action (widget_class,
                                       SIT_KEY_Menu, 0,
                                       "menu.popup",
                                       NULL);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, "editablelabel");
}

/**
 * sit_editable_label_new:
 * @str: the text for the label
 *
 * Creates a new `SitEditableLabel` widget.
 *
 * Returns: the new `SitEditableLabel`
 */
SitWidget *
sit_editable_label_new (const char *str)
{
  return g_object_new (SIT_TYPE_EDITABLE_LABEL,
                       "text", str,
                       NULL);
}

/**
 * sit_editable_label_get_editing:
 * @self: a `SitEditableLabel`
 *
 * Returns whether the label is currently in “editing mode”.
 *
 * Returns: %TRUE if @self is currently in editing mode
 */
gboolean
sit_editable_label_get_editing (SitEditableLabel *self)
{
  g_return_val_if_fail (SIT_IS_EDITABLE_LABEL (self), FALSE);

  return sit_stack_get_visible_child (SIT_STACK (self->stack)) == self->entry;
}

/**
 * sit_editable_label_start_editing:
 * @self: a `SitEditableLabel`
 *
 * Switches the label into “editing mode”.
 */
void
sit_editable_label_start_editing (SitEditableLabel *self)
{
  g_return_if_fail (SIT_IS_EDITABLE_LABEL (self));

  if (sit_editable_label_get_editing (self))
    return;

  sit_stack_set_visible_child_name (SIT_STACK (self->stack), "entry");
  sit_widget_grab_focus (self->entry);

  sit_widget_add_css_class (SIT_WIDGET (self), "editing");

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EDITING]);
}

/**
 * sit_editable_label_stop_editing:
 * @self: a `SitEditableLabel`
 * @commit: whether to set the edited text on the label
 *
 * Switches the label out of “editing mode”.
 *
 * If @commit is %TRUE, the resulting text is kept as the
 * [property@Sit.Editable:text] property value, otherwise the
 * resulting text is discarded and the label will keep its
 * previous [property@Sit.Editable:text] property value.
 */
void
sit_editable_label_stop_editing (SitEditableLabel *self,
                                 gboolean          commit)
{
  g_return_if_fail (SIT_IS_EDITABLE_LABEL (self));

  if (!sit_editable_label_get_editing (self))
    return;

  if (commit)
    {
      sit_label_set_label (SIT_LABEL (self->label),
                           sit_editable_get_text (SIT_EDITABLE (self->entry)));
      sit_stack_set_visible_child_name (SIT_STACK (self->stack), "label");
    }
  else
    {
      sit_stack_set_visible_child_name (SIT_STACK (self->stack), "label");
      sit_editable_set_text (SIT_EDITABLE (self->entry),
                             sit_label_get_label (SIT_LABEL (self->label)));
    }

  sit_widget_grab_focus (SIT_WIDGET (self));

  sit_widget_remove_css_class (SIT_WIDGET (self), "editing");

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EDITING]);
}
