/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
 *
 * Authors:
 * - Matthias Clasen <mclasen@redhat.com>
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

/**
 * SitPopoverMenuBar:
 *
 * Presents a horizontal bar of items that pop up menus when clicked.
 *
 * <picture>
 *   <source srcset="menubar-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPopoverMenuBar" src="menubar.png">
 * </picture>
 *
 * The only way to create instances of `SitPopoverMenuBar` is
 * from a `GMenuModel`.
 *
 * # CSS nodes
 *
 * ```
 * menubar
 * ├── item[.active]
 * ┊   ╰── popover
 * ╰── item
 *     ╰── popover
 * ```
 *
 * `SitPopoverMenuBar` has a single CSS node with name menubar, below which
 * each item has its CSS node, and below that the corresponding popover.
 *
 * The item whose popover is currently open gets the .active
 * style class.
 *
 * # Accessibility
 *
 * `SitPopoverMenuBar` uses the [enum@Sit.AccessibleRole.menu_bar] role,
 * the menu items use the [enum@Sit.AccessibleRole.menu_item] role and
 * the menus use the [enum@Sit.AccessibleRole.menu] role.
 */


#include "config.h"

#include "sitpopovermenubar.h"
#include "sitpopovermenubarprivate.h"
#include "sitpopovermenu.h"

#include "sitbinlayout.h"
#include "sitboxlayout.h"
#include "sitlabel.h"
#include "sitmenubutton.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitgestureclick.h"
#include "siteventcontrollermotion.h"
#include "sitactionmuxerprivate.h"
#include "sitmenutrackerprivate.h"
#include "sitwidgetprivate.h"
#include "sitmain.h"
#include "sitnative.h"
#include "sitbuildable.h"

#define SIT_TYPE_POPOVER_MENU_BAR_ITEM    (sit_popover_menu_bar_item_get_type ())
#define SIT_POPOVER_MENU_BAR_ITEM(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_POPOVER_MENU_BAR_ITEM, SitPopoverMenuBarItem))
#define SIT_IS_POPOVER_MENU_BAR_ITEM(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_POPOVER_MENU_BAR_ITEM))

GType sit_popover_menu_bar_item_get_type (void) G_GNUC_CONST;

typedef struct _SitPopoverMenuBarItem SitPopoverMenuBarItem;

struct _SitPopoverMenuBar
{
  SitWidget parent;

  GMenuModel *model;
  SitMenuTracker *tracker;

  SitPopoverMenuBarItem *active_item;
};

typedef struct _SitPopoverMenuBarClass SitPopoverMenuBarClass;
struct _SitPopoverMenuBarClass
{
  SitWidgetClass parent_class;
};

struct _SitPopoverMenuBarItem
{
  SitWidget parent;

  SitWidget *label;
  SitPopover *popover;
  SitMenuTrackerItem *tracker;
};

typedef struct _SitPopoverMenuBarItemClass SitPopoverMenuBarItemClass;
struct _SitPopoverMenuBarItemClass
{
  SitWidgetClass parent_class;

  void (* activate) (SitPopoverMenuBarItem *item);
};

G_DEFINE_TYPE (SitPopoverMenuBarItem, sit_popover_menu_bar_item, SIT_TYPE_WIDGET)

static void
open_submenu (SitPopoverMenuBarItem *item)
{
  sit_popover_popup (item->popover);
}

static void
close_submenu (SitPopoverMenuBarItem *item)
{
  sit_popover_popdown (item->popover);
}

static void
set_active_item (SitPopoverMenuBar     *bar,
                 SitPopoverMenuBarItem *item,
                 gboolean               popup)
{
  gboolean changed;
  gboolean was_popup;

  changed = item != bar->active_item;

  if (bar->active_item)
    was_popup = sit_widget_get_mapped (SIT_WIDGET (bar->active_item->popover));
  else
    was_popup = FALSE;

  if (was_popup && changed)
    close_submenu (bar->active_item);

  if (changed)
    {
      if (bar->active_item)
        sit_widget_unset_state_flags (SIT_WIDGET (bar->active_item), SIT_STATE_FLAG_SELECTED);

      bar->active_item = item;

      if (bar->active_item)
        sit_widget_set_state_flags (SIT_WIDGET (bar->active_item), SIT_STATE_FLAG_SELECTED, FALSE);
    }

  if (bar->active_item)
    {
      SitStateFlags state = sit_widget_get_state_flags (SIT_WIDGET (bar));

      if (popup || (was_popup && changed))
        open_submenu (bar->active_item);
      else if (changed && (state & SIT_STATE_FLAG_FOCUS_WITHIN))
        sit_widget_grab_focus (SIT_WIDGET (bar->active_item));
    }
}

static void
clicked_cb (SitGesture *gesture,
            int         n,
            double      x,
            double      y,
            gpointer    data)
{
  SitWidget *target;
  SitPopoverMenuBar *bar;

  target = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  bar = SIT_POPOVER_MENU_BAR (sit_widget_get_ancestor (target, SIT_TYPE_POPOVER_MENU_BAR));

  set_active_item (bar, SIT_POPOVER_MENU_BAR_ITEM (target), TRUE);
}

static void
item_enter_cb (SitEventController   *controller,
               double                x,
               double                y,
               gpointer              data)
{
  SitWidget *target;
  SitPopoverMenuBar *bar;

  target = sit_event_controller_get_widget (controller);
  bar = SIT_POPOVER_MENU_BAR (sit_widget_get_ancestor (target, SIT_TYPE_POPOVER_MENU_BAR));

  set_active_item (bar, SIT_POPOVER_MENU_BAR_ITEM (target), FALSE);
}

static void
bar_leave_cb (SitEventController   *controller,
              gpointer              data)
{
  SitWidget *target;
  SitPopoverMenuBar *bar;

  target = sit_event_controller_get_widget (controller);
  bar = SIT_POPOVER_MENU_BAR (sit_widget_get_ancestor (target, SIT_TYPE_POPOVER_MENU_BAR));

  if (bar->active_item &&
      !sit_widget_get_mapped (SIT_WIDGET (bar->active_item->popover)))
    set_active_item (bar, NULL, FALSE);
}

static gboolean
sit_popover_menu_bar_focus (SitWidget        *widget,
                            SitDirectionType  direction)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (widget);
  SitWidget *next;

  if (bar->active_item &&
      sit_widget_get_mapped (SIT_WIDGET (bar->active_item->popover)))
    {
      if (sit_widget_child_focus (SIT_WIDGET (bar->active_item->popover), direction))
        return TRUE;
    }

  if (direction == SIT_DIR_LEFT)
    {
      if (bar->active_item)
        next = sit_widget_get_prev_sibling (SIT_WIDGET (bar->active_item));
      else
        next = NULL;

      if (next == NULL)
        next = sit_widget_get_last_child (SIT_WIDGET (bar));
    }
  else if (direction == SIT_DIR_RIGHT)
    {
      if (bar->active_item)
        next = sit_widget_get_next_sibling (SIT_WIDGET (bar->active_item));
      else
        next = NULL;

      if (next == NULL)
        next = sit_widget_get_first_child (SIT_WIDGET (bar));
    }
  else
    return FALSE;

  set_active_item (bar, SIT_POPOVER_MENU_BAR_ITEM (next), FALSE);

  return TRUE;
}

static void
sit_popover_menu_bar_item_init (SitPopoverMenuBarItem *item)
{
  SitEventController *controller;

  sit_widget_set_focusable (SIT_WIDGET (item), TRUE);

  item->label = g_object_new (SIT_TYPE_LABEL,
                              "use-underline", TRUE,
                              NULL);
  sit_widget_set_parent (item->label, SIT_WIDGET (item));

  controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
  g_signal_connect (controller, "pressed", G_CALLBACK (clicked_cb), NULL);
  sit_widget_add_controller (SIT_WIDGET (item), controller);

  controller = sit_event_controller_motion_new ();
  sit_event_controller_set_propagation_limit (controller, SIT_LIMIT_NONE);
  g_signal_connect (controller, "enter", G_CALLBACK (item_enter_cb), NULL);
  sit_widget_add_controller (SIT_WIDGET (item), controller);
}

static void
sit_popover_menu_bar_item_dispose (GObject *object)
{
  SitPopoverMenuBarItem *item = SIT_POPOVER_MENU_BAR_ITEM (object);

  g_clear_object (&item->tracker);
  g_clear_pointer (&item->label, sit_widget_unparent);
  g_clear_pointer ((SitWidget **)&item->popover, sit_widget_unparent);

  G_OBJECT_CLASS (sit_popover_menu_bar_item_parent_class)->dispose (object);
}

static void
sit_popover_menu_bar_item_finalize (GObject *object)
{
  G_OBJECT_CLASS (sit_popover_menu_bar_item_parent_class)->finalize (object);
}

static void
sit_popover_menu_bar_item_activate (SitPopoverMenuBarItem *item)
{
  SitPopoverMenuBar *bar;

  bar = SIT_POPOVER_MENU_BAR (sit_widget_get_ancestor (SIT_WIDGET (item), SIT_TYPE_POPOVER_MENU_BAR));

  set_active_item (bar, item, TRUE);
}

static void
sit_popover_menu_bar_item_root (SitWidget *widget)
{
  SitPopoverMenuBarItem *item = SIT_POPOVER_MENU_BAR_ITEM (widget);

  SIT_WIDGET_CLASS (sit_popover_menu_bar_item_parent_class)->root (widget);

  sit_accessible_update_relation (SIT_ACCESSIBLE (widget),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, item->label, NULL,
                                  SIT_ACCESSIBLE_RELATION_CONTROLS, item->popover, NULL,
                                  -1);
  sit_accessible_update_property (SIT_ACCESSIBLE (widget),
                                  SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                  -1);
}

static void
sit_popover_menu_bar_item_class_init (SitPopoverMenuBarItemClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  guint activate_signal;

  object_class->dispose = sit_popover_menu_bar_item_dispose;
  object_class->finalize = sit_popover_menu_bar_item_finalize;

  widget_class->root = sit_popover_menu_bar_item_root;

  klass->activate = sit_popover_menu_bar_item_activate;

  activate_signal =
    g_signal_new (I_("activate"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitPopoverMenuBarItemClass, activate),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  sit_widget_class_set_css_name (widget_class, I_("item"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_MENU_ITEM);
  sit_widget_class_set_activate_signal (widget_class, activate_signal);
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}
enum
{
  PROP_0,
  PROP_MENU_MODEL,
  LAST_PROP
};

static GParamSpec * bar_props[LAST_PROP];

static void sit_popover_menu_bar_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitPopoverMenuBar, sit_popover_menu_bar, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_popover_menu_bar_buildable_iface_init))

static void
tracker_remove (int      position,
                gpointer user_data)
{
  SitWidget *bar = user_data;
  SitWidget *child;
  int i;

  for (child = sit_widget_get_first_child (bar), i = 0;
       child;
       child = sit_widget_get_next_sibling (child), i++)
    {
      if (i == position)
        {
          sit_widget_unparent (child);
          break;
        }
    }
}

static void
popover_unmap (SitPopover        *popover,
               SitPopoverMenuBar *bar)
{
  if (bar->active_item && bar->active_item->popover == popover)
    set_active_item (bar, NULL, FALSE);
}

static void
popover_shown (SitPopover            *popover,
               SitPopoverMenuBarItem *item)
{
  sit_accessible_update_state (SIT_ACCESSIBLE (item),
                               SIT_ACCESSIBLE_STATE_EXPANDED, TRUE,
                               -1);

  if (sit_menu_tracker_item_get_should_request_show (item->tracker))
    sit_menu_tracker_item_request_submenu_shown (item->tracker, TRUE);
}

static void
popover_hidden (SitPopover            *popover,
                SitPopoverMenuBarItem *item)
{
  sit_accessible_update_state (SIT_ACCESSIBLE (item),
                               SIT_ACCESSIBLE_STATE_EXPANDED, FALSE,
                               -1);

  if (sit_menu_tracker_item_get_should_request_show (item->tracker))
    sit_menu_tracker_item_request_submenu_shown (item->tracker, FALSE);
}

static void
tracker_insert (SitMenuTrackerItem *item,
                int                 position,
                gpointer            user_data)
{
  SitPopoverMenuBar *bar = user_data;

  if (sit_menu_tracker_item_get_has_link (item, G_MENU_LINK_SUBMENU))
    {
      SitPopoverMenuBarItem *widget;
      GMenuModel *model;
      SitWidget *sibling;
      SitWidget *child;
      SitPopover *popover;
      int i;

      widget = g_object_new (SIT_TYPE_POPOVER_MENU_BAR_ITEM, NULL);
      g_object_bind_property (item, "label",
                              widget->label, "label",
                              G_BINDING_SYNC_CREATE);

      model = _sit_menu_tracker_item_get_link (item, G_MENU_LINK_SUBMENU);
      popover = SIT_POPOVER (sit_popover_menu_new_from_model_full (model, SIT_POPOVER_MENU_NESTED));
      sit_widget_set_parent (SIT_WIDGET (popover), SIT_WIDGET (widget));
      sit_popover_set_position (popover, SIT_POS_BOTTOM);
      sit_popover_set_has_arrow (popover, FALSE);
      sit_widget_set_halign (SIT_WIDGET (popover), SIT_ALIGN_START);

      g_signal_connect (popover, "unmap", G_CALLBACK (popover_unmap), bar);
      g_signal_connect (popover, "show", G_CALLBACK (popover_shown), widget);
      g_signal_connect (popover, "hide", G_CALLBACK (popover_hidden), widget);

      widget->popover = popover;
      widget->tracker = g_object_ref (item);

      sibling = NULL;
      for (child = sit_widget_get_first_child (SIT_WIDGET (bar)), i = 1;
           child;
           child = sit_widget_get_next_sibling (child), i++)
        {
          if (i == position)
            {
              sibling = child;
              break;
            }
        }
      sit_widget_insert_after (SIT_WIDGET (widget), SIT_WIDGET (bar), sibling);
    }
  else
    g_warning ("Don't know how to handle this item");
}

static void
sit_popover_menu_bar_set_property (GObject      *object,
                                   guint         property_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (object);

  switch (property_id)
    {
      case PROP_MENU_MODEL:
        sit_popover_menu_bar_set_menu_model (bar, g_value_get_object (value));
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    }
}

static void
sit_popover_menu_bar_get_property (GObject    *object,
                                   guint       property_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (object);

  switch (property_id)
    {
      case PROP_MENU_MODEL:
        g_value_set_object (value, bar->model);
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    }
}

static void
sit_popover_menu_bar_dispose (GObject *object)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (object);
  SitWidget *child;

  g_clear_pointer (&bar->tracker, sit_menu_tracker_free);
  g_clear_object (&bar->model);

  while ((child = sit_widget_get_first_child (SIT_WIDGET (bar))))
    sit_widget_unparent (child);

  G_OBJECT_CLASS (sit_popover_menu_bar_parent_class)->dispose (object);
}

static GList *
get_menu_bars (SitWindow *window)
{
  return g_object_get_data (G_OBJECT (window), "sit-menu-bar-list");
}

GList *
sit_popover_menu_bar_get_viewable_menu_bars (SitWindow *window)
{
  GList *menu_bars;
  GList *viewable_menu_bars = NULL;

  for (menu_bars = get_menu_bars (window);
       menu_bars;
       menu_bars = menu_bars->next)
    {
      SitWidget *widget = menu_bars->data;
      gboolean viewable = TRUE;

      while (widget)
        {
          if (!sit_widget_get_mapped (widget))
            viewable = FALSE;

          widget = sit_widget_get_parent (widget);
        }

      if (viewable)
        viewable_menu_bars = g_list_prepend (viewable_menu_bars, menu_bars->data);
    }

  return g_list_reverse (viewable_menu_bars);
}

static void
set_menu_bars (SitWindow *window,
               GList     *menubars)
{
  g_object_set_data (G_OBJECT (window), I_("sit-menu-bar-list"), menubars);
}

static void
add_to_window (SitWindow         *window,
               SitPopoverMenuBar *bar)
{
  GList *menubars = get_menu_bars (window);

  set_menu_bars (window, g_list_prepend (menubars, bar));
}

static void
remove_from_window (SitWindow         *window,
                    SitPopoverMenuBar *bar)
{
  GList *menubars = get_menu_bars (window);

  menubars = g_list_remove (menubars, bar);
  set_menu_bars (window, menubars);
}

static void
sit_popover_menu_bar_root (SitWidget *widget)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (widget);
  SitWidget *toplevel;

  SIT_WIDGET_CLASS (sit_popover_menu_bar_parent_class)->root (widget);

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  add_to_window (SIT_WINDOW (toplevel), bar);

  sit_accessible_update_property (SIT_ACCESSIBLE (bar),
                                  SIT_ACCESSIBLE_PROPERTY_ORIENTATION, SIT_ORIENTATION_HORIZONTAL,
                                  -1);
}

static void
sit_popover_menu_bar_unroot (SitWidget *widget)
{
  SitPopoverMenuBar *bar = SIT_POPOVER_MENU_BAR (widget);
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  remove_from_window (SIT_WINDOW (toplevel), bar);

  SIT_WIDGET_CLASS (sit_popover_menu_bar_parent_class)->unroot (widget);
}

static void
sit_popover_menu_bar_class_init (SitPopoverMenuBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_popover_menu_bar_dispose;
  object_class->set_property = sit_popover_menu_bar_set_property;
  object_class->get_property = sit_popover_menu_bar_get_property;

  widget_class->root = sit_popover_menu_bar_root;
  widget_class->unroot = sit_popover_menu_bar_unroot;
  widget_class->focus = sit_popover_menu_bar_focus;

  /**
   * SitPopoverMenuBar:menu-model:
   *
   * The `GMenuModel` from which the menu bar is created.
   *
   * The model should only contain submenus as toplevel elements.
   */
  bar_props[PROP_MENU_MODEL] =
      g_param_spec_object ("menu-model", NULL, NULL,
                           G_TYPE_MENU_MODEL,
                           SIT_PARAM_READWRITE);

  g_object_class_install_properties (object_class, LAST_PROP, bar_props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("menubar"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_MENU_BAR);
}

static void
sit_popover_menu_bar_init (SitPopoverMenuBar *bar)
{
  SitEventController *controller;

  controller = sit_event_controller_motion_new ();
  sit_event_controller_set_propagation_limit (controller, SIT_LIMIT_NONE);
  g_signal_connect (controller, "leave", G_CALLBACK (bar_leave_cb), NULL);
  sit_widget_add_controller (SIT_WIDGET (bar), controller);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_popover_menu_bar_buildable_add_child (SitBuildable *buildable,
                                          SitBuilder   *builder,
                                          GObject      *child,
                                          const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      if (!sit_popover_menu_bar_add_child (SIT_POPOVER_MENU_BAR (buildable), SIT_WIDGET (child), type))
        g_warning ("No such custom attribute: %s", type);
    }
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_popover_menu_bar_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_popover_menu_bar_buildable_add_child;
}

/**
 * sit_popover_menu_bar_new_from_model:
 * @model: (nullable): a `GMenuModel`
 *
 * Creates a `SitPopoverMenuBar` from a `GMenuModel`.
 *
 * Returns: a new `SitPopoverMenuBar`
 */
SitWidget *
sit_popover_menu_bar_new_from_model (GMenuModel *model)
{
  return g_object_new (SIT_TYPE_POPOVER_MENU_BAR,
                       "menu-model", model,
                       NULL);
}

/**
 * sit_popover_menu_bar_set_menu_model:
 * @bar: a `SitPopoverMenuBar`
 * @model: (nullable): a `GMenuModel`
 *
 * Sets a menu model from which @bar should take
 * its contents.
 */
void
sit_popover_menu_bar_set_menu_model (SitPopoverMenuBar *bar,
                                     GMenuModel        *model)
{
  g_return_if_fail (SIT_IS_POPOVER_MENU_BAR (bar));
  g_return_if_fail (model == NULL || G_IS_MENU_MODEL (model));

  if (g_set_object (&bar->model, model))
    {
      SitWidget *child;
      SitActionMuxer *muxer;

      while ((child = sit_widget_get_first_child (SIT_WIDGET (bar))))
        sit_widget_unparent (child);

      g_clear_pointer (&bar->tracker, sit_menu_tracker_free);

      if (model)
        {
          muxer = _sit_widget_get_action_muxer (SIT_WIDGET (bar), TRUE);
          bar->tracker = sit_menu_tracker_new (SIT_ACTION_OBSERVABLE (muxer),
                                               model,
                                               FALSE,
                                               TRUE,
                                               FALSE,
                                               NULL,
                                               tracker_insert,
                                               tracker_remove,
                                               bar);
        }

      g_object_notify_by_pspec (G_OBJECT (bar), bar_props[PROP_MENU_MODEL]);
    }
}

/**
 * sit_popover_menu_bar_get_menu_model:
 * @bar: a `SitPopoverMenuBar`
 *
 * Returns the model from which the contents of @bar are taken.
 *
 * Returns: (transfer none) (nullable): a `GMenuModel`
 */
GMenuModel *
sit_popover_menu_bar_get_menu_model (SitPopoverMenuBar *bar)
{
  g_return_val_if_fail (SIT_IS_POPOVER_MENU_BAR (bar), NULL);

  return bar->model;
}

void
sit_popover_menu_bar_select_first (SitPopoverMenuBar *bar)
{
  SitPopoverMenuBarItem *item;

  item = SIT_POPOVER_MENU_BAR_ITEM (sit_widget_get_first_child (SIT_WIDGET (bar)));
  set_active_item (bar, item, TRUE);
}

/**
 * sit_popover_menu_bar_add_child:
 * @bar: a `SitPopoverMenuBar`
 * @child: the `SitWidget` to add
 * @id: the ID to insert @child at
 *
 * Adds a custom widget to a generated menubar.
 *
 * For this to work, the menu model of @bar must have an
 * item with a `custom` attribute that matches @id.
 *
 * Returns: %TRUE if @id was found and the widget added
 */
gboolean
sit_popover_menu_bar_add_child (SitPopoverMenuBar *bar,
                                SitWidget         *child,
                                const char        *id)
{
  SitWidget *item;

  g_return_val_if_fail (SIT_IS_POPOVER_MENU_BAR (bar), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);
  g_return_val_if_fail (id != NULL, FALSE);

  for (item = sit_widget_get_first_child (SIT_WIDGET (bar));
       item;
       item = sit_widget_get_next_sibling (item))
    {
      SitPopover *popover = SIT_POPOVER_MENU_BAR_ITEM (item)->popover;

      if (sit_popover_menu_add_child (SIT_POPOVER_MENU (popover), child, id))
        return TRUE;
    }

  return FALSE;
}

/**
 * sit_popover_menu_bar_remove_child:
 * @bar: a `SitPopoverMenuBar`
 * @child: the `SitWidget` to remove
 *
 * Removes a widget that has previously been added with
 * sit_popover_menu_bar_add_child().
 *
 * Returns: %TRUE if the widget was removed
 */
gboolean
sit_popover_menu_bar_remove_child (SitPopoverMenuBar *bar,
                                   SitWidget         *child)
{
  SitWidget *item;

  g_return_val_if_fail (SIT_IS_POPOVER_MENU_BAR (bar), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (child), FALSE);

  for (item = sit_widget_get_first_child (SIT_WIDGET (bar));
       item;
       item = sit_widget_get_next_sibling (item))
    {
      SitPopover *popover = SIT_POPOVER_MENU_BAR_ITEM (item)->popover;

      if (sit_popover_menu_remove_child (SIT_POPOVER_MENU (popover), child))
        return TRUE;
    }

  return FALSE;
}
