/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2015 Red Hat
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
 *
 * Author: Carlos Garnacho <carlosg@gnome.org>
 */

#include "config.h"

#include <glib-object.h>
#include "sitdisplay.h"
#include "sitdevice.h"
#include "sitdevicetoolprivate.h"
#include "sitseatprivate.h"
#include "sitdeviceprivate.h"
#include <glib/gi18n-lib.h>

/**
 * SitSeat:
 *
 * Represents a collection of input devices that belong to a user.
 */

typedef struct _SitSeatPrivate SitSeatPrivate;

struct _SitSeatPrivate
{
  SitDisplay *display;
};

enum {
  DEVICE_ADDED,
  DEVICE_REMOVED,
  TOOL_ADDED,
  TOOL_REMOVED,
  N_SIGNALS
};

enum {
  PROP_0,
  PROP_DISPLAY,
  N_PROPS
};

static guint signals[N_SIGNALS] = { 0 };
static GParamSpec *props[N_PROPS] = { NULL };

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitSeat, sit_seat, G_TYPE_OBJECT)

static void
sit_seat_set_property (GObject      *object,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitSeatPrivate *priv = sit_seat_get_instance_private (SIT_SEAT (object));

  switch (prop_id)
    {
    case PROP_DISPLAY:
      priv->display = g_value_get_object (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_seat_get_property (GObject    *object,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitSeatPrivate *priv = sit_seat_get_instance_private (SIT_SEAT (object));

  switch (prop_id)
    {
    case PROP_DISPLAY:
      g_value_set_object (value, priv->display);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_seat_class_init (SitSeatClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->set_property = sit_seat_set_property;
  object_class->get_property = sit_seat_get_property;

  /**
   * SitSeat::device-added:
   * @seat: the object on which the signal is emitted
   * @device: the newly added `SitDevice`.
   *
   * Emitted when a new input device is related to this seat.
   */
  signals [DEVICE_ADDED] =
    g_signal_new (g_intern_static_string ("device-added"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitSeatClass, device_added),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DEVICE);

  /**
   * SitSeat::device-removed:
   * @seat: the object on which the signal is emitted
   * @device: the just removed `SitDevice`.
   *
   * Emitted when an input device is removed (e.g. unplugged).
   */
  signals [DEVICE_REMOVED] =
    g_signal_new (g_intern_static_string ("device-removed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitSeatClass, device_removed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DEVICE);

  /**
   * SitSeat::tool-added:
   * @seat: the object on which the signal is emitted
   * @tool: the new `SitDeviceTool` known to the seat
   *
   * Emitted whenever a new tool is made known to the seat.
   *
   * The tool may later be assigned to a device (i.e. on
   * proximity with a tablet). The device will emit the
   * [signal@Sit.Device::tool-changed] signal accordingly.
   *
   * A same tool may be used by several devices.
   */
  signals [TOOL_ADDED] =
    g_signal_new (g_intern_static_string ("tool-added"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DEVICE_TOOL);

  /**
   * SitSeat::tool-removed:
   * @seat: the object on which the signal is emitted
   * @tool: the just removed `SitDeviceTool`
   *
   * Emitted whenever a tool is no longer known to this @seat.
   */
  signals [TOOL_REMOVED] =
    g_signal_new (g_intern_static_string ("tool-removed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_DEVICE_TOOL);

  /**
   * SitSeat:display:
   *
   * `SitDisplay` of this seat.
   */
  props[PROP_DISPLAY] =
    g_param_spec_object ("display", NULL, NULL,
                         SIT_TYPE_DISPLAY,
                         G_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
sit_seat_init (SitSeat *seat)
{
}

/**
 * sit_seat_get_capabilities:
 * @seat: a `SitSeat`
 *
 * Returns the capabilities this `SitSeat` currently has.
 *
 * Returns: the seat capabilities
 */
SitSeatCapabilities
sit_seat_get_capabilities (SitSeat *seat)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), SIT_SEAT_CAPABILITY_NONE);

  seat_class = SIT_SEAT_GET_CLASS (seat);
  return seat_class->get_capabilities (seat);
}

/*
 * sit_seat_grab:
 * @seat: a `SitSeat`
 * @surface: the `SitSurface` which will own the grab
 * @capabilities: capabilities that will be grabbed
 * @owner_events: if %FALSE then all device events are reported with respect to
 *   @surface and are only reported if selected by @event_mask. If %TRUE then
 *   pointer events for this application are reported as normal, but pointer
 *   events outside this application are reported with respect to @surface and
 *   only if selected by @event_mask. In either mode, unreported events are
 *   discarded.
 * @cursor: (nullable): the cursor to display while the grab is active.
 *   If this is %NULL then the normal cursors are used for @surface and
 *   its descendants, and the cursor for @surface is used elsewhere.
 * @event: (nullable): the event that is triggering the grab, or %NULL if none
 *   is available.
 * @prepare_func: (nullable) (scope call): function to prepare the surface
 *   to be grabbed, it can be %NULL if @surface is visible before this call.
 * @prepare_func_data: (closure): user data to pass to @prepare_func
 *
 * Grabs the seat so that all events corresponding to the given @capabilities
 * are passed to this application.
 *
 * The grab remains in place until the seat is ungrabbed with
 * [method@Sit.Seat.ungrab], or the surface becomes hidden. This overrides
 * any previous grab on the seat by this client.
 *
 * As a rule of thumb, if a grab is desired over %SIT_SEAT_CAPABILITY_POINTER,
 * all other "pointing" capabilities (eg. %SIT_SEAT_CAPABILITY_TOUCH) should
 * be grabbed too, so the user is able to interact with all of those while
 * the grab holds, you should thus use %SIT_SEAT_CAPABILITY_ALL_POINTING most
 * commonly.
 *
 * Grabs are used for operations which need complete control over the
 * events corresponding to the given capabilities. For example in SIT this
 * is used for Drag and Drop operations, popup menus and such.
 *
 * Note that if the event mask of a `SitSurface` has selected both button press
 * and button release events, or touch begin and touch end, then a press event
 * will cause an automatic grab until the button is released, equivalent to a
 * grab on the surface with @owner_events set to %TRUE. This is done because
 * most applications expect to receive paired press and release events.
 *
 * If you set up anything at the time you take the grab that needs to be
 * cleaned up when the grab ends, you should handle the `SitEventGrabBroken`
 * events that are emitted when the grab ends unvoluntarily.
 *
 * Returns: %SIT_GRAB_SUCCESS if the grab was successful.
 */
SitGrabStatus
sit_seat_grab (SitSeat                *seat,
               SitSurface              *surface,
               SitSeatCapabilities     capabilities,
               gboolean                owner_events,
               SitCursor              *cursor,
               SitEvent               *event,
               SitSeatGrabPrepareFunc  prepare_func,
               gpointer                prepare_func_data)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), SIT_GRAB_FAILED);
  g_return_val_if_fail (SIT_IS_SURFACE (surface), SIT_GRAB_FAILED);
  g_return_val_if_fail (sit_surface_get_display (surface) == sit_seat_get_display (seat), SIT_GRAB_FAILED);

  capabilities &= SIT_SEAT_CAPABILITY_ALL;
  g_return_val_if_fail (capabilities != SIT_SEAT_CAPABILITY_NONE, SIT_GRAB_FAILED);

  seat_class = SIT_SEAT_GET_CLASS (seat);

  return seat_class->grab (seat, surface, capabilities, owner_events, cursor,
                           event, prepare_func, prepare_func_data);
}

/*
 * sit_seat_ungrab:
 * @seat: a `SitSeat`
 *
 * Releases a grab.
 *
 * See [method@Sit.Seat.grab] for more information.
 */
void
sit_seat_ungrab (SitSeat *seat)
{
  SitSeatClass *seat_class;

  g_return_if_fail (SIT_IS_SEAT (seat));

  seat_class = SIT_SEAT_GET_CLASS (seat);
  seat_class->ungrab (seat);
}

/**
 * sit_seat_get_devices:
 * @seat: a `SitSeat`
 * @capabilities: capabilities to get devices for
 *
 * Returns the devices that match the given capabilities.
 *
 * Returns: (transfer container) (element-type SitDevice): A list
 *   of `SitDevices`. The list must be freed with g_list_free(),
 *   the elements are owned by SIT and must not be freed.
 */
GList *
sit_seat_get_devices (SitSeat             *seat,
                      SitSeatCapabilities  capabilities)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), NULL);

  seat_class = SIT_SEAT_GET_CLASS (seat);
  return seat_class->get_devices (seat, capabilities);
}

/**
 * sit_seat_get_pointer:
 * @seat: a `SitSeat`
 *
 * Returns the device that routes pointer events.
 *
 * Returns: (transfer none) (nullable): a `SitDevice` with pointer
 *   capabilities. This object is owned by SIT and must not be freed.
 */
SitDevice *
sit_seat_get_pointer (SitSeat *seat)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), NULL);

  seat_class = SIT_SEAT_GET_CLASS (seat);
  return seat_class->get_logical_device (seat, SIT_SEAT_CAPABILITY_POINTER);
}

/**
 * sit_seat_get_keyboard:
 * @seat: a `SitSeat`
 *
 * Returns the device that routes keyboard events.
 *
 * Returns: (transfer none) (nullable): a `SitDevice` with keyboard
 *   capabilities. This object is owned by SIT and must not be freed.
 */
SitDevice *
sit_seat_get_keyboard (SitSeat *seat)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), NULL);

  seat_class = SIT_SEAT_GET_CLASS (seat);
  return seat_class->get_logical_device (seat, SIT_SEAT_CAPABILITY_KEYBOARD);
}

void
sit_seat_device_added (SitSeat   *seat,
                       SitDevice *device)
{
  sit_device_set_seat (device, seat);
  g_signal_emit (seat, signals[DEVICE_ADDED], 0, device);
}

void
sit_seat_device_removed (SitSeat   *seat,
                         SitDevice *device)
{
  sit_device_set_seat (device, NULL);
  g_signal_emit (seat, signals[DEVICE_REMOVED], 0, device);
}

/**
 * sit_seat_get_display:
 * @seat: a `SitSeat`
 *
 * Returns the `SitDisplay` this seat belongs to.
 *
 * Returns: (transfer none): a `SitDisplay`. This object
 *   is owned by SIT and must not be freed.
 */
SitDisplay *
sit_seat_get_display (SitSeat *seat)
{
  SitSeatPrivate *priv = sit_seat_get_instance_private (seat);

  g_return_val_if_fail (SIT_IS_SEAT (seat), NULL);

  return priv->display;
}

void
sit_seat_tool_added (SitSeat       *seat,
                     SitDeviceTool *tool)
{
  g_signal_emit (seat, signals[TOOL_ADDED], 0, tool);
}

void
sit_seat_tool_removed (SitSeat       *seat,
                       SitDeviceTool *tool)
{
  g_signal_emit (seat, signals[TOOL_REMOVED], 0, tool);
}

SitDeviceTool *
sit_seat_get_tool (SitSeat          *seat,
                   guint64           serial,
                   guint64           hw_id,
                   SitDeviceToolType type)
{
  SitDeviceTool *match = NULL;
  GList *tools, *l;

  tools = sit_seat_get_tools (seat);

  for (l = tools; l; l = l->next)
    {
      SitDeviceTool *tool = l->data;

      if (tool->serial == serial && tool->hw_id == hw_id && tool->type == type)
        {
          match = tool;
          break;
        }
    }

  g_list_free (tools);

  return match;
}

/**
 * sit_seat_get_tools:
 * @seat: a `SitSeat`
 *
 * Returns all `SitDeviceTools` that are known to the application.
 *
 * Returns: (transfer container) (element-type Sit.DeviceTool):
 *   A list of tools. Free with g_list_free().
 */
GList *
sit_seat_get_tools (SitSeat *seat)
{
  SitSeatClass *seat_class;

  g_return_val_if_fail (SIT_IS_SEAT (seat), NULL);

  seat_class = SIT_SEAT_GET_CLASS (seat);
  return seat_class->get_tools (seat);
}
