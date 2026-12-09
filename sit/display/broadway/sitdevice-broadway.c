/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2009 Carlos Garnacho <carlosg@gnome.org>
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
#include <stdlib.h>

#include "sitdevice-broadway.h"

#include "sitsurfaceprivate.h"
#include "sitdisplayprivate-broadway.h"

static void sit_broadway_device_set_surface_cursor (SitDevice *device,
                                                    SitSurface *surface,
                                                    SitCursor *cursor);
static SitGrabStatus sit_broadway_device_grab   (SitDevice     *device,
                                                 SitSurface     *surface,
                                                 gboolean       owner_events,
                                                 SitEventMask   event_mask,
                                                 SitSurface     *confine_to,
                                                 SitCursor     *cursor,
                                                 guint32        time_);
static void          sit_broadway_device_ungrab (SitDevice     *device,
                                                 guint32        time_);
static SitSurface * sit_broadway_device_surface_at_position (SitDevice       *device,
                                                             double          *win_x,
                                                             double          *win_y,
                                                             SitModifierType *mask);


G_DEFINE_TYPE (SitBroadwayDevice, sit_broadway_device, SIT_TYPE_DEVICE)

static void
sit_broadway_device_class_init (SitBroadwayDeviceClass *klass)
{
  SitDeviceClass *device_class = SIT_DEVICE_CLASS (klass);

  device_class->set_surface_cursor = sit_broadway_device_set_surface_cursor;
  device_class->grab = sit_broadway_device_grab;
  device_class->ungrab = sit_broadway_device_ungrab;
  device_class->surface_at_position = sit_broadway_device_surface_at_position;
}

static void
sit_broadway_device_init (SitBroadwayDevice *device_core)
{
  SitDevice *device;

  device = SIT_DEVICE (device_core);

  _sit_device_add_axis (device, SIT_AXIS_X, 0, 0, 1);
  _sit_device_add_axis (device, SIT_AXIS_Y, 0, 0, 1);
}

static void
sit_broadway_device_set_surface_cursor (SitDevice *device,
                                        SitSurface *surface,
                                        SitCursor *cursor)
{
}

void
sit_broadway_device_query_state (SitDevice         *device,
                                 SitSurface        *surface,
                                 double            *win_x,
                                 double            *win_y,
                                 SitModifierType   *mask)
{
  SitDisplay *display;
  SitBroadwayDisplay *broadway_display;
  gint32 device_root_x, device_root_y;
  guint32 mouse_toplevel_id;
  guint32 mask32;
  int origin_x, origin_y;

  if (sit_device_get_source (device) != SIT_SOURCE_MOUSE)
    return;

  display = sit_device_get_display (device);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  _sit_broadway_server_query_mouse (broadway_display->server,
                                    &mouse_toplevel_id,
                                    &device_root_x,
                                    &device_root_y,
                                    &mask32);

  sit_surface_get_origin (surface, &origin_x, &origin_y);

  if (win_x)
    *win_x = device_root_x - origin_x;
  if (win_y)
    *win_y = device_root_y - origin_y;
  if (mask)
    *mask = mask32;
}

void
_sit_broadway_surface_grab_check_unmap (SitSurface *surface,
                                        gulong     serial)
{
  SitDisplay *display = sit_surface_get_display (surface);
  SitSeat *seat;
  GList *devices, *d;

  seat = sit_display_get_default_seat (display);

  devices = sit_seat_get_devices (seat, SIT_SEAT_CAPABILITY_ALL);
  devices = g_list_prepend (devices, sit_seat_get_keyboard (seat));
  devices = g_list_prepend (devices, sit_seat_get_pointer (seat));

  /* End all grabs on the newly hidden surface */
  for (d = devices; d; d = d->next)
    _sit_display_end_device_grab (display, d->data, serial, surface, TRUE);

  g_list_free (devices);
}


void
_sit_broadway_surface_grab_check_destroy (SitSurface *surface)
{
  SitDisplay *display = sit_surface_get_display (surface);
  SitSeat *seat;
  SitDisplayDeviceGrabInfo *grab;
  GList *devices, *d;

  seat = sit_display_get_default_seat (display);

  devices = NULL;
  devices = g_list_prepend (devices, sit_seat_get_keyboard (seat));
  devices = g_list_prepend (devices, sit_seat_get_pointer (seat));

  for (d = devices; d; d = d->next)
    {
      /* Make sure there is no lasting grab in this native surface */
      grab = _sit_display_get_last_device_grab (display, d->data);

      if (grab && grab->surface == surface)
        {
          grab->serial_end = grab->serial_start;
          grab->implicit_ungrab = TRUE;
        }

    }

  g_list_free (devices);
}


static SitGrabStatus
sit_broadway_device_grab (SitDevice    *device,
                          SitSurface    *surface,
                          gboolean      owner_events,
                          SitEventMask  event_mask,
                          SitSurface    *confine_to,
                          SitCursor    *cursor,
                          guint32       time_)
{
  SitDisplay *display;
  SitBroadwayDisplay *broadway_display;

  display = sit_device_get_display (device);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  if (sit_device_get_source (device) == SIT_SOURCE_KEYBOARD)
    {
      /* Device is a keyboard */
      return SIT_GRAB_SUCCESS;
    }
  else
    {
      /* Device is a pointer */
      return _sit_broadway_server_grab_pointer (broadway_display->server,
                                                SIT_BROADWAY_SURFACE (surface)->id,
                                                owner_events,
                                                event_mask,
                                                time_);
    }
}

#define TIME_IS_LATER(time1, time2)                        \
  ( (( time1 > time2 ) && ( time1 - time2 < ((guint32)-1)/2 )) ||  \
    (( time1 < time2 ) && ( time2 - time1 > ((guint32)-1)/2 ))     \
  )

static void
sit_broadway_device_ungrab (SitDevice *device,
                            guint32    time_)
{
  SitDisplay *display;
  SitBroadwayDisplay *broadway_display;
  SitDisplayDeviceGrabInfo *grab;
  guint32 serial;

  display = sit_device_get_display (device);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  if (sit_device_get_source (device) == SIT_SOURCE_KEYBOARD)
    {
      /* Device is a keyboard */
    }
  else
    {
      /* Device is a pointer */
      serial = _sit_broadway_server_ungrab_pointer (broadway_display->server, time_);

      if (serial != 0)
        {
          grab = _sit_display_get_last_device_grab (display, device);
          if (grab &&
              (time_ == SIT_CURRENT_TIME ||
               grab->time == SIT_CURRENT_TIME ||
               !TIME_IS_LATER (grab->time, time_)))
            grab->serial_end = serial;
        }
    }
}

static SitSurface *
sit_broadway_device_surface_at_position (SitDevice       *device,
                                         double          *win_x,
                                         double          *win_y,
                                         SitModifierType *mask)
{
  SitDisplay *display;
  SitBroadwayDisplay *broadway_display;
  gint32 device_root_x, device_root_y;
  guint32 mouse_toplevel_id;
  guint32 mask32;

  if (sit_device_get_source (device) != SIT_SOURCE_MOUSE)
    return NULL;

  display = sit_device_get_display (device);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  _sit_broadway_server_query_mouse (broadway_display->server,
                                    &mouse_toplevel_id,
                                    &device_root_x,
                                    &device_root_y,
                                    &mask32);

  if (win_x)
    *win_x = device_root_x;
  if (win_y)
    *win_y = device_root_y;
  if (mask)
    *mask = mask32;

  return g_hash_table_lookup (broadway_display->id_ht,
                              GUINT_TO_POINTER (mouse_toplevel_id));
}

