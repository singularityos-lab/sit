/* GTK - The GIMP Toolkit
 * Copyright © 2014 Red Hat, Inc.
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
#include "sitpopovermenu.h"
#include "sitpopovermenuprivate.h"

#include "sitstack.h"
#include "sitmenusectionboxprivate.h"
#include "sitmenubutton.h"
#include "sitactionmuxerprivate.h"
#include "sitmenutrackerprivate.h"
#include "sitpopoverprivate.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollerfocus.h"
#include "siteventcontrollermotion.h"
#include "sitmain.h"
#include "sittypebuiltins.h"
#include "sitmodelbuttonprivate.h"
#include "sitpopovermenubar.h"
#include "sitshortcutmanager.h"
#include "sitshortcutcontroller.h"
#include "sitbuildable.h"
#include "sitscrolledwindow.h"
#include "sitviewport.h"

/**
 * SitPopoverMenu:
 *
 * A subclass of `SitPopover` that implements menu behavior.
 *
 * <picture>
 *   <source srcset="menu-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPopoverMenu" src="menu.png">
 * </picture>
 *
 * `SitPopoverMenu` treats its children like menus and allows switching
 * between them. It can open submenus as traditional, nested submenus,
 * or in a more touch-friendly sliding fashion.
 * The property [property@Sit.PopoverMenu:flags] controls this appearance.
 *
 * `SitPopoverMenu` is meant to be used primarily with menu models,
 * using [ctor@Sit.PopoverMenu.new_from_model]. If you need to put
 * other widgets such as a `SitSpinButton` or a `SitSwitch` into a popover,
 * you can use [method@Sit.PopoverMenu.add_child].
 *
 * For more dialog-like behavior, use a plain `SitPopover`.
 *
 * ## Menu models
 *
 * The XML format understood by `SitBuilder` for `GMenuModel` consists
 * of a toplevel `<menu>` element, which contains one or more `<item>`
 * elements. Each `<item>` element contains `<attribute>` and `<link>`
 * elements with a mandatory name attribute. `<link>` elements have the
 * same content model as `<menu>`. Instead of `<link name="submenu">`
 * or `<link name="section">`, you can use `<submenu>` or `<section>`
 * elements.
 *
 * ```xml
 * <menu id='app-menu'>
 *   <section>
 *     <item>
 *       <attribute name='label' translatable='yes'>_New Window</attribute>
 *       <attribute name='action'>app.new</attribute>
 *     </item>
 *     <item>
 *       <attribute name='label' translatable='yes'>_About Sunny</attribute>
 *       <attribute name='action'>app.about</attribute>
 *     </item>
 *     <item>
 *       <attribute name='label' translatable='yes'>_Quit</attribute>
 *       <attribute name='action'>app.quit</attribute>
 *     </item>
 *   </section>
 * </menu>
 * ```
 *
 * Attribute values can be translated using gettext, like other `SitBuilder`
 * content. `<attribute>` elements can be marked for translation with a
 * `translatable="yes"` attribute. It is also possible to specify message
 * context and translator comments, using the context and comments attributes.
 * To make use of this, the `SitBuilder` must have been given the gettext
 * domain to use.
 *
 * The following attributes are used when constructing menu items:
 *
 * - "label": a user-visible string to display
 * - "use-markup": whether the text in the menu item includes [Pango markup](https://docs.gtk.org/Pango/pango_markup.html)
 * - "action": the prefixed name of the action to trigger
 * - "target": the parameter to use when activating the action
 * - "icon" and "verb-icon": names of icons that may be displayed
 * - "submenu-action": name of an action that may be used to track
 *      whether a submenu is open
 * - "hidden-when": a string used to determine when the item will be hidden.
 *      Possible values include "action-disabled", "action-missing", "macos-menubar".
 *      This is mainly useful for exported menus, see [method@Sit.Application.set_menubar].
 * - "custom": a string used to match against the ID of a custom child added with
 *      [method@Sit.PopoverMenu.add_child], [method@Sit.PopoverMenuBar.add_child],
 *      or in the ui file with `<child type="ID">`.
 *
 * The following attributes are used when constructing sections:
 *
 * - "label": a user-visible string to use as section heading
 * - "display-hint": a string used to determine special formatting for the section.
 *     Possible values include "horizontal-buttons", "circular-buttons" and
 *     "inline-buttons". They all indicate that section should be
 *     displayed as a horizontal row of buttons.
 * - "text-direction": a string used to determine the `SitTextDirection` to use
 *     when "display-hint" is set to "horizontal-buttons". Possible values
 *     include "rtl", "ltr", and "none".
 *
 * The following attributes are used when constructing submenus:
 *
 * - "label": a user-visible string to display
 * - "icon": icon name to display
 * - "sit-macos-special": (macOS only, ignored by others) Add special meaning to a menu
 *     in the macOS menu bar. See [Using SIT on Apple macOS](osx.html).
 *
 * Menu items will also show accelerators, which are usually associated
 * with actions via [method@Sit.Application.set_accels_for_action],
 * [method@WidgetClass.add_binding_action] or
 * [method@Sit.ShortcutController.add_shortcut].
 *
 * # Shortcuts and Gestures
 *
 * `SitPopoverMenu` supports the following keyboard shortcuts:
 *
 * - <kbd>Space</kbd> activates the default widget.
 *
 * # CSS Nodes
 *
 * `SitPopoverMenu` is just a subclass of `SitPopover` that adds custom content
 * to it, therefore it has the same CSS nodes. It is one of the cases that add
 * a `.menu` style class to the main `popover` node.
 *
 * Menu items have nodes with name `button` and class `.model`. If a section
 * display-hint is set, the section gets a node `box` with class `horizontal`
 * plus a class with the same text as the display hint. Note that said box may
 * not be the direct ancestor of the item `button`s. Thus, for example, to style
 * items in an `inline-buttons` section, select `.inline-buttons button.model`.
 * Other things that may be of interest to style in menus include `label` nodes.
 *
 * # Accessibility
 *
 * `SitPopoverMenu` uses the [enum@Sit.AccessibleRole.menu] role, and its
 * items use the [enum@Sit.AccessibleRole.menu_item],
 * [enum@Sit.AccessibleRole.checkbox] or [enum@Sit.AccessibleRole.menu_item_radio]
 * roles, depending on the action they are connected to.
 */

typedef struct _SitPopoverMenuClass SitPopoverMenuClass;

struct _SitPopoverMenu
{
  SitPopover parent_instance;

  SitWidget *active_item;
  SitWidget *open_submenu;
  SitWidget *parent_menu;
  GMenuModel *model;
  SitPopoverMenuFlags flags;
};

struct _SitPopoverMenuClass
{
  SitPopoverClass parent_class;
};

enum {
  PROP_VISIBLE_SUBMENU = 1,
  PROP_MENU_MODEL,
  PROP_FLAGS
};

static void sit_popover_menu_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitPopoverMenu, sit_popover_menu, SIT_TYPE_POPOVER,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_popover_menu_buildable_iface_init))

SitWidget *
sit_popover_menu_get_parent_menu (SitPopoverMenu *menu)
{
  return menu->parent_menu;
}

void
sit_popover_menu_set_parent_menu (SitPopoverMenu *menu,
                                  SitWidget      *parent)
{
  menu->parent_menu = parent;
}

SitWidget *
sit_popover_menu_get_open_submenu (SitPopoverMenu *menu)
{
  return menu->open_submenu;
}

void
sit_popover_menu_set_open_submenu (SitPopoverMenu *menu,
                                   SitWidget      *submenu)
{
  menu->open_submenu = submenu;
}

void
sit_popover_menu_close_submenus (SitPopoverMenu *menu)
{
  SitWidget *submenu;

  submenu = menu->open_submenu;
  if (submenu)
    {
      sit_popover_menu_close_submenus (SIT_POPOVER_MENU (submenu));
      sit_widget_set_visible (submenu, FALSE);
      sit_popover_menu_set_open_submenu (menu, NULL);
    }
}

SitWidget *
sit_popover_menu_get_active_item (SitPopoverMenu *menu)
{
  return menu->active_item;
}

void
sit_popover_menu_set_active_item (SitPopoverMenu *menu,
                                  SitWidget      *item)
{
  if (menu->active_item != item)
    {
      if (menu->active_item)
        {
          sit_widget_unset_state_flags (menu->active_item, SIT_STATE_FLAG_SELECTED);
          g_object_remove_weak_pointer (G_OBJECT (menu->active_item), (gpointer *)&menu->active_item);
        }

      menu->active_item = item;

      if (menu->active_item)
        {
          SitWidget *popover;

          g_object_add_weak_pointer (G_OBJECT (menu->active_item), (gpointer *)&menu->active_item);

          sit_widget_set_state_flags (menu->active_item, SIT_STATE_FLAG_SELECTED, FALSE);
          if (SIT_IS_MODEL_BUTTON (item))
            g_object_get (item, "popover", &popover, NULL);
          else
            popover = NULL;

          if (!popover || popover != menu->open_submenu)
            sit_widget_grab_focus (menu->active_item);

          g_clear_object (&popover);
       }
    }
}

static void
visible_submenu_changed (GObject        *object,
                         GParamSpec     *pspec,
                         SitPopoverMenu *popover)
{
  g_object_notify (G_OBJECT (popover), "visible-submenu");
}

static void
focus_out (SitEventController   *controller,
           SitPopoverMenu       *menu)
{
  SitRoot *root;
  SitWidget *new_focus;

  root = sit_widget_get_root (SIT_WIDGET (menu));
  if (!root)
    return;

  new_focus = sit_root_get_focus (root);

  if (!sit_event_controller_focus_contains_focus (SIT_EVENT_CONTROLLER_FOCUS (controller)) &&
      new_focus != NULL)
    {
      if (menu->parent_menu &&
          SIT_POPOVER_MENU (menu->parent_menu)->open_submenu == (SitWidget*) menu)
        SIT_POPOVER_MENU (menu->parent_menu)->open_submenu = NULL;
      sit_popover_popdown (SIT_POPOVER (menu));
    }
}

static void
leave_cb (SitEventController *controller,
          gpointer            data)
{
  if (!sit_event_controller_motion_contains_pointer (SIT_EVENT_CONTROLLER_MOTION (controller)))
    {
      SitWidget *target = sit_event_controller_get_widget (controller);

      sit_popover_menu_set_active_item (SIT_POPOVER_MENU (target), NULL);
    }
}

static void
sit_popover_menu_init (SitPopoverMenu *popover)
{
  SitWidget *sw;
  SitWidget *stack;
  SitEventController *controller;
  SitEventController **controllers;
  guint n_controllers, i;

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw), SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_propagate_natural_width (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_scrolled_window_set_propagate_natural_height (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_popover_set_child (SIT_POPOVER (popover), sw);

  stack = sit_stack_new ();
  sit_stack_set_vhomogeneous (SIT_STACK (stack), FALSE);
  sit_stack_set_transition_type (SIT_STACK (stack), SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
  sit_stack_set_interpolate_size (SIT_STACK (stack), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), stack);
  g_signal_connect (stack, "notify::visible-child-name",
                    G_CALLBACK (visible_submenu_changed), popover);

  sit_widget_add_css_class (SIT_WIDGET (popover), "menu");

  controller = sit_event_controller_focus_new ();
  g_signal_connect (controller, "leave", G_CALLBACK (focus_out), popover);
  sit_widget_add_controller (SIT_WIDGET (popover), controller);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "notify::contains-pointer", G_CALLBACK (leave_cb), popover);
  sit_widget_add_controller (SIT_WIDGET (popover), controller);

  controllers = sit_widget_list_controllers (SIT_WIDGET (popover), SIT_PHASE_CAPTURE, &n_controllers);
  for (i = 0; i < n_controllers; i ++)
    {
      controller = controllers[i];
      if (SIT_IS_SHORTCUT_CONTROLLER (controller) &&
          strcmp (sit_event_controller_get_name (controller), "sit-shortcut-manager-capture") == 0)
        sit_shortcut_controller_set_mnemonics_modifiers (SIT_SHORTCUT_CONTROLLER (controller), 0);
    }
  g_free (controllers);

  sit_popover_set_cascade_popdown (SIT_POPOVER (popover), TRUE);
}

SitWidget *
sit_popover_menu_get_stack (SitPopoverMenu *menu)
{
  SitWidget *sw = sit_popover_get_child (SIT_POPOVER (menu));
  SitWidget *vp = sit_scrolled_window_get_child (SIT_SCROLLED_WINDOW (sw));
  SitWidget *stack = sit_viewport_get_child (SIT_VIEWPORT (vp));

  return stack;
}

static void
sit_popover_menu_dispose (GObject *object)
{
  SitPopoverMenu *popover = SIT_POPOVER_MENU (object);

  if (popover->active_item)
    {
      g_object_remove_weak_pointer (G_OBJECT (popover->active_item), (gpointer *)&popover->active_item);
      popover->active_item = NULL;
    }

  g_clear_object (&popover->model);

  G_OBJECT_CLASS (sit_popover_menu_parent_class)->dispose (object);
}

static void
sit_popover_menu_map (SitWidget *widget)
{
  sit_popover_menu_open_submenu (SIT_POPOVER_MENU (widget), "main");
  SIT_WIDGET_CLASS (sit_popover_menu_parent_class)->map (widget);
}

static void
sit_popover_menu_unmap (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_popover_menu_parent_class)->unmap (widget);
  sit_popover_menu_open_submenu (SIT_POPOVER_MENU (widget), "main");
}

static void
sit_popover_menu_get_property (GObject    *object,
                               guint       property_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitPopoverMenu *menu = SIT_POPOVER_MENU (object);

  switch (property_id)
    {
    case PROP_VISIBLE_SUBMENU:
      g_value_set_string (value, sit_stack_get_visible_child_name (SIT_STACK (sit_popover_menu_get_stack (menu))));
      break;

    case PROP_MENU_MODEL:
      g_value_set_object (value, sit_popover_menu_get_menu_model (menu));
      break;

    case PROP_FLAGS:
      g_value_set_flags (value, sit_popover_menu_get_flags (menu));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_popover_menu_set_property (GObject      *object,
                               guint         property_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitPopoverMenu *menu = SIT_POPOVER_MENU (object);

  switch (property_id)
    {
    case PROP_VISIBLE_SUBMENU:
      sit_stack_set_visible_child_name (SIT_STACK (sit_popover_menu_get_stack (menu)), g_value_get_string (value));
      break;

    case PROP_MENU_MODEL:
      sit_popover_menu_set_menu_model (menu, g_value_get_object (value));
      break;

    case PROP_FLAGS:
      sit_popover_menu_set_flags (menu, g_value_get_flags (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static gboolean
sit_popover_menu_focus (SitWidget        *widget,
                        SitDirectionType  direction)
{
  SitPopoverMenu *menu = SIT_POPOVER_MENU (widget);

  if (sit_widget_get_first_child (widget) == NULL)
    {
      return FALSE;
    }
  else
    {
      if (menu->open_submenu)
        {
          if (sit_widget_child_focus (menu->open_submenu, direction))
            return TRUE;
          if (direction == SIT_DIR_LEFT)
            {
              if (menu->open_submenu)
                {
                  sit_popover_popdown (SIT_POPOVER (menu->open_submenu));
                  menu->open_submenu = NULL;
                }

              sit_widget_grab_focus (menu->active_item);

              return TRUE;
            }
          return FALSE;
        }

      if (sit_widget_focus_move (widget, direction))
        return TRUE;

      if (direction == SIT_DIR_LEFT || direction == SIT_DIR_RIGHT)
        {
          /* If we are part of a menubar, we want to let the
           * menubar use left/right arrows for cycling, else
           * we eat them.
           */
          if (sit_widget_get_ancestor (widget, SIT_TYPE_POPOVER_MENU_BAR) ||
              (sit_popover_menu_get_parent_menu (menu) &&
               direction == SIT_DIR_LEFT))
            return FALSE;
          else
            return TRUE;
        }
      /* Cycle around with up/down arrows and (Shift+)Tab when modal */
      else if (sit_popover_get_autohide (SIT_POPOVER (menu)))
        {
          SitWidget *p = sit_root_get_focus (sit_widget_get_root (widget));

          /* In the case where the popover doesn't have any focusable child, if
           * the menu doesn't have any item for example, then the focus will end
           * up out of the popover, hence creating an infinite loop below. To
           * avoid this, just say we had focus and stop here.
           */
          if (!sit_widget_is_ancestor (p, widget) && p != widget)
            return TRUE;

          /* cycle around */
          for (;
               p != widget;
               p = sit_widget_get_parent (p))
            {
              sit_widget_set_focus_child (p, NULL);
            }
          if (sit_widget_focus_move (widget, direction))
            return TRUE;
        }
    }

  return FALSE;
}

static void
add_tab_bindings (SitWidgetClass   *widget_class,
                  SitModifierType   modifiers,
                  SitDirectionType  direction)
{
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_Tab, modifiers,
                                       "move-focus",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_KP_Tab, modifiers,
                                       "move-focus",
                                       "(i)", direction);
}

static void
add_arrow_bindings (SitWidgetClass   *widget_class,
                    guint             keysym,
                    SitDirectionType  direction)
{
  guint keypad_keysym = keysym - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class, keysym, 0,
                                       "move-focus",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class, keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, 0,
                                       "move-focus",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)", direction);
}

static void
sit_popover_menu_show (SitWidget *widget)
{
  sit_popover_menu_set_open_submenu (SIT_POPOVER_MENU (widget), NULL);

  SIT_WIDGET_CLASS (sit_popover_menu_parent_class)->show (widget);
}

static void
sit_popover_menu_move_focus (SitWidget         *widget,
                             SitDirectionType  direction)
{
  sit_popover_set_mnemonics_visible (SIT_POPOVER (widget), TRUE);

  SIT_WIDGET_CLASS (sit_popover_menu_parent_class)->move_focus (widget, direction);
}

static void
sit_popover_menu_root (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_popover_menu_parent_class)->root (widget);

  sit_accessible_update_property (SIT_ACCESSIBLE (widget),
                                  SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_VERTICAL,
                                  -1);
}

static void
sit_popover_menu_class_init (SitPopoverMenuClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_popover_menu_dispose;
  object_class->set_property = sit_popover_menu_set_property;
  object_class->get_property = sit_popover_menu_get_property;

  widget_class->root = sit_popover_menu_root;
  widget_class->map = sit_popover_menu_map;
  widget_class->unmap = sit_popover_menu_unmap;
  widget_class->focus = sit_popover_menu_focus;
  widget_class->show = sit_popover_menu_show;
  widget_class->move_focus = sit_popover_menu_move_focus;

  /**
   * SitPopoverMenu:visible-submenu:
   *
   * The name of the visible submenu.
   */
  g_object_class_install_property (object_class,
                                   PROP_VISIBLE_SUBMENU,
                                   g_param_spec_string ("visible-submenu", NULL, NULL,
                                                        NULL,
                                                        G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitPopoverMenu:menu-model:
   *
   * The model from which the menu is made.
   */
  g_object_class_install_property (object_class,
                                   PROP_MENU_MODEL,
                                   g_param_spec_object ("menu-model", NULL, NULL,
                                                        G_TYPE_MENU_MODEL,
                                                        G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitPopoverMenu:flags:
   *
   * The flags that @popover uses to create/display a menu from its model.
   *
   * If a model is set and the flags change, contents are rebuilt, so if setting
   * properties individually, set flags before model to avoid a redundant rebuild.
   *
   * Since: 4.14
   */
  g_object_class_install_property (object_class,
                                   PROP_FLAGS,
                                   g_param_spec_flags ("flags", NULL, NULL,
                                                       SIT_TYPE_POPOVER_MENU_FLAGS,
                                                       SIT_POPOVER_MENU_SLIDING,
                                                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS
                                                         | G_PARAM_EXPLICIT_NOTIFY));

  add_arrow_bindings (widget_class, SIT_KEY_Up, SIT_DIR_UP);
  add_arrow_bindings (widget_class, SIT_KEY_Down, SIT_DIR_DOWN);
  add_arrow_bindings (widget_class, SIT_KEY_Left, SIT_DIR_LEFT);
  add_arrow_bindings (widget_class, SIT_KEY_Right, SIT_DIR_RIGHT);

  add_tab_bindings (widget_class, 0, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK | SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);

  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_Return, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_ISO_Enter, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_KP_Enter, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_space, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_KP_Space, 0,
                                       "activate-default", NULL);

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_MENU);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_popover_menu_buildable_add_child (SitBuildable *buildable,
                                      SitBuilder   *builder,
                                      GObject      *child,
                                      const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      if (!sit_popover_menu_add_child (SIT_POPOVER_MENU (buildable), SIT_WIDGET (child), type))
        g_warning ("No such custom attribute: %s", type);
    }
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_popover_menu_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_popover_menu_buildable_add_child;
}

static void
sit_popover_menu_rebuild_contents (SitPopoverMenu *popover)
{
  SitWidget *stack;
  SitWidget *child;

  stack = sit_popover_menu_get_stack (popover);
  while ((child = sit_widget_get_first_child (stack)))
    sit_stack_remove (SIT_STACK (stack), child);

  if (popover->model)
    sit_menu_section_box_new_toplevel (popover, popover->model, popover->flags);
}

/**
 * sit_popover_menu_new:
 *
 * Creates a new popover menu.
 *
 * Returns: a new `SitPopoverMenu`
 */
SitWidget *
sit_popover_menu_new (void)
{
  SitWidget *popover;

  popover = g_object_new (SIT_TYPE_POPOVER_MENU,
                          "autohide", TRUE,
                          NULL);

  return popover;
}

/*<private>
 * sit_popover_menu_open_submenu:
 * @popover: a `SitPopoverMenu`
 * @name: the name of the menu to switch to
 *
 * Opens a submenu of the @popover. The @name
 * must be one of the names given to the submenus
 * of @popover with `SitPopoverMenu:submenu`, or
 * "main" to switch back to the main menu.
 *
 * `SitModelButton` will open submenus automatically
 * when the `SitModelButton:menu-name` property is set,
 * so this function is only needed when you are using
 * other kinds of widgets to initiate menu changes.
 */
void
sit_popover_menu_open_submenu (SitPopoverMenu *popover,
                               const char     *name)
{
  SitWidget *stack;

  g_return_if_fail (SIT_IS_POPOVER_MENU (popover));

  stack = sit_popover_menu_get_stack (popover);
  sit_stack_set_visible_child_name (SIT_STACK (stack), name);
}

void
sit_popover_menu_add_submenu (SitPopoverMenu *popover,
                              SitWidget      *submenu,
                              const char     *name)
{
  SitWidget *stack = sit_popover_menu_get_stack (popover);
  sit_stack_add_named (SIT_STACK (stack), submenu, name);
}

/**
 * sit_popover_menu_new_from_model:
 * @model: (nullable): a `GMenuModel`
 *
 * Creates a `SitPopoverMenu` and populates it according to @model.
 *
 * The created buttons are connected to actions found in the
 * `SitApplicationWindow` to which the popover belongs - typically
 * by means of being attached to a widget that is contained within
 * the `SitApplicationWindow`s widget hierarchy.
 *
 * Actions can also be added using [method@Sit.Widget.insert_action_group]
 * on the menus attach widget or on any of its parent widgets.
 *
 * This function creates menus with sliding submenus.
 * See [ctor@Sit.PopoverMenu.new_from_model_full] for a way
 * to control this.
 *
 * Returns: the new `SitPopoverMenu`
 */
SitWidget *
sit_popover_menu_new_from_model (GMenuModel *model)

{
  return sit_popover_menu_new_from_model_full (model, SIT_POPOVER_MENU_SLIDING);
}

/**
 * sit_popover_menu_new_from_model_full:
 * @model: a `GMenuModel`
 * @flags: flags that affect how the menu is created
 *
 * Creates a `SitPopoverMenu` and populates it according to @model.
 *
 * The created buttons are connected to actions found in the
 * action groups that are accessible from the parent widget.
 * This includes the `SitApplicationWindow` to which the popover
 * belongs. Actions can also be added using [method@Sit.Widget.insert_action_group]
 * on the parent widget or on any of its parent widgets.
 *
 * Returns: the new `SitPopoverMenu`
 */
SitWidget *
sit_popover_menu_new_from_model_full (GMenuModel          *model,
                                      SitPopoverMenuFlags  flags)
{
  SitWidget *popover;

  g_return_val_if_fail (model == NULL || G_IS_MENU_MODEL (model), NULL);

  popover = sit_popover_menu_new ();
  sit_popover_menu_set_flags (SIT_POPOVER_MENU (popover), flags);
  sit_popover_menu_set_menu_model (SIT_POPOVER_MENU (popover), model);

  return popover;
}

/**
 * sit_popover_menu_set_menu_model:
 * @popover: a `SitPopoverMenu`
 * @model: (nullable): a `GMenuModel`
 *
 * Sets a new menu model on @popover.
 *
 * The existing contents of @popover are removed, and
 * the @popover is populated with new contents according
 * to @model.
 */
void
sit_popover_menu_set_menu_model (SitPopoverMenu *popover,
                                 GMenuModel     *model)
{
  g_return_if_fail (SIT_IS_POPOVER_MENU (popover));
  g_return_if_fail (model == NULL || G_IS_MENU_MODEL (model));

  if (g_set_object (&popover->model, model))
    {
      sit_popover_menu_rebuild_contents (popover);
      g_object_notify (G_OBJECT (popover), "menu-model");
    }
}

/**
 * sit_popover_menu_set_flags:
 * @popover: a `SitPopoverMenu`
 * @flags: a set of `SitPopoverMenuFlags`
 *
 * Sets the flags that @popover uses to create/display a menu from its model.
 *
 * If a model is set and the flags change, contents are rebuilt, so if setting
 * properties individually, set flags before model to avoid a redundant rebuild.
 *
 * Since: 4.14
 */
void
sit_popover_menu_set_flags (SitPopoverMenu      *popover,
                            SitPopoverMenuFlags  flags)
{
  g_return_if_fail (SIT_IS_POPOVER_MENU (popover));

  if (popover->flags == flags)
    return;

  popover->flags = flags;

  /* This shouldn’t happen IRL, but notify test unsets :child, so dodge error */
  if (sit_popover_get_child (SIT_POPOVER (popover)) != NULL)
    sit_popover_menu_rebuild_contents (popover);

  g_object_notify (G_OBJECT (popover), "flags");
}

/**
 * sit_popover_menu_get_menu_model:
 * @popover: a `SitPopoverMenu`
 *
 * Returns the menu model used to populate the popover.
 *
 * Returns: (transfer none) (nullable): the menu model of @popover
 */
GMenuModel *
sit_popover_menu_get_menu_model (SitPopoverMenu *popover)
{
  g_return_val_if_fail (SIT_IS_POPOVER_MENU (popover), NULL);

  return popover->model;
}

/**
 * sit_popover_menu_get_flags:
 * @popover: a `SitPopoverMenu`
 *
 * Returns the flags that @popover uses to create/display a menu from its model.
 *
 * Returns: the `SitPopoverMenuFlags`
 *
 * Since: 4.14
 */
SitPopoverMenuFlags
sit_popover_menu_get_flags (SitPopoverMenu *popover)
{
  g_return_val_if_fail (SIT_IS_POPOVER_MENU (popover), 0);

  return popover->flags;
}

/**
 * sit_popover_menu_add_child:
 * @popover: a `SitPopoverMenu`
 * @child: the `SitWidget` to add
 * @id: the ID to insert @child at
 *
 * Adds a custom widget to a generated menu.
 *
 * For this to work, the menu model of @popover must have
 * an item with a `custom` attribute that matches @id.
 *
 * Returns: %TRUE if @id was found and the widget added
 */
gboolean
sit_popover_menu_add_child (SitPopoverMenu *popover,
                            SitWidget      *child,
                            const char     *id)
{

  g_return_val_if_fail (SIT_IS_POPOVER_MENU (popover), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);
  g_return_val_if_fail (id != NULL, FALSE);

  return sit_menu_section_box_add_custom (popover, child, id);
}

/**
 * sit_popover_menu_remove_child:
 * @popover: a `SitPopoverMenu`
 * @child: the `SitWidget` to remove
 *
 * Removes a widget that has previously been added with
 * [method@Sit.PopoverMenu.add_child]
 *
 * Returns: %TRUE if the widget was removed
 */
gboolean
sit_popover_menu_remove_child (SitPopoverMenu *popover,
                               SitWidget      *child)
{

  g_return_val_if_fail (SIT_IS_POPOVER_MENU (popover), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);

  return sit_menu_section_box_remove_custom (popover, child);
}
