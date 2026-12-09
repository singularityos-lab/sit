/*
 * Copyright © 2020 Red Hat, Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sittoplevelprivate.h"

#include "sitdisplay.h"
#include "sitdisplayenumtypes.h"
#include <glib/gi18n-lib.h>
#include "sitdisplayprivate.h"

#include <graphene-gobject.h>
#include <math.h>

/**
 * SitToplevel:
 *
 * A freestanding toplevel surface.
 *
 * The `SitToplevel` interface provides useful APIs for interacting with
 * the windowing system, such as controlling maximization and size of the
 * surface, setting icons and transient parents for dialogs.
 */

G_DEFINE_INTERFACE (SitToplevel, sit_toplevel, SIT_TYPE_SURFACE)

enum
{
  COMPUTE_SIZE,

  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0 };

static void
sit_toplevel_default_present (SitToplevel       *toplevel,
                              SitToplevelLayout *layout)
{
}

static gboolean
sit_toplevel_default_minimize (SitToplevel *toplevel)
{
  return FALSE;
}

static gboolean
sit_toplevel_default_lower (SitToplevel *toplevel)
{
  return FALSE;
}

static void
sit_toplevel_default_focus (SitToplevel *toplevel,
                            guint32      timestamp)
{
}

static gboolean
sit_toplevel_default_show_window_menu (SitToplevel *toplevel,
                                       SitEvent    *event)
{
  return FALSE;
}

static gboolean
sit_toplevel_default_titlebar_gesture (SitToplevel        *toplevel,
                                       SitTitlebarGesture  gesture)
{
  return FALSE;
}

static gboolean
sit_toplevel_default_supports_edge_constraints (SitToplevel *toplevel)
{
  return FALSE;
}

static void
sit_toplevel_default_inhibit_system_shortcuts (SitToplevel *toplevel,
                                               SitEvent    *event)
{
}

static void
sit_toplevel_default_restore_system_shortcuts (SitToplevel *toplevel)
{
}

void
sit_toplevel_notify_compute_size (SitToplevel     *toplevel,
                                  SitToplevelSize *size)
{
  g_signal_emit (toplevel, signals[COMPUTE_SIZE], 0, size);
  sit_toplevel_size_validate (size);
}

static void
sit_toplevel_default_export_handle (SitToplevel          *toplevel,
                                    GCancellable         *cancellable,
                                    GAsyncReadyCallback   callback,
                                    gpointer              user_data)
{
  GTask *task;

  task = g_task_new (toplevel, cancellable, callback, user_data);
  g_task_return_pointer (task, NULL, NULL);
  g_object_unref (task);
}

static char *
sit_toplevel_default_export_handle_finish (SitToplevel   *toplevel,
                                           GAsyncResult  *result,
                                           GError       **error)
{
  return g_task_propagate_pointer (G_TASK (result), error);
}

static void
sit_toplevel_default_unexport_handle (SitToplevel *toplevel,
                                      const char  *handle)
{
}

static void
sit_toplevel_default_init (SitToplevelInterface *iface)
{
  iface->present = sit_toplevel_default_present;
  iface->minimize = sit_toplevel_default_minimize;
  iface->lower = sit_toplevel_default_lower;
  iface->focus = sit_toplevel_default_focus;
  iface->show_window_menu = sit_toplevel_default_show_window_menu;
  iface->supports_edge_constraints = sit_toplevel_default_supports_edge_constraints;
  iface->inhibit_system_shortcuts = sit_toplevel_default_inhibit_system_shortcuts;
  iface->restore_system_shortcuts = sit_toplevel_default_restore_system_shortcuts;
  iface->titlebar_gesture = sit_toplevel_default_titlebar_gesture;
  iface->export_handle = sit_toplevel_default_export_handle;
  iface->export_handle_finish = sit_toplevel_default_export_handle_finish;
  iface->unexport_handle = sit_toplevel_default_unexport_handle;

  /**
   * SitToplevel:state:
   *
   * The state of the toplevel.
   */
  g_object_interface_install_property (iface,
      g_param_spec_flags ("state", NULL, NULL,
                          SIT_TYPE_TOPLEVEL_STATE, 0,
                          G_PARAM_READABLE | G_PARAM_STATIC_STRINGS));

  /**
   * SitToplevel:title:
   *
   * The title of the surface.
   */
  g_object_interface_install_property (iface,
      g_param_spec_string ("title", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:startup-id:
   *
   * The startup ID of the surface.
   *
   * See [class@Sit.AppLaunchContext] for more information about
   * startup feedback.
   */
  g_object_interface_install_property (iface,
      g_param_spec_string ("startup-id", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:transient-for:
   *
   * The transient parent of the surface.
   */
  g_object_interface_install_property (iface,
      g_param_spec_object ("transient-for", NULL, NULL,
                           SIT_TYPE_SURFACE,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:modal:
   *
   * Whether the surface is modal.
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("modal", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:icon-list:
   *
   * A list of textures to use as icon.
   */
  g_object_interface_install_property (iface,
      g_param_spec_pointer ("icon-list", NULL, NULL,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:decorated:
   *
   * Whether the window manager should add decorations.
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("decorated", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:deletable:
   *
   * Whether the window manager should allow to close the surface.
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("deletable", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:fullscreen-mode:
   *
   * The fullscreen mode of the surface.
   */
  g_object_interface_install_property (iface,
      g_param_spec_enum ("fullscreen-mode", NULL, NULL,
                         SIT_TYPE_FULLSCREEN_MODE,
                         SIT_FULLSCREEN_ON_CURRENT_MONITOR,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:shortcuts-inhibited:
   *
   * Whether the surface should inhibit keyboard shortcuts.
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("shortcuts-inhibited", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:capabilities:
   *
   * The capabilities that are available for this toplevel.
   *
   * Since: 4.20
   */
  g_object_interface_install_property (iface,
      g_param_spec_flags ("capabilities", NULL, NULL,
                          SIT_TYPE_TOPLEVEL_CAPABILITIES,
                          0,
                          G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel:gravity:
   *
   * The gravity to use when resizing a surface programmatically.
   *
   * Gravity describes which point of the surface we want to keep
   * fixed (meaning that the surface will grow in the opposite direction).
   * For example, a gravity of `SIT_GRAVITY_NORTH_EAST` means that we
   * want to fix top right corner of the surface.
   *
   * This property is just a hint that may affect the result when negotiating
   * toplevel sizes with the windowing system. It does not affect interactive
   * resizes started with [method@Sit.Toplevel.begin_resize].
   *
   * Since: 4.20
   */
  g_object_interface_install_property (iface,
      g_param_spec_enum ("gravity", NULL, NULL,
                         SIT_TYPE_GRAVITY,
                         SIT_GRAVITY_NORTH_EAST,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitToplevel::compute-size:
   * @toplevel: a `SitToplevel`
   * @size: (type Sit.ToplevelSize): a `SitToplevelSize`
   *
   * Emitted when the size for the surface needs to be computed, when
   * it is present.
   *
   * This signal will normally be emitted during or after a call to
   * [method@Sit.Toplevel.present], depending on the configuration
   * received by the windowing system. It may also be emitted at any
   * other point in time, in response to the windowing system
   * spontaneously changing the configuration of the toplevel surface.
   *
   * It is the responsibility of the toplevel user to handle this signal
   * and compute the desired size of the toplevel, given the information
   * passed via the [struct@Sit.ToplevelSize] object. Failing to do so
   * will result in an arbitrary size being used as a result.
   */
  signals[COMPUTE_SIZE] =
    g_signal_new (I_("compute-size"),
                  SIT_TYPE_TOPLEVEL,
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_TOPLEVEL_SIZE | G_SIGNAL_TYPE_STATIC_SCOPE);
}

guint
sit_toplevel_install_properties (GObjectClass *object_class,
                                 guint         first_prop)
{
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_STATE, "state");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_TITLE, "title");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_STARTUP_ID, "startup-id");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_TRANSIENT_FOR, "transient-for");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_MODAL, "modal");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_ICON_LIST, "icon-list");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_DECORATED, "decorated");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_DELETABLE, "deletable");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_FULLSCREEN_MODE, "fullscreen-mode");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_SHORTCUTS_INHIBITED, "shortcuts-inhibited");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_CAPABILITIES, "capabilities");
  g_object_class_override_property (object_class, first_prop + SIT_TOPLEVEL_PROP_GRAVITY, "gravity");

  return SIT_TOPLEVEL_NUM_PROPERTIES;
}

/**
 * sit_toplevel_present:
 * @toplevel: the `SitToplevel` to show
 * @layout: the `SitToplevelLayout` object used to layout
 *
 * Present @toplevel after having processed the `SitToplevelLayout` rules.
 *
 * If the toplevel was previously not showing, it will be showed,
 * otherwise it will change layout according to @layout.
 *
 * SIT may emit the [signal@Sit.Toplevel::compute-size] signal to let
 * the user of this toplevel compute the preferred size of the toplevel
 * surface.
 *
 * Presenting is asynchronous and the specified layout parameters are not
 * guaranteed to be respected.
 */
void
sit_toplevel_present (SitToplevel       *toplevel,
                      SitToplevelLayout *layout)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));
  g_return_if_fail (layout != NULL);

  SIT_TOPLEVEL_GET_IFACE (toplevel)->present (toplevel, layout);
}

/**
 * sit_toplevel_minimize:
 * @toplevel: a `SitToplevel`
 *
 * Asks to minimize the @toplevel.
 *
 * The windowing system may choose to ignore the request.
 *
 * Returns: %TRUE if the surface was minimized
 */
gboolean
sit_toplevel_minimize (SitToplevel *toplevel)
{
  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), FALSE);

  return SIT_TOPLEVEL_GET_IFACE (toplevel)->minimize (toplevel);
}

/**
 * sit_toplevel_lower:
 * @toplevel: a `SitToplevel`
 *
 * Asks to lower the @toplevel below other windows.
 *
 * The windowing system may choose to ignore the request.
 *
 * Returns: %TRUE if the surface was lowered
 */
gboolean
sit_toplevel_lower (SitToplevel *toplevel)
{
  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), FALSE);

  return SIT_TOPLEVEL_GET_IFACE (toplevel)->lower (toplevel);
}

/**
 * sit_toplevel_focus:
 * @toplevel: a `SitToplevel`
 * @timestamp: timestamp of the event triggering the surface focus
 *
 * Sets keyboard focus to @surface.
 *
 * In most cases, [sit_window_present_with_time()](../sit/method.Window.present_with_time.html)
 * should be used on a [SitWindow](../sit/class.Window.html), rather than
 * calling this function.
 */
void
sit_toplevel_focus (SitToplevel *toplevel,
                   guint32       timestamp)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  SIT_TOPLEVEL_GET_IFACE (toplevel)->focus (toplevel, timestamp);
}

/**
 * sit_toplevel_get_state:
 * @toplevel: a `SitToplevel`
 *
 * Gets the bitwise or of the currently active surface state flags,
 * from the `SitToplevelState` enumeration.
 *
 * Returns: surface state bitfield
 */
SitToplevelState
sit_toplevel_get_state (SitToplevel *toplevel)
{
  SitToplevelState state;

  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), 0);

  g_object_get (toplevel, "state", &state, NULL);

  return state;
}

/**
 * sit_toplevel_set_title:
 * @toplevel: a `SitToplevel`
 * @title: title of @surface
 *
 * Sets the title of a toplevel surface.
 *
 * The title maybe be displayed in the titlebar,
 * in lists of windows, etc.
 */
void
sit_toplevel_set_title (SitToplevel *toplevel,
                        const char  *title)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "title", title, NULL);
}

/**
 * sit_toplevel_set_startup_id:
 * @toplevel: a `SitToplevel`
 * @startup_id: a string with startup-notification identifier
 *
 * Sets the startup notification ID.
 *
 * When using SIT, typically you should use
 * [sit_window_set_startup_id()](../sit/method.Window.set_startup_id.html)
 * instead of this low-level function.
 */
void
sit_toplevel_set_startup_id (SitToplevel *toplevel,
                             const char  *startup_id)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "startup-id", startup_id, NULL);
}

/**
 * sit_toplevel_set_transient_for:
 * @toplevel: a `SitToplevel`
 * @parent: another toplevel `SitSurface`
 *
 * Sets a transient-for parent.
 *
 * Indicates to the window manager that @surface is a transient
 * dialog associated with the application surface @parent. This
 * allows the window manager to do things like center @surface
 * on @parent and keep @surface above @parent.
 *
 * See [sit_window_set_transient_for()](../sit/method.Window.set_transient_for.html)
 * if you’re using [SitWindow](../sit/class.Window.html).
 */
void
sit_toplevel_set_transient_for (SitToplevel *toplevel,
                                SitSurface  *parent)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "transient-for", parent, NULL);
}

/**
 * sit_toplevel_set_modal:
 * @toplevel: a `SitToplevel`
 * @modal: %TRUE if the surface is modal, %FALSE otherwise.
 *
 * Sets the toplevel to be modal.
 *
 * The application can use this hint to tell the
 * window manager that a certain surface has modal
 * behaviour. The window manager can use this information
 * to handle modal surfaces in a special way.
 *
 * You should only use this on surfaces for which you have
 * previously called [method@Sit.Toplevel.set_transient_for].
 */
void
sit_toplevel_set_modal (SitToplevel *toplevel,
                        gboolean     modal)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "modal", modal, NULL);
}

/**
 * sit_toplevel_set_icon_list:
 * @toplevel: a `SitToplevel`
 * @surfaces: (transfer none) (element-type SitTexture):
 *   A list of textures to use as icon, of different sizes
 *
 * Sets a list of icons for the surface.
 *
 * One of these will be used to represent the surface in iconic form.
 * The icon may be shown in window lists or task bars. Which icon
 * size is shown depends on the window manager. The window manager
 * can scale the icon but setting several size icons can give better
 * image quality.
 *
 * Note that some platforms don't support surface icons.
 */
void
sit_toplevel_set_icon_list (SitToplevel *toplevel,
                            GList       *surfaces)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "icon-list", surfaces, NULL);
}

/**
 * sit_toplevel_show_window_menu:
 * @toplevel: a `SitToplevel`
 * @event: a `SitEvent` to show the menu for
 *
 * Asks the windowing system to show the window menu.
 *
 * The window menu is the menu shown when right-clicking the titlebar
 * on traditional windows managed by the window manager. This is useful
 * for windows using client-side decorations, activating it with a
 * right-click on the window decorations.
 *
 * Returns: %TRUE if the window menu was shown and %FALSE otherwise.
 */
gboolean
sit_toplevel_show_window_menu (SitToplevel *toplevel,
                               SitEvent    *event)
{
  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), FALSE);

  return SIT_TOPLEVEL_GET_IFACE (toplevel)->show_window_menu (toplevel, event);
}

/**
 * sit_toplevel_set_decorated:
 * @toplevel: a `SitToplevel`
 * @decorated: %TRUE to request decorations
 *
 * Sets the toplevel to be decorated.
 *
 * Setting @decorated to %FALSE hints the desktop environment
 * that the surface has its own, client-side decorations and
 * does not need to have window decorations added.
 */
void
sit_toplevel_set_decorated (SitToplevel *toplevel,
                            gboolean     decorated)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "decorated", decorated, NULL);
}

/**
 * sit_toplevel_set_deletable:
 * @toplevel: a `SitToplevel`
 * @deletable: %TRUE to request a delete button
 *
 * Sets the toplevel to be deletable.
 *
 * Setting @deletable to %TRUE hints the desktop environment
 * that it should offer the user a way to close the surface.
 */
void
sit_toplevel_set_deletable (SitToplevel *toplevel,
                            gboolean     deletable)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "deletable", deletable, NULL);
}

/**
 * sit_toplevel_supports_edge_constraints:
 * @toplevel: a `SitToplevel`
 *
 * Returns whether the desktop environment supports
 * tiled window states.
 *
 * Returns: %TRUE if the desktop environment supports tiled window states
 */
gboolean
sit_toplevel_supports_edge_constraints (SitToplevel *toplevel)
{
  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), FALSE);

  return SIT_TOPLEVEL_GET_IFACE (toplevel)->supports_edge_constraints (toplevel);
}

/**
 * sit_toplevel_inhibit_system_shortcuts:
 * @toplevel: a `SitToplevel`
 * @event: (nullable): the `SitEvent` that is triggering the inhibit
 *   request, or %NULL if none is available
 *
 * Requests that the @toplevel inhibit the system shortcuts.
 *
 * This is asking the desktop environment/windowing system to let all
 * keyboard events reach the surface, as long as it is focused, instead
 * of triggering system actions.
 *
 * If granted, the rerouting remains active until the default shortcuts
 * processing is restored with [method@Sit.Toplevel.restore_system_shortcuts],
 * or the request is revoked by the desktop environment, windowing system
 * or the user.
 *
 * A typical use case for this API is remote desktop or virtual machine
 * viewers which need to inhibit the default system keyboard shortcuts
 * so that the remote session or virtual host gets those instead of the
 * local environment.
 *
 * The windowing system or desktop environment may ask the user to grant
 * or deny the request or even choose to ignore the request entirely.
 *
 * The caller can be notified whenever the request is granted or revoked
 * by listening to the [property@Sit.Toplevel:shortcuts-inhibited] property.
 */
void
sit_toplevel_inhibit_system_shortcuts (SitToplevel *toplevel,
                                       SitEvent    *event)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  SIT_TOPLEVEL_GET_IFACE (toplevel)->inhibit_system_shortcuts (toplevel,
                                                               event);
}

/**
 * sit_toplevel_restore_system_shortcuts:
 * @toplevel: a `SitToplevel`
 *
 * Restore default system keyboard shortcuts which were previously
 * inhibited.
 *
 * This undoes the effect of [method@Sit.Toplevel.inhibit_system_shortcuts].
 */
void
sit_toplevel_restore_system_shortcuts (SitToplevel *toplevel)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  SIT_TOPLEVEL_GET_IFACE (toplevel)->restore_system_shortcuts (toplevel);
}

/**
 * sit_toplevel_begin_resize:
 * @toplevel: a `SitToplevel`
 * @edge: the edge or corner from which the drag is started
 * @device: (nullable): the device used for the operation
 * @button: the button being used to drag, or 0 for a keyboard-initiated drag
 * @x: surface X coordinate of mouse click that began the drag
 * @y: surface Y coordinate of mouse click that began the drag
 * @timestamp: timestamp of mouse click that began the drag (use
 *   [method@Sit.Event.get_time])
 *
 * Begins an interactive resize operation.
 *
 * You might use this function to implement a “window resize grip.”
 */
void
sit_toplevel_begin_resize (SitToplevel    *toplevel,
                           SitSurfaceEdge  edge,
                           SitDevice      *device,
                           int             button,
                           double          x,
                           double          y,
                           guint32         timestamp)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  if (device == NULL)
    {
      SitSeat *seat = sit_display_get_default_seat (sit_surface_get_display (SIT_SURFACE (toplevel)));
      if (button == 0)
        device = sit_seat_get_keyboard (seat);
      else
        device = sit_seat_get_pointer (seat);
    }

  SIT_TOPLEVEL_GET_IFACE (toplevel)->begin_resize (toplevel,
                                                   edge,
                                                   device,
                                                   button,
                                                   x, y,
                                                   timestamp);
}

/**
 * sit_toplevel_begin_move:
 * @toplevel: a `SitToplevel`
 * @device: the device used for the operation
 * @button: the button being used to drag, or 0 for a keyboard-initiated drag
 * @x: surface X coordinate of mouse click that began the drag
 * @y: surface Y coordinate of mouse click that began the drag
 * @timestamp: timestamp of mouse click that began the drag (use
 *   [method@Sit.Event.get_time])
 *
 * Begins an interactive move operation.
 *
 * You might use this function to implement draggable titlebars.
 */
void
sit_toplevel_begin_move (SitToplevel *toplevel,
                         SitDevice   *device,
                         int          button,
                         double       x,
                         double       y,
                         guint32      timestamp)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  if (device == NULL)
    {
      SitSeat *seat = sit_display_get_default_seat (sit_surface_get_display (SIT_SURFACE (toplevel)));
      if (button == 0)
        device = sit_seat_get_keyboard (seat);
      else
        device = sit_seat_get_pointer (seat);
    }

  SIT_TOPLEVEL_GET_IFACE (toplevel)->begin_move (toplevel,
                                                 device,
                                                 button,
                                                 x, y,
                                                 timestamp);
}

/**
 * sit_toplevel_titlebar_gesture:
 * @toplevel: a `SitToplevel`
 * @gesture: a `SitTitlebarGesture`
 *
 * Performs a title bar gesture.
 *
 * Returns: whether the gesture was performed
 *
 * Since: 4.4
 */
gboolean
sit_toplevel_titlebar_gesture (SitToplevel        *toplevel,
                               SitTitlebarGesture  gesture)
{
  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), FALSE);

  return SIT_TOPLEVEL_GET_IFACE (toplevel)->titlebar_gesture (toplevel,
                                                              gesture);
}

/*< private >
 * sit_toplevel_export_handle:
 * @toplevel: a `SitToplevel`
 * @cancellable: (nullable): a `GCancellable`
 * @callback: ithe callback to call when the handle has been exported
 * @user_data: (closure callback): data to pass to @callback
 *
 * This function asynchronously obtains a handle for a toplevel surface
 * that can be passed to other processes.
 *
 * It is an error to call this function on a surface that is already
 * exported.
 *
 * When the handle is no longer needed, [method@Sit.Toplevel.unexport_handle]
 * should be called to clean up resources.
 *
 * Since: 4.10
 */
void
sit_toplevel_export_handle (SitToplevel         *toplevel,
                            GCancellable        *cancellable,
                            GAsyncReadyCallback  callback,
                            gpointer             user_data)
{
  SIT_TOPLEVEL_GET_IFACE (toplevel)->export_handle (toplevel, cancellable, callback, user_data);
}

/*< private >
 * sit_toplevel_export_handle_finish:
 * @toplevel: a `SitToplevel`
 * @result: the `GAsyncResult`
 * @error: return location for an error
 *
 * Finishes the [method@Sit.Toplevel.export_handle] call and
 * returns the resulting handle.
 *
 * Returns: (nullable) (transfer full): the exported handle,
 *   or `NULL` and @error is set
 *
 * Since: 4.10
 */
char *
sit_toplevel_export_handle_finish (SitToplevel   *toplevel,
                                   GAsyncResult  *result,
                                   GError       **error)
{
  return SIT_TOPLEVEL_GET_IFACE (toplevel)->export_handle_finish (toplevel, result, error);
}

/*< private >
 * sit_toplevel_unexport_handle:
 * @toplevel: a `SitToplevel`
 * @handle: the handle to unexport
 *
 * Destroys the handle that was obtained with [method@Sit.Toplevel.export_handle].
 *
 * It is an error to call this function on a surface that
 * does not have a handle.
 *
 * Since: 4.10
 */
void
sit_toplevel_unexport_handle (SitToplevel *toplevel,
                              const char  *handle)
{
  SIT_TOPLEVEL_GET_IFACE (toplevel)->unexport_handle (toplevel, handle);
}

/**
 * sit_toplevel_get_capabilities:
 * @toplevel: a `SitToplevel`
 *
 * The capabilities that are available for this toplevel.
 *
 * Returns: the capabilities of the `SitToplevel`.
 *
 * Since: 4.20
 */
SitToplevelCapabilities
sit_toplevel_get_capabilities (SitToplevel *toplevel)
{
  SitToplevelCapabilities caps;

  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), 0);

  g_object_get (toplevel, "capabilities", &caps, NULL);

  return caps;
}

/**
 * sit_toplevel_get_gravity:
 * @toplevel: a toplevel
 *
 * Returns the gravity that is used when changing the toplevel
 * size programmatically.
 *
 * Returns: the gravity
 *
 * Since: 4.20
 */
SitGravity
sit_toplevel_get_gravity (SitToplevel *toplevel)
{
  SitGravity gravity;

  g_return_val_if_fail (SIT_IS_TOPLEVEL (toplevel), SIT_GRAVITY_NORTH_WEST);

  g_object_get (toplevel, "gravity", &gravity, NULL);

  return gravity;
}

/**
 * sit_toplevel_set_gravity:
 * @toplevel: a toplevel
 * @gravity: the new gravity
 *
 * Sets the gravity that is used when changing the toplevel
 * size programmatically.
 *
 * Since: 4.20
 */
void
sit_toplevel_set_gravity (SitToplevel *toplevel,
                          SitGravity   gravity)
{
  g_return_if_fail (SIT_IS_TOPLEVEL (toplevel));

  g_object_set (toplevel, "gravity", gravity, NULL);
}
