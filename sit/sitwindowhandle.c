/*
 * Copyright (c) 2020 Alexander Mikhaylenko <alexm@gnome.org>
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
 */

#include "config.h"

#include "sitwindowhandle.h"

#include "sitbinlayout.h"
#include "sitbox.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitdragsourceprivate.h"
#include "sitgestureclick.h"
#include "sitgesturedrag.h"
#include "sitgestureprivate.h"
#include <glib/gi18n-lib.h>
#include "sitmodelbuttonprivate.h"
#include "sitnative.h"
#include "sitpopovermenuprivate.h"
#include "sitprivate.h"
#include "sitseparator.h"
#include "sitwidgetprivate.h"


/**
 * SitWindowHandle:
 *
 * Implements titlebar functionality for a window.
 *
 * When added into a window, it can be dragged to move the window,
 * and it implements the right click, double click and middle click
 * behaviors that are expected of a titlebar.
 *
 * # CSS nodes
 *
 * `SitWindowHandle` has a single CSS node with the name `windowhandle`.
 *
 * # Accessibility
 *
 * Until SIT 4.10, `SitWindowHandle` used the [enum@Sit.AccessibleRole.group] role.
 *
 * Starting from SIT 4.12, `SitWindowHandle` uses the [enum@Sit.AccessibleRole.generic]
 * role.
 */

struct _SitWindowHandle {
  SitWidget parent_instance;

  SitGesture *click_gesture;
  SitGesture *drag_gesture;

  SitWidget *child;
  SitWidget *fallback_menu;
};

enum {
  PROP_0,
  PROP_CHILD,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

static void sit_window_handle_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitWindowHandle, sit_window_handle, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_window_handle_buildable_iface_init))

static void
lower_window (SitWindowHandle *self)
{
  SitSurface *surface =
    sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));

  sit_toplevel_lower (SIT_TOPLEVEL (surface));
}

static SitWindow *
get_window (SitWindowHandle *self)
{
  SitRoot *root = sit_widget_get_root (SIT_WIDGET (self));

  if (SIT_IS_WINDOW (root))
    return SIT_WINDOW (root);

  return NULL;
}

static void
restore_window_clicked (SitModelButton  *button,
                        SitWindowHandle *self)
{
  SitWindow *window = get_window (self);

  if (!window)
    return;

  if (sit_window_is_maximized (window))
    sit_window_unmaximize (window);
}

static void
minimize_window_clicked (SitModelButton  *button,
                         SitWindowHandle *self)
{
  SitWindow *window = get_window (self);

  if (!window)
    return;

  /* Turns out, we can't minimize a maximized window */
  if (sit_window_is_maximized (window))
    sit_window_unmaximize (window);

  sit_window_minimize (window);
}

static void
maximize_window_clicked (SitModelButton  *button,
                         SitWindowHandle *self)
{
  SitWindow *window = get_window (self);

  if (window)
    sit_window_maximize (window);
}

static void
close_window_clicked (SitModelButton  *button,
                      SitWindowHandle *self)
{
  SitWindow *window = get_window (self);

  if (window)
    sit_window_close (window);
}

static void
popup_menu_closed (SitPopover      *popover,
                   SitWindowHandle *self)
{
  g_clear_pointer (&self->fallback_menu, sit_widget_unparent);
}

static void
do_popup_fallback (SitWindowHandle *self,
                   SitEvent        *event)
{
  SitRectangle rect = { 0, 0, 1, 1 };
  SitDevice *device;
  SitSeat *seat;
  SitWidget *box, *menuitem;
  SitWindow *window;
  gboolean maximized, resizable, deletable;

  g_clear_pointer (&self->fallback_menu, sit_widget_unparent);

  window = get_window (self);

  if (window)
    {
      maximized = sit_window_is_maximized (window);
      resizable = sit_window_get_resizable (window);
      deletable = sit_window_get_deletable (window);
    }
  else
    {
      maximized = FALSE;
      resizable = FALSE;
      deletable = FALSE;
    }

  self->fallback_menu = sit_popover_menu_new ();
  sit_widget_set_parent (self->fallback_menu, SIT_WIDGET (self));

  sit_popover_set_has_arrow (SIT_POPOVER (self->fallback_menu), FALSE);
  sit_widget_set_halign (self->fallback_menu, SIT_ALIGN_START);


  device = sit_event_get_device (event);
  seat = sit_event_get_seat (event);

  if (device == sit_seat_get_keyboard (seat))
    device = sit_seat_get_pointer (seat);

  if (device)
    {
      SitNative *native;
      SitSurface *surface;
      double px, py;
      double nx, ny;
      graphene_point_t p;

      native = sit_widget_get_native (SIT_WIDGET (self));
      surface = sit_native_get_surface (native);
      sit_surface_get_device_position (surface, device, &px, &py, NULL);
      sit_native_get_surface_transform (native, &nx, &ny);

      if (!sit_widget_compute_point (SIT_WIDGET (sit_widget_get_native (SIT_WIDGET (self))),
                                     SIT_WIDGET (self),
                                     &GRAPHENE_POINT_INIT (px - nx, py - ny),
                                     &p))
        graphene_point_init (&p, 0, 0);

      rect.x = p.x;
      rect.y = p.y;
    }

  sit_popover_set_pointing_to (SIT_POPOVER (self->fallback_menu), &rect);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_popover_menu_add_submenu (SIT_POPOVER_MENU (self->fallback_menu), box, "main");

  menuitem = sit_model_button_new ();
  g_object_set (menuitem, "text", _("Restore"), NULL);
  sit_widget_set_sensitive (menuitem, maximized && resizable);
  g_signal_connect (G_OBJECT (menuitem), "clicked",
                    G_CALLBACK (restore_window_clicked), self);
  sit_box_append (SIT_BOX (box), menuitem);

  menuitem = sit_model_button_new ();
  g_object_set (menuitem, "text", _("Minimize"), NULL);
  g_signal_connect (G_OBJECT (menuitem), "clicked",
                    G_CALLBACK (minimize_window_clicked), self);
  sit_box_append (SIT_BOX (box), menuitem);

  menuitem = sit_model_button_new ();
  g_object_set (menuitem, "text", _("Maximize"), NULL);
  sit_widget_set_sensitive (menuitem, resizable && !maximized);
  g_signal_connect (G_OBJECT (menuitem), "clicked",
                    G_CALLBACK (maximize_window_clicked), self);
  sit_box_append (SIT_BOX (box), menuitem);

  menuitem = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (box), menuitem);

  menuitem = sit_model_button_new ();
  g_object_set (menuitem, "text", _("Close"), NULL);
  sit_widget_set_sensitive (menuitem, deletable);
  g_signal_connect (G_OBJECT (menuitem), "clicked",
                    G_CALLBACK (close_window_clicked), self);
  sit_box_append (SIT_BOX (box), menuitem);

  g_signal_connect (self->fallback_menu, "closed",
                    G_CALLBACK (popup_menu_closed), self);
  sit_popover_popup (SIT_POPOVER (self->fallback_menu));
}

static void
do_popup (SitWindowHandle *self,
          SitGestureClick *gesture)
{
  SitSurface *surface =
    sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));
  SitEventSequence *sequence;
  SitEvent *event;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);
  if (!event)
    return;

  if (!sit_toplevel_show_window_menu (SIT_TOPLEVEL (surface), event))
    do_popup_fallback (self, event);
}

static gboolean
perform_titlebar_action_fallback (SitWindowHandle    *self,
                                  SitGestureClick    *click_gesture,
                                  SitTitlebarGesture  gesture)
{
  SitSettings *settings;
  char *action = NULL;
  gboolean retval = TRUE;

  settings = sit_widget_get_settings (SIT_WIDGET (self));
  switch (gesture)
    {
    case SIT_TITLEBAR_GESTURE_DOUBLE_CLICK:
      g_object_get (settings, "sit-titlebar-double-click", &action, NULL);
      break;
    case SIT_TITLEBAR_GESTURE_MIDDLE_CLICK:
      g_object_get (settings, "sit-titlebar-middle-click", &action, NULL);
      break;
    case SIT_TITLEBAR_GESTURE_RIGHT_CLICK:
      g_object_get (settings, "sit-titlebar-right-click", &action, NULL);
      break;
    default:
      break;
    }

  if (action == NULL)
    retval = FALSE;
  else if (g_str_equal (action, "none"))
    retval = FALSE;
    /* treat all maximization variants the same */
  else if (g_str_has_prefix (action, "toggle-maximize"))
    sit_widget_activate_action (SIT_WIDGET (self),
                                "window.toggle-maximized",
                                NULL);
  else if (g_str_equal (action, "lower"))
    lower_window (self);
  else if (g_str_equal (action, "minimize"))
    sit_widget_activate_action (SIT_WIDGET (self),
                                "window.minimize",
                                NULL);
  else if (g_str_equal (action, "menu"))
    do_popup (self, click_gesture);
  else
    {
      g_warning ("Unsupported titlebar action %s", action);
      retval = FALSE;
    }

  g_free (action);

  return retval;
}

static gboolean
perform_titlebar_action (SitWindowHandle *self,
			 SitGestureClick *click_gesture,
                         guint            button,
                         int              n_press)
{
  SitSurface *surface =
    sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));
  SitTitlebarGesture gesture;

  switch (button)
    {
    case SIT_BUTTON_PRIMARY:
      if (n_press == 2)
        gesture = SIT_TITLEBAR_GESTURE_DOUBLE_CLICK;
      else
        return FALSE;
      break;
    case SIT_BUTTON_MIDDLE:
      gesture = SIT_TITLEBAR_GESTURE_MIDDLE_CLICK;
      break;
    case SIT_BUTTON_SECONDARY:
      gesture = SIT_TITLEBAR_GESTURE_RIGHT_CLICK;
      break;
    default:
      return FALSE;
    }

  if (sit_toplevel_titlebar_gesture (SIT_TOPLEVEL (surface), gesture))
    return TRUE;

  return perform_titlebar_action_fallback (self, click_gesture, gesture);
}

static void
click_gesture_pressed_cb (SitGestureClick *gesture,
                          int              n_press,
                          double           x,
                          double           y,
                          SitWindowHandle *self)
{
  SitWidget *widget;
  guint button;

  widget = SIT_WIDGET (self);
  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));

  if (n_press > 1)
    sit_gesture_set_state (self->drag_gesture, SIT_EVENT_SEQUENCE_DENIED);

  if (sit_display_device_is_grabbed (sit_widget_get_display (widget),
                                     sit_gesture_get_device (SIT_GESTURE (gesture))))
    {
      sit_gesture_set_state (self->drag_gesture, SIT_EVENT_SEQUENCE_DENIED);
      return;
    }

  switch (button)
    {
    case SIT_BUTTON_PRIMARY:
      if (n_press == 2)
        {
          perform_titlebar_action (self, gesture, button, n_press);
          sit_gesture_set_state (SIT_GESTURE (gesture),
				 SIT_EVENT_SEQUENCE_CLAIMED);
        }
      break;

    case SIT_BUTTON_SECONDARY:
      if (perform_titlebar_action (self, gesture, button, n_press))
        sit_gesture_set_state (SIT_GESTURE (gesture),
			       SIT_EVENT_SEQUENCE_CLAIMED);

      sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
      sit_event_controller_reset (SIT_EVENT_CONTROLLER (self->drag_gesture));
      break;

    case SIT_BUTTON_MIDDLE:
      if (perform_titlebar_action (self, gesture, button, n_press))
        sit_gesture_set_state (SIT_GESTURE (gesture),
			       SIT_EVENT_SEQUENCE_CLAIMED);
      break;

    default:
      return;
    }
}

static void
drag_gesture_update_cb (SitGestureDrag  *gesture,
                        double           offset_x,
                        double           offset_y,
                        SitWindowHandle *self)
{
  if (sit_drag_check_threshold_double (SIT_WIDGET (self), 0, 0, offset_x, offset_y))
    {
      double start_x, start_y;
      double native_x, native_y;
      graphene_point_t p;
      SitNative *native;
      SitSurface *surface;

      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

      sit_gesture_drag_get_start_point (gesture, &start_x, &start_y);

      native = sit_widget_get_native (SIT_WIDGET (self));

      if (!sit_widget_compute_point (SIT_WIDGET (self),
                                     SIT_WIDGET (native),
                                     &GRAPHENE_POINT_INIT (start_x, start_y),
                                     &p))
        graphene_point_init (&p, start_x, start_y);

      sit_native_get_surface_transform (native, &native_x, &native_y);
      p.x += native_x;
      p.y += native_y;

      if (SIT_IS_WINDOW (native))
        sit_window_unfullscreen (SIT_WINDOW (native));

      surface = sit_native_get_surface (native);
      if (SIT_IS_TOPLEVEL (surface))
        sit_toplevel_begin_move (SIT_TOPLEVEL (surface),
                                 sit_gesture_get_device (SIT_GESTURE (gesture)),
                                 sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture)),
                                 p.x, p.y,
                                 sit_event_controller_get_current_event_time (SIT_EVENT_CONTROLLER (gesture)));

      sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
      sit_event_controller_reset (SIT_EVENT_CONTROLLER (self->click_gesture));
    }
}

static void
sit_window_handle_unrealize (SitWidget *widget)
{
  SitWindowHandle *self = SIT_WINDOW_HANDLE (widget);

  g_clear_pointer (&self->fallback_menu, sit_widget_unparent);

  SIT_WIDGET_CLASS (sit_window_handle_parent_class)->unrealize (widget);
}

static void
sit_window_handle_dispose (GObject *object)
{
  SitWindowHandle *self = SIT_WINDOW_HANDLE (object);

  g_clear_pointer (&self->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_window_handle_parent_class)->dispose (object);
}

static void
sit_window_handle_get_property (GObject    *object,
                                guint       prop_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  SitWindowHandle *self = SIT_WINDOW_HANDLE (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      g_value_set_object (value, sit_window_handle_get_child (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_handle_set_property (GObject      *object,
                                guint         prop_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitWindowHandle *self = SIT_WINDOW_HANDLE (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      sit_window_handle_set_child (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_handle_class_init (SitWindowHandleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_window_handle_dispose;
  object_class->get_property = sit_window_handle_get_property;
  object_class->set_property = sit_window_handle_set_property;

  widget_class->unrealize = sit_window_handle_unrealize;

  /**
   * SitWindowHandle:child:
   *
   * The child widget.
   */
  props[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("windowhandle"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static void
sit_window_handle_init (SitWindowHandle *self)
{
  self->click_gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (self->click_gesture), 0);
  g_signal_connect (self->click_gesture, "pressed",
                    G_CALLBACK (click_gesture_pressed_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (self->click_gesture));

  self->drag_gesture = sit_gesture_drag_new ();
  g_signal_connect (self->drag_gesture, "drag-update",
                    G_CALLBACK (drag_gesture_update_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (self->drag_gesture));
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_window_handle_buildable_add_child (SitBuildable *buildable,
                                       SitBuilder   *builder,
                                       GObject      *child,
                                       const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_window_handle_set_child (SIT_WINDOW_HANDLE (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_window_handle_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_window_handle_buildable_add_child;
}

/**
 * sit_window_handle_new:
 *
 * Creates a new `SitWindowHandle`.
 *
 * Returns: a new `SitWindowHandle`.
 */
SitWidget *
sit_window_handle_new (void)
{
  return g_object_new (SIT_TYPE_WINDOW_HANDLE, NULL);
}

/**
 * sit_window_handle_get_child:
 * @self: a `SitWindowHandle`
 *
 * Gets the child widget of @self.
 *
 * Returns: (nullable) (transfer none): the child widget of @self
 */
SitWidget *
sit_window_handle_get_child (SitWindowHandle *self)
{
  g_return_val_if_fail (SIT_IS_WINDOW_HANDLE (self), NULL);

  return self->child;
}

/**
 * sit_window_handle_set_child:
 * @self: a `SitWindowHandle`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @self.
 */
void
sit_window_handle_set_child (SitWindowHandle *self,
                             SitWidget       *child)
{
  g_return_if_fail (SIT_IS_WINDOW_HANDLE (self));
  g_return_if_fail (child == NULL || self->child == child || sit_widget_get_parent (child) == NULL);

  if (self->child == child)
    return;

  g_clear_pointer (&self->child, sit_widget_unparent);

  self->child = child;

  if (child)
    sit_widget_set_parent (child, SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CHILD]);
}
