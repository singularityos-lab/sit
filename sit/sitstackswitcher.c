/*
 * Copyright (c) 2013 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#include "config.h"

#include "sitstackswitcher.h"

#include "sitboxlayout.h"
#include "sitdropcontrollermotion.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitselectionmodel.h"
#include "sittogglebutton.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

/**
 * SitStackSwitcher:
 *
 * Shows a row of buttons to switch between `SitStack` pages.
 *
 * <picture>
 *   <source srcset="stackswitcher-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitStackSwitcher" src="stackswitcher.png">
 * </picture>
 *
 * It acts as a controller for the associated `SitStack`.
 *
 * All the content for the buttons comes from the properties of the stacks
 * [class@Sit.StackPage] objects; the button visibility in a `SitStackSwitcher`
 * widget is controlled by the visibility of the child in the `SitStack`.
 *
 * It is possible to associate multiple `SitStackSwitcher` widgets
 * with the same `SitStack` widget.
 *
 * # CSS nodes
 *
 * `SitStackSwitcher` has a single CSS node named stackswitcher and
 * style class .stack-switcher.
 *
 * When circumstances require it, `SitStackSwitcher` adds the
 * .needs-attention style class to the widgets representing the
 * stack pages.
 *
 * # Accessibility
 *
 * `SitStackSwitcher` uses the [enum@Sit.AccessibleRole.tab_list] role
 * and uses the [enum@Sit.AccessibleRole.tab] role for its buttons.
 *
 * # Orientable
 *
 * Since SIT 4.4, `SitStackSwitcher` implements `SitOrientable` allowing
 * the stack switcher to be made vertical with
 * `sit_orientable_set_orientation()`.
 */

#define TIMEOUT_EXPAND 500

typedef struct _SitStackSwitcherClass   SitStackSwitcherClass;

struct _SitStackSwitcher
{
  SitWidget parent_instance;

  SitStack *stack;
  SitSelectionModel *pages;
  GHashTable *buttons;
};

struct _SitStackSwitcherClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_0,
  PROP_STACK,
  PROP_ORIENTATION
};

G_DEFINE_TYPE_WITH_CODE (SitStackSwitcher, sit_stack_switcher, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL))

static void
sit_stack_switcher_init (SitStackSwitcher *switcher)
{
  switcher->buttons = g_hash_table_new_full (g_direct_hash, g_direct_equal, g_object_unref, NULL);

  sit_widget_add_css_class (SIT_WIDGET (switcher), "linked");
}

static void
on_button_toggled (SitWidget        *button,
                   GParamSpec       *pspec,
                   SitStackSwitcher *self)
{
  gboolean active;
  guint index;

  active = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button));
  index = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (button), "child-index"));

  if (active)
    {
      sit_selection_model_select_item (self->pages, index, TRUE);
    }
  else
    {
      gboolean selected = sit_selection_model_is_selected (self->pages, index);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), selected);
    }
}

static void
rebuild_child (SitWidget   *self,
               const char *icon_name,
               const char *title,
               gboolean     use_underline)
{
  SitWidget *button_child;

  button_child = NULL;

  if (icon_name != NULL)
    {
      button_child = sit_image_new_from_icon_name (icon_name);
      if (title != NULL)
        sit_widget_set_tooltip_text (SIT_WIDGET (self), title);

      sit_widget_remove_css_class (self, "text-button");
      sit_widget_add_css_class (self, "image-button");
    }
  else if (title != NULL)
    {
      button_child = sit_label_new (title);
      sit_label_set_use_underline (SIT_LABEL (button_child), use_underline);

      sit_widget_set_tooltip_text (SIT_WIDGET (self), NULL);

      sit_widget_remove_css_class (self, "image-button");
      sit_widget_add_css_class (self, "text-button");
    }

  if (button_child)
    {
      sit_widget_set_halign (SIT_WIDGET (button_child), SIT_ALIGN_CENTER);
      sit_button_set_child (SIT_BUTTON (self), button_child);
    }

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, title,
                                  -1);
}

static void
update_button (SitStackSwitcher *self,
               SitStackPage     *page,
               SitWidget        *button)
{
  char *title;
  char *icon_name;
  gboolean needs_attention;
  gboolean visible;
  gboolean use_underline;

  g_object_get (page,
                "title", &title,
                "icon-name", &icon_name,
                "needs-attention", &needs_attention,
                "visible", &visible,
                "use-underline", &use_underline,
                NULL);

  rebuild_child (button, icon_name, title, use_underline);

  sit_widget_set_visible (button, visible && (title != NULL || icon_name != NULL));

  if (needs_attention)
    sit_widget_add_css_class (button, "needs-attention");
  else
    sit_widget_remove_css_class (button, "needs-attention");

  g_free (title);
  g_free (icon_name);
}

static void
on_page_updated (SitStackPage     *page,
                 GParamSpec       *pspec,
                 SitStackSwitcher *self)
{
  SitWidget *button;

  button = g_hash_table_lookup (self->buttons, page);
  update_button (self, page, button);
}

static gboolean
sit_stack_switcher_switch_timeout (gpointer data)
{
  SitWidget *button = data;

  g_object_steal_data (G_OBJECT (button), "-sit-switch-timer");

  if (button)
    sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);

  return G_SOURCE_REMOVE;
}

static void
clear_timer (gpointer data)
{
  if (data)
    g_source_remove (GPOINTER_TO_UINT (data));
}

static void
sit_stack_switcher_drag_enter (SitDropControllerMotion *motion,
                               double                   x,
                               double                   y,
                               gpointer                 unused)
{
  SitWidget *button = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));

  if (!sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (button)))
    {
      guint switch_timer = g_timeout_add (TIMEOUT_EXPAND,
                                          sit_stack_switcher_switch_timeout,
                                          button);
      sit_source_set_static_name_by_id (switch_timer, "[sit] sit_stack_switcher_switch_timeout");
      g_object_set_data_full (G_OBJECT (button), "-sit-switch-timer", GUINT_TO_POINTER (switch_timer), clear_timer);
    }
}

static void
sit_stack_switcher_drag_leave (SitDropControllerMotion *motion,
                               gpointer                 unused)
{
  SitWidget *button = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));
  guint switch_timer;

  switch_timer = GPOINTER_TO_UINT (g_object_steal_data (G_OBJECT (button), "-sit-switch-timer"));
  if (switch_timer)
    g_source_remove (switch_timer);
}

static void
add_child (guint             position,
           SitStackSwitcher *self)
{
  SitWidget *button;
  gboolean selected;
  SitStackPage *page;
  SitEventController *controller;

  button = g_object_new (SIT_TYPE_TOGGLE_BUTTON,
                         "accessible-role", SIT_ACCESSIBLE_ROLE_TAB,
                         "hexpand", TRUE,
                         "vexpand", TRUE,
                         NULL);
  sit_widget_set_focus_on_click (button, FALSE);

  controller = sit_drop_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (sit_stack_switcher_drag_enter), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (sit_stack_switcher_drag_leave), NULL);
  sit_widget_add_controller (button, controller);

  page = g_list_model_get_item (G_LIST_MODEL (self->pages), position);
  update_button (self, page, button);

  sit_widget_set_parent (button, SIT_WIDGET (self));

  g_object_set_data (G_OBJECT (button), "child-index", GUINT_TO_POINTER (position));
  selected = sit_selection_model_is_selected (self->pages, position);
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), selected);

  sit_accessible_update_state (SIT_ACCESSIBLE (button),
                               SIT_ACCESSIBLE_STATE_SELECTED, selected,
                               -1);

  sit_accessible_update_relation (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_RELATION_CONTROLS, page, NULL,
                                  -1);

  g_signal_connect (button, "notify::active", G_CALLBACK (on_button_toggled), self);
  g_signal_connect (page, "notify", G_CALLBACK (on_page_updated), self);

  g_hash_table_insert (self->buttons, g_object_ref (page), button);

  g_object_unref (page);
}

static void
populate_switcher (SitStackSwitcher *self)
{
  guint i;

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->pages)); i++)
    add_child (i, self);
}

static void
clear_switcher (SitStackSwitcher *self)
{
  GHashTableIter iter;
  SitWidget *page;
  SitWidget *button;

  g_hash_table_iter_init (&iter, self->buttons);
  while (g_hash_table_iter_next (&iter, (gpointer *)&page, (gpointer *)&button))
    {
      sit_widget_unparent (button);
      g_signal_handlers_disconnect_by_func (page, on_page_updated, self);
      g_hash_table_iter_remove (&iter);
    }
}

static void
items_changed_cb (GListModel       *model,
                  guint             position,
                  guint             removed,
                  guint             added,
                  SitStackSwitcher *switcher)
{
  clear_switcher (switcher);
  populate_switcher (switcher);
}

static void
selection_changed_cb (SitSelectionModel *model,
                      guint              position,
                      guint              n_items,
                      SitStackSwitcher  *switcher)
{
  guint i;

  for (i = position; i < position + n_items; i++)
    {
      SitStackPage *page;
      SitWidget *button;
      gboolean selected;

      page = g_list_model_get_item (G_LIST_MODEL (switcher->pages), i);
      button = g_hash_table_lookup (switcher->buttons, page);
      if (button)
        {
          selected = sit_selection_model_is_selected (switcher->pages, i);
          sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), selected);

          sit_accessible_update_state (SIT_ACCESSIBLE (button),
                                       SIT_ACCESSIBLE_STATE_SELECTED, selected,
                                       -1);
        }
      g_object_unref (page);
    }
}

static void
disconnect_stack_signals (SitStackSwitcher *switcher)
{
  g_signal_handlers_disconnect_by_func (switcher->pages, items_changed_cb, switcher);
  g_signal_handlers_disconnect_by_func (switcher->pages, selection_changed_cb, switcher);
}

static void
connect_stack_signals (SitStackSwitcher *switcher)
{
  g_signal_connect (switcher->pages, "items-changed", G_CALLBACK (items_changed_cb), switcher);
  g_signal_connect (switcher->pages, "selection-changed", G_CALLBACK (selection_changed_cb), switcher);
}

static void
set_stack (SitStackSwitcher *switcher,
           SitStack         *stack)
{
  if (stack)
    {
      switcher->stack = g_object_ref (stack);
      switcher->pages = sit_stack_get_pages (stack);
      populate_switcher (switcher);
      connect_stack_signals (switcher);
    }
}

static void
unset_stack (SitStackSwitcher *switcher)
{
  if (switcher->stack)
    {
      disconnect_stack_signals (switcher);
      clear_switcher (switcher);
      g_clear_object (&switcher->stack);
      g_clear_object (&switcher->pages);
    }
}

/**
 * sit_stack_switcher_set_stack:
 * @switcher: a `SitStackSwitcher`
 * @stack: (nullable): a `SitStack`
 *
 * Sets the stack to control.
 */
void
sit_stack_switcher_set_stack (SitStackSwitcher *switcher,
                              SitStack         *stack)
{
  g_return_if_fail (SIT_IS_STACK_SWITCHER (switcher));
  g_return_if_fail (SIT_IS_STACK (stack) || stack == NULL);

  if (switcher->stack == stack)
    return;

  unset_stack (switcher);
  set_stack (switcher, stack);

  sit_widget_queue_resize (SIT_WIDGET (switcher));

  g_object_notify (G_OBJECT (switcher), "stack");
}

/**
 * sit_stack_switcher_get_stack:
 * @switcher: a `SitStackSwitcher`
 *
 * Retrieves the stack.
 *
 * Returns: (nullable) (transfer none): the stack
 */
SitStack *
sit_stack_switcher_get_stack (SitStackSwitcher *switcher)
{
  g_return_val_if_fail (SIT_IS_STACK_SWITCHER (switcher), NULL);

  return switcher->stack;
}

static void
sit_stack_switcher_get_property (GObject      *object,
                                 guint         prop_id,
                                 GValue       *value,
                                 GParamSpec   *pspec)
{
  SitStackSwitcher *switcher = SIT_STACK_SWITCHER (object);
  SitLayoutManager *box_layout = sit_widget_get_layout_manager (SIT_WIDGET (switcher));

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, sit_orientable_get_orientation (SIT_ORIENTABLE (box_layout)));
      break;

    case PROP_STACK:
      g_value_set_object (value, switcher->stack);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_stack_switcher_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitStackSwitcher *switcher = SIT_STACK_SWITCHER (object);
  SitLayoutManager *box_layout = sit_widget_get_layout_manager (SIT_WIDGET (switcher));

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      {
        SitOrientation orientation = g_value_get_enum (value);
        if (sit_orientable_get_orientation (SIT_ORIENTABLE (box_layout)) != orientation)
          {
            sit_orientable_set_orientation (SIT_ORIENTABLE (box_layout), orientation);
            sit_widget_update_orientation (SIT_WIDGET (switcher), orientation);
            g_object_notify_by_pspec (object, pspec);
          }
      }
      break;

    case PROP_STACK:
      sit_stack_switcher_set_stack (switcher, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_stack_switcher_dispose (GObject *object)
{
  SitStackSwitcher *switcher = SIT_STACK_SWITCHER (object);

  unset_stack (switcher);

  G_OBJECT_CLASS (sit_stack_switcher_parent_class)->dispose (object);
}

static void
sit_stack_switcher_finalize (GObject *object)
{
  SitStackSwitcher *switcher = SIT_STACK_SWITCHER (object);

  g_hash_table_destroy (switcher->buttons);

  G_OBJECT_CLASS (sit_stack_switcher_parent_class)->finalize (object);
}

static void
sit_stack_switcher_class_init (SitStackSwitcherClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->get_property = sit_stack_switcher_get_property;
  object_class->set_property = sit_stack_switcher_set_property;
  object_class->dispose = sit_stack_switcher_dispose;
  object_class->finalize = sit_stack_switcher_finalize;

  /**
   * SitStackSwitcher:stack:
   *
   * The stack.
   */
  g_object_class_install_property (object_class,
                                   PROP_STACK,
                                   g_param_spec_object ("stack", NULL, NULL,
                                                        SIT_TYPE_STACK,
                                                        SIT_PARAM_READWRITE |
                                                        G_PARAM_CONSTRUCT));

  g_object_class_override_property (object_class, PROP_ORIENTATION, "orientation");

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("stackswitcher"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_TAB_LIST);
}

/**
 * sit_stack_switcher_new:
 *
 * Create a new `SitStackSwitcher`.
 *
 * Returns: a new `SitStackSwitcher`.
 */
SitWidget *
sit_stack_switcher_new (void)
{
  return g_object_new (SIT_TYPE_STACK_SWITCHER, NULL);
}
