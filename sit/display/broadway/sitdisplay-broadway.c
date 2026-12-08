/* SIT - The GIMP Drawing Kit
 * sitdisplay-broadway.c
 * 
 * Copyright 2001 Sun Microsystems Inc.
 * Copyright (C) 2004 Nokia Corporation
 *
 * Erwann Chenede <erwann.chenede@sun.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitdisplay-broadway.h"

#include "sitcairocontext-broadway.h"
#include "sitdisplay.h"
#include "sitbroadwayeventsource.h"
#include "sitmonitor-broadway.h"
#include "sitseatdefaultprivate.h"
#include "sitdevice-broadway.h"
#include "sitdeviceprivate.h"
#include <sit/display/sittextureprivate.h>
#include "sitdisplayprivate.h"

#include <glib.h>
#include <glib/gprintf.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <sys/types.h>

static void   sit_broadway_display_dispose            (GObject            *object);
static void   sit_broadway_display_finalize           (GObject            *object);

#if 0
#define DEBUG_WEBSOCKETS 1
#endif

G_DEFINE_TYPE (SitBroadwayDisplay, sit_broadway_display, SIT_TYPE_DISPLAY)

static void
sit_broadway_display_init (SitBroadwayDisplay *display)
{
  sit_display_set_input_shapes (SIT_DISPLAY (display), FALSE);

  display->id_ht = g_hash_table_new (NULL, NULL);

  display->monitor = g_object_new (SIT_TYPE_BROADWAY_MONITOR,
                                   "display", display,
                                   NULL);
  sit_monitor_set_manufacturer (display->monitor, "browser");
  sit_monitor_set_model (display->monitor, "0");
  display->scale_factor = 1;
  sit_monitor_set_geometry (display->monitor, &(SitRectangle) { 0, 0, 1024, 768 });
  sit_monitor_set_physical_size (display->monitor, 1024 * 25.4 / 96, 768 * 25.4 / 96);
  sit_monitor_set_scale_factor (display->monitor, 1);
}

static void
sit_event_init (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display;

  broadway_display = SIT_BROADWAY_DISPLAY (display);
  broadway_display->event_source = _sit_broadway_event_source_new (display);
}

void
_sit_broadway_display_size_changed (SitDisplay                      *display,
                                    BroadwayInputScreenResizeNotify *msg)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);
  SitMonitor *monitor;
  SitRectangle current_size;
  GList *toplevels, *l;

  monitor = broadway_display->monitor;
  sit_monitor_get_geometry (monitor, &current_size);

  if (msg->width == current_size.width &&
      msg->height == current_size.height &&
      (msg->scale == broadway_display->scale_factor ||
       broadway_display->fixed_scale))
    return;

  if (!broadway_display->fixed_scale)
    broadway_display->scale_factor = msg->scale;

  sit_monitor_set_geometry (monitor, &(SitRectangle) { 0, 0, msg->width, msg->height });
  sit_monitor_set_scale_factor (monitor, msg->scale);
  sit_monitor_set_physical_size (monitor, msg->width * 25.4 / 96, msg->height * 25.4 / 96);

  toplevels =  broadway_display->toplevels;
  for (l = toplevels; l != NULL; l = l->next)
    {
      SitBroadwaySurface *toplevel = l->data;

      if (toplevel->maximized)
        sit_broadway_surface_move_resize (SIT_SURFACE (toplevel),
                                          0, 0,
                                          msg->width, msg->height);
    }
}

static SitDevice *
create_core_pointer (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DEVICE,
                       "name", "Core Pointer",
                       "source", SIT_SOURCE_MOUSE,
                       "has-cursor", TRUE,
                       "display", display,
                       NULL);
}

static SitDevice *
create_core_keyboard (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DEVICE,
                       "name", "Core Keyboard",
                       "source", SIT_SOURCE_KEYBOARD,
                       "has-cursor", FALSE,
                       "display", display,
                       NULL);
}

static SitDevice *
create_pointer (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DEVICE,
                       "name", "Pointer",
                       "source", SIT_SOURCE_MOUSE,
                       "has-cursor", TRUE,
                       "display", display,
                       NULL);
}

static SitDevice *
create_keyboard (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DEVICE,
                       "name", "Keyboard",
                       "source", SIT_SOURCE_KEYBOARD,
                       "has-cursor", FALSE,
                       "display", display,
                       NULL);
}

static SitDevice *
create_touchscreen (SitDisplay *display)
{
  return g_object_new (SIT_TYPE_BROADWAY_DEVICE,
                       "name", "Touchscreen",
                       "source", SIT_SOURCE_TOUCHSCREEN,
                       "has-cursor", FALSE,
                       "display", display,
                       NULL);
}

SitDisplay *
_sit_broadway_display_open (const char *display_name)
{
  SitDisplay *display;
  SitBroadwayDisplay *broadway_display;
  GError *error = NULL;
  SitSeat *seat;

  display = g_object_new (SIT_TYPE_BROADWAY_DISPLAY, NULL);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  broadway_display->core_pointer = create_core_pointer (display);
  broadway_display->core_keyboard = create_core_keyboard (display);
  broadway_display->pointer = create_pointer (display);
  broadway_display->keyboard = create_keyboard (display);
  broadway_display->touchscreen = create_touchscreen (display);

  _sit_device_set_associated_device (broadway_display->core_pointer, broadway_display->core_keyboard);
  _sit_device_set_associated_device (broadway_display->core_keyboard, broadway_display->core_pointer);
  _sit_device_set_associated_device (broadway_display->pointer, broadway_display->core_pointer);
  _sit_device_set_associated_device (broadway_display->keyboard, broadway_display->core_keyboard);
  _sit_device_set_associated_device (broadway_display->touchscreen, broadway_display->core_pointer);
  _sit_device_add_physical_device (broadway_display->core_pointer, broadway_display->touchscreen);

  seat = sit_seat_default_new_for_logical_pair (broadway_display->core_pointer,
                                                broadway_display->core_keyboard);

  sit_display_add_seat (display, seat);
  sit_seat_default_add_physical_device (SIT_SEAT_DEFAULT (seat), broadway_display->pointer);
  sit_seat_default_add_physical_device (SIT_SEAT_DEFAULT (seat), broadway_display->keyboard);
  sit_seat_default_add_physical_device (SIT_SEAT_DEFAULT (seat), broadway_display->touchscreen);
  g_object_unref (seat);

  sit_event_init (display);

  if (display_name == NULL)
    display_name = g_getenv ("BROADWAY_DISPLAY");

  broadway_display->server = _sit_broadway_server_new (display, display_name, &error);
  if (broadway_display->server == NULL)
    {
      SIT_DISPLAY_NOTE (MISC, "Unable to init Broadway server: %s", error->message);
      g_error_free (error);
      return NULL;
    }

  g_signal_emit_by_name (display, "opened");

  return display;
}

static const char *
sit_broadway_display_get_name (SitDisplay *display)
{
  g_return_val_if_fail (SIT_IS_DISPLAY (display), NULL);

  return (char *) "Broadway";
}

static void
sit_broadway_display_beep (SitDisplay *display)
{
  g_return_if_fail (SIT_IS_DISPLAY (display));
}

static void
sit_broadway_display_sync (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);

  g_return_if_fail (SIT_IS_BROADWAY_DISPLAY (display));

  _sit_broadway_server_sync (broadway_display->server);
}

static void
sit_broadway_display_flush (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);

  g_return_if_fail (SIT_IS_BROADWAY_DISPLAY (display));

  _sit_broadway_server_flush (broadway_display->server);
}

static void
sit_broadway_display_dispose (GObject *object)
{
  SitBroadwayDisplay *self = SIT_BROADWAY_DISPLAY (object);

  if (self->event_source)
    {
      g_source_destroy (self->event_source);
      g_source_unref (self->event_source);
      self->event_source = NULL;
    }
  if (self->monitors)
    {
      g_list_store_remove_all (self->monitors);
      g_clear_object (&self->monitors);
    }

  G_OBJECT_CLASS (sit_broadway_display_parent_class)->dispose (object);
}

static void
sit_broadway_display_finalize (GObject *object)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (object);

  /* Keymap */
  if (broadway_display->keymap)
    g_object_unref (broadway_display->keymap);

  _sit_broadway_cursor_display_finalize (SIT_DISPLAY(broadway_display));

  g_object_unref (broadway_display->monitor);

  G_OBJECT_CLASS (sit_broadway_display_parent_class)->finalize (object);
}

static void
sit_broadway_display_notify_startup_complete (SitDisplay  *display,
					      const char *startup_id)
{
}

static gulong
sit_broadway_display_get_next_serial (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display;
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  return _sit_broadway_server_get_next_serial (broadway_display->server);
}

void
sit_broadway_display_show_keyboard (SitBroadwayDisplay *display)
{
  g_return_if_fail (SIT_IS_BROADWAY_DISPLAY (display));

  _sit_broadway_server_set_show_keyboard (display->server, TRUE);
}

void
sit_broadway_display_hide_keyboard (SitBroadwayDisplay *display)
{
  g_return_if_fail (SIT_IS_BROADWAY_DISPLAY (display));

  _sit_broadway_server_set_show_keyboard (display->server, FALSE);
}

/**
 * sit_broadway_display_set_surface_scale:
 * @display: (type SitBroadwayDisplay): the display
 * @scale: The new scale value, as an integer >= 1
 *
 * Forces a specific window scale for all windows on this display,
 * instead of using the default or user configured scale. This
 * is can be used to disable scaling support by setting @scale to
 * 1, or to programmatically set the window scale.
 *
 * Once the scale is set by this call it will not change in
 * response to later user configuration changes.
 *
 * Since: 4.4
 * Deprecated: 4.18: The Broadway backend will be removed in SIT 5
 */
void
sit_broadway_display_set_surface_scale (SitDisplay *display,
                                        int         scale)
{
  SitBroadwayDisplay *self;

  g_return_if_fail (SIT_IS_BROADWAY_DISPLAY (display));
  g_return_if_fail (scale > 0);

  self = SIT_BROADWAY_DISPLAY (display);

  self->scale_factor = scale;
  self->fixed_scale = TRUE;
  sit_monitor_set_scale_factor (self->monitor, scale);
}

/**
 * sit_broadway_display_get_surface_scale:
 * @display: (type SitBroadwayDisplay): the display
 *
 * Gets the surface scale that was previously set by the client or
 * sit_broadway_display_set_surface_scale().
 *
 * Returns: the scale for surfaces
 *
 * Since: 4.4
 * Deprecated: 4.18: The Broadway backend will be removed in SIT 5
 */
int
sit_broadway_display_get_surface_scale (SitDisplay *display)
{
  SitBroadwayDisplay *self;

  g_return_val_if_fail (SIT_IS_BROADWAY_DISPLAY (display), 1);

  self = SIT_BROADWAY_DISPLAY (display);

  return self->scale_factor;
}

static GListModel *
sit_broadway_display_get_monitors (SitDisplay *display)
{
  SitBroadwayDisplay *self = SIT_BROADWAY_DISPLAY (display);

  if (self->monitors == NULL)
    {
      self->monitors = g_list_store_new (SIT_TYPE_MONITOR);
      g_list_store_append (self->monitors, self->monitor);
    }

  return G_LIST_MODEL (self->monitors);
}

static gboolean
sit_broadway_display_get_setting (SitDisplay *display,
                                  const char *name,
                                  GValue     *value)
{
  return FALSE;
}

typedef struct {
  int id;
  SitDisplay *display;
  GList *textures;
} BroadwayTextureData;

static void
broadway_texture_data_free (BroadwayTextureData *data)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (data->display);

  sit_broadway_server_release_texture (broadway_display->server, data->id);
  g_object_unref (data->display);
  g_free (data);
}

guint32
sit_broadway_display_ensure_texture (SitDisplay *display,
                                     SitTexture *texture)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);
  BroadwayTextureData *data;

  data = g_object_get_data (G_OBJECT (texture), "broadway-data");
  if (data == NULL)
    {
      guint32 id = sit_broadway_server_upload_texture (broadway_display->server, texture);

      data = g_new0 (BroadwayTextureData, 1);
      data->id = id;
      data->display = g_object_ref (display);
     g_object_set_data_full (G_OBJECT (texture), "broadway-data", data, (GDestroyNotify)broadway_texture_data_free);
    }

  return data->id;
}

static gboolean
flush_idle (gpointer data)
{
  SitDisplay *display = data;
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);

  broadway_display->idle_flush_id = 0;
  sit_display_flush (display);

  return FALSE;
}

void
sit_broadway_display_flush_in_idle (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display = SIT_BROADWAY_DISPLAY (display);

  if (broadway_display->idle_flush_id == 0)
    {
      broadway_display->idle_flush_id = g_idle_add (flush_idle, g_object_ref (display));
      sit_source_set_static_name_by_id (broadway_display->idle_flush_id, "[sit] flush_idle");
    }
}


static void
sit_broadway_display_class_init (SitBroadwayDisplayClass * class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitDisplayClass *display_class = SIT_DISPLAY_CLASS (class);

  object_class->dispose = sit_broadway_display_dispose;
  object_class->finalize = sit_broadway_display_finalize;

  display_class->toplevel_type = SIT_TYPE_BROADWAY_TOPLEVEL;
  display_class->popup_type = SIT_TYPE_BROADWAY_POPUP;
  display_class->cairo_context_type = SIT_TYPE_BROADWAY_CAIRO_CONTEXT;

  display_class->get_name = sit_broadway_display_get_name;
  display_class->beep = sit_broadway_display_beep;
  display_class->sync = sit_broadway_display_sync;
  display_class->flush = sit_broadway_display_flush;
  display_class->queue_events = _sit_broadway_display_queue_events;

  display_class->get_next_serial = sit_broadway_display_get_next_serial;
  display_class->notify_startup_complete = sit_broadway_display_notify_startup_complete;
  display_class->get_keymap = _sit_broadway_display_get_keymap;

  display_class->get_monitors = sit_broadway_display_get_monitors;
  display_class->get_setting = sit_broadway_display_get_setting;
}
