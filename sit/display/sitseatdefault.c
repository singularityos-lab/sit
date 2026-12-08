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

#include "sitseatdefaultprivate.h"
#include "sitdevicetoolprivate.h"

typedef struct _SitSeatDefaultPrivate SitSeatDefaultPrivate;

struct _SitSeatDefaultPrivate
{
  SitDevice *logical_pointer;
  SitDevice *logical_keyboard;
  GList *physical_pointers;
  GList *physical_keyboards;
  SitSeatCapabilities capabilities;

  GPtrArray *tools;
};

#define KEYBOARD_EVENTS (SIT_KEY_PRESS_MASK | SIT_KEY_RELEASE_MASK |    \
                         SIT_FOCUS_CHANGE_MASK)
#define TOUCH_EVENTS    (SIT_TOUCH_MASK)
#define POINTER_EVENTS  (SIT_POINTER_MOTION_MASK |                      \
                         SIT_BUTTON_PRESS_MASK |                        \
                         SIT_BUTTON_RELEASE_MASK |                      \
                         SIT_SCROLL_MASK | SIT_SMOOTH_SCROLL_MASK |     \
                         SIT_ENTER_NOTIFY_MASK |                        \
                         SIT_LEAVE_NOTIFY_MASK |                        \
                         SIT_PROXIMITY_IN_MASK |                        \
                         SIT_PROXIMITY_OUT_MASK |                       \
                         SIT_TOUCHPAD_GESTURE_MASK)

G_DEFINE_TYPE_WITH_PRIVATE (SitSeatDefault, sit_seat_default, SIT_TYPE_SEAT)

static void
sit_seat_default_dispose (GObject *object)
{
  SitSeatDefault *seat = SIT_SEAT_DEFAULT (object);
  SitSeatDefaultPrivate *priv = sit_seat_default_get_instance_private (seat);
  GList *l;

  if (priv->logical_pointer)
    {
      sit_seat_device_removed (SIT_SEAT (seat), priv->logical_pointer);
      g_clear_object (&priv->logical_pointer);
    }

  if (priv->logical_keyboard)
    {
      sit_seat_device_removed (SIT_SEAT (seat), priv->logical_keyboard);
      g_clear_object (&priv->logical_pointer);
    }

  for (l = priv->physical_pointers; l; l = l->next)
    {
      sit_seat_device_removed (SIT_SEAT (seat), l->data);
      g_object_unref (l->data);
    }

  for (l = priv->physical_keyboards; l; l = l->next)
    {
      sit_seat_device_removed (SIT_SEAT (seat), l->data);
      g_object_unref (l->data);
    }

  g_clear_pointer (&priv->tools, g_ptr_array_unref);

  g_list_free (priv->physical_pointers);
  g_list_free (priv->physical_keyboards);
  priv->physical_pointers = NULL;
  priv->physical_keyboards = NULL;

  G_OBJECT_CLASS (sit_seat_default_parent_class)->dispose (object);
}

static SitSeatCapabilities
sit_seat_default_get_capabilities (SitSeat *seat)
{
  SitSeatDefaultPrivate *priv;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));

  return priv->capabilities;
}

static SitGrabStatus
sit_seat_default_grab (SitSeat                *seat,
                       SitSurface              *surface,
                       SitSeatCapabilities     capabilities,
                       gboolean                owner_events,
                       SitCursor              *cursor,
                       SitEvent               *event,
                       SitSeatGrabPrepareFunc  prepare_func,
                       gpointer                prepare_func_data)
{
  SitSeatDefaultPrivate *priv;
  guint32 evtime = event ? sit_event_get_time (event) : SIT_CURRENT_TIME;
  SitGrabStatus status = SIT_GRAB_SUCCESS;
  gboolean was_visible;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));
  was_visible = sit_surface_get_mapped (surface);

  if (prepare_func)
    (prepare_func) (seat, surface, prepare_func_data);

  if (!sit_surface_get_mapped (surface))
    {
      g_critical ("Surface %p has not been mapped in SitSeatGrabPrepareFunc",
                  surface);
      return SIT_GRAB_NOT_VIEWABLE;
    }

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS;

  if (capabilities & SIT_SEAT_CAPABILITY_ALL_POINTING)
    {
      /* ALL_POINTING spans 3 capabilities; get the mask for the ones we have */
      SitEventMask pointer_evmask = 0;

      /* We let tablet styli take over the pointer cursor */
      if (capabilities & (SIT_SEAT_CAPABILITY_POINTER |
                          SIT_SEAT_CAPABILITY_TABLET_STYLUS))
        {
          pointer_evmask |= POINTER_EVENTS;
        }

      if (capabilities & SIT_SEAT_CAPABILITY_TOUCH)
        pointer_evmask |= TOUCH_EVENTS;

      status = sit_device_grab (priv->logical_pointer, surface,
                                owner_events,
                                pointer_evmask, cursor,
                                evtime);
    }

  if (status == SIT_GRAB_SUCCESS &&
      capabilities & SIT_SEAT_CAPABILITY_KEYBOARD)
    {
      status = sit_device_grab (priv->logical_keyboard, surface,
                                owner_events,
                                KEYBOARD_EVENTS, cursor,
                                evtime);

      if (status != SIT_GRAB_SUCCESS)
        {
          if (capabilities & ~SIT_SEAT_CAPABILITY_KEYBOARD)
            sit_device_ungrab (priv->logical_pointer, evtime);
        }
    }

  if (status != SIT_GRAB_SUCCESS && !was_visible)
    sit_surface_hide (surface);

  G_GNUC_END_IGNORE_DEPRECATIONS;

  return status;
}

static void
sit_seat_default_ungrab (SitSeat *seat)
{
  SitSeatDefaultPrivate *priv;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));

  G_GNUC_BEGIN_IGNORE_DEPRECATIONS;
  sit_device_ungrab (priv->logical_pointer, SIT_CURRENT_TIME);
  sit_device_ungrab (priv->logical_keyboard, SIT_CURRENT_TIME);
  G_GNUC_END_IGNORE_DEPRECATIONS;
}

static SitDevice *
sit_seat_default_get_logical_device (SitSeat             *seat,
                                     SitSeatCapabilities  capability)
{
  SitSeatDefaultPrivate *priv;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));

  /* There must be only one flag set */
  switch ((guint) capability)
    {
    case SIT_SEAT_CAPABILITY_POINTER:
    case SIT_SEAT_CAPABILITY_TOUCH:
      return priv->logical_pointer;
    case SIT_SEAT_CAPABILITY_KEYBOARD:
      return priv->logical_keyboard;
    default:
      g_warning ("Unhandled capability %x", capability);
      break;
    }

  return NULL;
}

static SitSeatCapabilities
device_get_capability (SitDevice *device)
{
  SitInputSource source;

  source = sit_device_get_source (device);

  switch (source)
    {
    case SIT_SOURCE_KEYBOARD:
      return SIT_SEAT_CAPABILITY_KEYBOARD;
    case SIT_SOURCE_TOUCHSCREEN:
      return SIT_SEAT_CAPABILITY_TOUCH;
    case SIT_SOURCE_PEN:
      return SIT_SEAT_CAPABILITY_TABLET_STYLUS;
    case SIT_SOURCE_TABLET_PAD:
      return SIT_SEAT_CAPABILITY_TABLET_PAD;
    case SIT_SOURCE_MOUSE:
    case SIT_SOURCE_TOUCHPAD:
    case SIT_SOURCE_TRACKPOINT:
    default:
      return SIT_SEAT_CAPABILITY_POINTER;
    }

  return SIT_SEAT_CAPABILITY_NONE;
}

static GList *
append_filtered (GList               *list,
                 GList               *devices,
                 SitSeatCapabilities  capabilities)
{
  GList *l;

  for (l = devices; l; l = l->next)
    {
      SitSeatCapabilities device_cap;

      device_cap = device_get_capability (l->data);

      if ((device_cap & capabilities) != 0)
        list = g_list_prepend (list, l->data);
    }

  return list;
}

static GList *
sit_seat_default_get_devices (SitSeat             *seat,
                              SitSeatCapabilities  capabilities)
{
  SitSeatDefaultPrivate *priv;
  GList *devices = NULL;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));

  if (capabilities & (SIT_SEAT_CAPABILITY_ALL_POINTING))
    devices = append_filtered (devices, priv->physical_pointers, capabilities);

  if (capabilities & (SIT_SEAT_CAPABILITY_KEYBOARD | SIT_SEAT_CAPABILITY_TABLET_PAD))
    devices = append_filtered (devices, priv->physical_keyboards, capabilities);

  return devices;
}

static GList *
sit_seat_default_get_tools (SitSeat *seat)
{
  SitSeatDefaultPrivate *priv;
  SitDeviceTool *tool;
  GList *tools = NULL;
  guint i;

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));

  if (!priv->tools)
    return NULL;

  for (i = 0; i < priv->tools->len; i++)
    {
      tool = g_ptr_array_index (priv->tools, i);
      tools = g_list_prepend (tools, tool);
    }

  return tools;
}

static void
sit_seat_default_class_init (SitSeatDefaultClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitSeatClass *seat_class = SIT_SEAT_CLASS (klass);

  object_class->dispose = sit_seat_default_dispose;

  seat_class->get_capabilities = sit_seat_default_get_capabilities;

  seat_class->grab = sit_seat_default_grab;
  seat_class->ungrab = sit_seat_default_ungrab;

  seat_class->get_logical_device = sit_seat_default_get_logical_device;
  seat_class->get_devices = sit_seat_default_get_devices;
  seat_class->get_tools = sit_seat_default_get_tools;
}

static void
sit_seat_default_init (SitSeatDefault *seat)
{
}

SitSeat *
sit_seat_default_new_for_logical_pair (SitDevice *pointer,
                                       SitDevice *keyboard)
{
  SitSeatDefaultPrivate *priv;
  SitDisplay *display;
  SitSeat *seat;

  display = sit_device_get_display (pointer);

  seat = g_object_new (SIT_TYPE_SEAT_DEFAULT,
                       "display", display,
                       NULL);

  priv = sit_seat_default_get_instance_private (SIT_SEAT_DEFAULT (seat));
  priv->logical_pointer = g_object_ref (pointer);
  priv->logical_keyboard = g_object_ref (keyboard);

  sit_seat_device_added (seat, priv->logical_pointer);
  sit_seat_device_added (seat, priv->logical_keyboard);

  return seat;
}

void
sit_seat_default_add_physical_device (SitSeatDefault *seat,
                                      SitDevice      *device)
{
  SitSeatDefaultPrivate *priv;
  SitSeatCapabilities capability;

  g_return_if_fail (SIT_IS_SEAT_DEFAULT (seat));
  g_return_if_fail (SIT_IS_DEVICE (device));

  priv = sit_seat_default_get_instance_private (seat);
  capability = device_get_capability (device);

  if (capability & SIT_SEAT_CAPABILITY_ALL_POINTING)
    priv->physical_pointers = g_list_prepend (priv->physical_pointers, g_object_ref (device));
  else if (capability & (SIT_SEAT_CAPABILITY_KEYBOARD | SIT_SEAT_CAPABILITY_TABLET_PAD))
    priv->physical_keyboards = g_list_prepend (priv->physical_keyboards, g_object_ref (device));
  else
    {
      g_critical ("Unhandled capability %x for device '%s'",
                  capability, sit_device_get_name (device));
      return;
    }

  priv->capabilities |= capability;

  sit_seat_device_added (SIT_SEAT (seat), device);
}

void
sit_seat_default_remove_physical_device (SitSeatDefault *seat,
                                         SitDevice      *device)
{
  SitSeatDefaultPrivate *priv;
  GList *l;

  g_return_if_fail (SIT_IS_SEAT_DEFAULT (seat));
  g_return_if_fail (SIT_IS_DEVICE (device));

  priv = sit_seat_default_get_instance_private (seat);

  if (g_list_find (priv->physical_pointers, device))
    {
      priv->physical_pointers = g_list_remove (priv->physical_pointers, device);

      priv->capabilities &= ~(SIT_SEAT_CAPABILITY_ALL_POINTING);
      for (l = priv->physical_pointers; l; l = l->next)
        priv->capabilities |= device_get_capability (SIT_DEVICE (l->data));

      sit_seat_device_removed (SIT_SEAT (seat), device);
      g_object_unref (device);
    }
  else if (g_list_find (priv->physical_keyboards, device))
    {
      priv->physical_keyboards = g_list_remove (priv->physical_keyboards, device);

      priv->capabilities &= ~(SIT_SEAT_CAPABILITY_KEYBOARD | SIT_SEAT_CAPABILITY_TABLET_PAD);
      for (l = priv->physical_keyboards; l; l = l->next)
        priv->capabilities |= device_get_capability (SIT_DEVICE (l->data));

      sit_seat_device_removed (SIT_SEAT (seat), device);
      g_object_unref (device);
    }
}

void
sit_seat_default_add_tool (SitSeatDefault *seat,
                           SitDeviceTool  *tool)
{
  SitSeatDefaultPrivate *priv;

  g_return_if_fail (SIT_IS_SEAT_DEFAULT (seat));
  g_return_if_fail (tool != NULL);

  priv = sit_seat_default_get_instance_private (seat);

  if (!priv->tools)
    priv->tools = g_ptr_array_new_with_free_func ((GDestroyNotify) g_object_unref);

  g_ptr_array_add (priv->tools, g_object_ref (tool));
  g_signal_emit_by_name (seat, "tool-added", tool);
}

void
sit_seat_default_remove_tool (SitSeatDefault *seat,
                              SitDeviceTool  *tool)
{
  SitSeatDefaultPrivate *priv;

  g_return_if_fail (SIT_IS_SEAT_DEFAULT (seat));
  g_return_if_fail (tool != NULL);

  priv = sit_seat_default_get_instance_private (seat);

  if (tool != sit_seat_get_tool (SIT_SEAT (seat), tool->serial, tool->hw_id, tool->type))
    return;

  g_signal_emit_by_name (seat, "tool-removed", tool);
  g_ptr_array_remove (priv->tools, tool);
}
