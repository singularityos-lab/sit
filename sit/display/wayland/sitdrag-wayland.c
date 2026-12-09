/*
 * Copyright © 2010 Intel Corporation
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

#include "sitdragprivate.h"

#include "sitcontentformats.h"
#include "sitdisplay-wayland.h"
#include "sitdisplaydrop-wayland.h"
#include <glib/gi18n-lib.h>
#include "sitseat-wayland.h"
#include "sitdragsurface-wayland.h"
#include "sitsurface-wayland-private.h"
#include "sitdevice-wayland-private.h"

#include "sitdeviceprivate.h"

#include <glib-unix.h>
#include <gio/gunixinputstream.h>
#include <gio/gunixoutputstream.h>
#include <string.h>

#define WL_DATA_DEVICE_MANAGER_SET_DRAG_CURSOR_SINCE_VERSION 4

#define SIT_TYPE_WAYLAND_DRAG              (sit_wayland_drag_get_type ())
#define SIT_WAYLAND_DRAG(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_DRAG, SitWaylandDrag))
#define SIT_WAYLAND_DRAG_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WAYLAND_DRAG, SitWaylandDragClass))
#define SIT_IS_WAYLAND_DRAG(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_DRAG))
#define SIT_IS_WAYLAND_DRAG_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WAYLAND_DRAG))
#define SIT_WAYLAND_DRAG_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WAYLAND_DRAG, SitWaylandDragClass))

static void sit_wayland_drag_set_cursor (SitDragOperation   *drag,
                                         SitCursor *cursor);

typedef struct _SitWaylandDrag SitWaylandDrag;
typedef struct _SitWaylandDragClass SitWaylandDragClass;

struct _SitWaylandDrag
{
  SitDragOperation drag;
  SitSurface *dnd_surface;
  struct wl_data_source *data_source;
  struct wl_data_offer *offer;
  uint32_t serial;
  int hot_x;
  int hot_y;
};

struct _SitWaylandDragClass
{
  SitDragOperationClass parent_class;
};

static GList *drags;

GType sit_wayland_drag_get_type (void);

G_DEFINE_TYPE (SitWaylandDrag, sit_wayland_drag, SIT_TYPE_DRAG_OPERATION)

static void
sit_wayland_drag_finalize (GObject *object)
{
  SitWaylandDrag *wayland_drag = SIT_WAYLAND_DRAG (object);
  SitDragOperation *drag = SIT_DRAG_OPERATION (object);
  SitSurface *dnd_surface;

  drags = g_list_remove (drags, drag);

  sit_wayland_drag_set_cursor (drag, NULL);

  g_clear_pointer (&wayland_drag->data_source, wl_data_source_destroy);
  g_clear_pointer (&wayland_drag->offer, wl_data_offer_destroy);

  dnd_surface = wayland_drag->dnd_surface;

  G_OBJECT_CLASS (sit_wayland_drag_parent_class)->finalize (object);

  if (dnd_surface)
    sit_surface_destroy (dnd_surface);
}

static inline uint32_t
sit_to_wl_actions (SitDragAction action)
{
  uint32_t dnd_actions = 0;

  if (action & (SIT_ACTION_COPY | SIT_ACTION_LINK))
    dnd_actions |= WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY;
  if (action & SIT_ACTION_MOVE)
    dnd_actions |= WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE;
  if (action & SIT_ACTION_ASK)
    dnd_actions |= WL_DATA_DEVICE_MANAGER_DND_ACTION_ASK;

  return dnd_actions;
}

static void
sit_wayland_drag_init (SitWaylandDrag *drag_wayland)
{
  SitDragOperation *drag;

  drag = SIT_DRAG_OPERATION (drag_wayland);
  drags = g_list_prepend (drags, drag);
}

static SitSurface *
sit_wayland_drag_get_drag_surface (SitDragOperation *drag)
{
  return SIT_WAYLAND_DRAG (drag)->dnd_surface;
}

static void
sit_wayland_drag_set_hotspot (SitDragOperation *drag,
                              int      hot_x,
                              int      hot_y)
{
  SitWaylandDrag *drag_wayland = SIT_WAYLAND_DRAG (drag);
  int prev_hot_x = drag_wayland->hot_x;
  int prev_hot_y = drag_wayland->hot_y;
  const SitRectangle damage_rect = { .width = 1, .height = 1 };

  drag_wayland->hot_x = hot_x;
  drag_wayland->hot_y = hot_y;

  if (prev_hot_x == hot_x && prev_hot_y == hot_y)
    return;

  _sit_wayland_surface_offset_next_wl_buffer (drag_wayland->dnd_surface,
                                             prev_hot_x - hot_x, prev_hot_y - hot_y);
  sit_surface_invalidate_rect (drag_wayland->dnd_surface, &damage_rect);
}

static void
sit_wayland_drag_set_cursor (SitDragOperation   *drag,
                             SitCursor *cursor)
{
  SitDisplay *display = sit_drag_operation_get_display (drag);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  SitDevice *device = sit_drag_operation_get_device (drag);

  if (wl_data_device_manager_get_version (display_wayland->data_device_manager) >= WL_DATA_DEVICE_MANAGER_SET_DRAG_CURSOR_SINCE_VERSION)
    return;

  if (device != NULL)
    sit_wayland_seat_set_global_cursor (sit_device_get_seat (device), cursor);
}

static void
sit_wayland_drag_update_cursor (SitDragOperation *drag)
{
  SitDragAction action;
  SitCursor *cursor;

  action = sit_drag_operation_get_selected_action (drag);
  cursor = sit_drag_operation_get_cursor (drag, action);
  sit_wayland_drag_set_cursor (drag, cursor);
}

static void
sit_wayland_drag_drop_performed (SitDragOperation  *drag,
                                 uint32_t  time_)
{
  sit_wayland_drag_set_cursor (drag, NULL);
}

static void
sit_wayland_drag_cancel (SitDragOperation             *drag,
                         SitDragCancelReason  reason)
{
  sit_wayland_drag_set_cursor (drag, NULL);
  sit_drag_operation_drop_done (drag, FALSE);
}

static void
sit_wayland_drag_drop_done (SitDragOperation  *drag,
                            gboolean  success)
{
  SitWaylandDrag *drag_wayland = SIT_WAYLAND_DRAG (drag);
  SitDevice *device = sit_drag_operation_get_device (drag);

  sit_wayland_seat_set_drag (sit_device_get_seat (device), NULL);

  if (success)
    {
      if (drag_wayland->dnd_surface)
        sit_surface_hide (drag_wayland->dnd_surface);
    }
}

static void
sit_wayland_drag_class_init (SitWaylandDragClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitDragOperationClass *drag_class = SIT_DRAG_OPERATION_CLASS (klass);

  object_class->finalize = sit_wayland_drag_finalize;

  drag_class->get_drag_surface = sit_wayland_drag_get_drag_surface;
  drag_class->set_hotspot = sit_wayland_drag_set_hotspot;
  drag_class->drop_done = sit_wayland_drag_drop_done;
  drag_class->update_cursor = sit_wayland_drag_update_cursor;
  drag_class->drop_performed = sit_wayland_drag_drop_performed;
  drag_class->cancel = sit_wayland_drag_cancel;
}

static inline SitDragAction
_wl_to_sit_actions (uint32_t dnd_actions)
{
  SitDragAction actions = 0;

  if (dnd_actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY)
    actions |= SIT_ACTION_COPY;
  if (dnd_actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE)
    actions |= SIT_ACTION_MOVE;
  if (dnd_actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_ASK)
    actions |= SIT_ACTION_ASK;

  return actions;
}

static void
data_source_target (void                  *data,
                    struct wl_data_source *source,
                    const char            *mime_type)
{
  SIT_DISPLAY_NOTE (EVENTS, "data source target, source = %p, mime_type = %s",
                     source, mime_type);
}

static void
sit_wayland_drag_write_done (GObject      *drag,
                             GAsyncResult *result,
                             gpointer      user_data)
{
  GError *error = NULL;

  if (!sit_drag_operation_write_finish (SIT_DRAG_OPERATION (drag), result, &error))
    {
      SIT_DISPLAY_NOTE_FOR (sit_drag_operation_get_display (SIT_DRAG_OPERATION (drag)), DND,
                         "%p: failed to write stream: %s", drag, error->message);

      g_error_free (error);
    }
}

static void
data_source_send (void                  *data,
                  struct wl_data_source *source,
                  const char            *mime_type,
                  int32_t                fd)
{
  SitDragOperation *drag = data;
  GOutputStream *stream;

  SIT_DISPLAY_NOTE_FOR (sit_drag_operation_get_display (drag), DND,
                     "%p: data source send request for %s on fd %d\n",
                     source, mime_type, fd);

  mime_type = sit_intern_mime_type (mime_type);
  if (!mime_type)
    {
      close (fd);
      return;
    }

  stream = g_unix_output_stream_new (fd, TRUE);

  sit_drag_operation_write_async (drag,
                        mime_type,
                        stream,
                        G_PRIORITY_DEFAULT,
                        NULL,
                        sit_wayland_drag_write_done,
                        drag);
  g_object_unref (stream);
}

static void
data_source_cancelled (void                  *data,
                       struct wl_data_source *source)
{
  SitDragOperation *drag = data;

  SIT_DISPLAY_NOTE_FOR (sit_drag_operation_get_display (drag), EVENTS,
                     "data source cancelled, source = %p", source);

  sit_drag_operation_cancel (drag, SIT_DRAG_CANCEL_ERROR);
}

static void
data_source_dnd_drop_performed (void                  *data,
                                struct wl_data_source *source)
{
  SitDragOperation *drag = data;

  g_signal_emit_by_name (drag, "drop-performed");
}

static void
data_source_dnd_finished (void                  *data,
                          struct wl_data_source *source)
{
  SitDragOperation *drag = data;

  g_object_ref (drag);
  g_signal_emit_by_name (drag, "dnd-finished");
  sit_drag_operation_drop_done (drag, TRUE);
  g_object_unref (drag);
}

static void
data_source_action (void                  *data,
                    struct wl_data_source *source,
                    uint32_t               action)
{
  SitDragOperation *drag = data;

  SIT_DISPLAY_NOTE_FOR (sit_drag_operation_get_display (drag), EVENTS,
                     "data source action, source = %p action=%x",
                     source, action);

  sit_drag_operation_set_selected_action (drag, _wl_to_sit_actions (action));
}

static const struct wl_data_source_listener data_source_listener = {
  data_source_target,
  data_source_send,
  data_source_cancelled,
  data_source_dnd_drop_performed,
  data_source_dnd_finished,
  data_source_action,
};

static void
sit_wayland_drag_create_data_source (SitDragOperation *drag)
{
  SitWaylandDrag *drag_wayland = SIT_WAYLAND_DRAG (drag);
  SitDisplay *display = sit_drag_operation_get_display (drag);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);
  const char *const *mimetypes;
  SitContentFormats *formats;
  gsize i, n_mimetypes;

  drag_wayland->data_source = wl_data_device_manager_create_data_source (display_wayland->data_device_manager);
  wl_data_source_add_listener (drag_wayland->data_source,
                               &data_source_listener,
                               drag);

  formats = sit_content_formats_ref (sit_drag_operation_get_formats (drag));
  formats = sit_content_formats_union_serialize_mime_types (formats);

  mimetypes = sit_content_formats_get_mime_types (formats, &n_mimetypes);

  if (SIT_DISPLAY_NOTE_ENABLED_FOR (sit_drag_operation_get_display (drag), EVENTS))
    {
      char *s = g_strjoinv (" ", (char **)mimetypes);
      sit_debug_message ("create data source, mime types=%s", s);
      g_free (s);
    }

  wl_data_source_offer (drag_wayland->data_source, SIT_WAYLAND_LOCAL_DND_MIME_TYPE);
  for (i = 0; i < n_mimetypes; i++)
    wl_data_source_offer (drag_wayland->data_source, mimetypes[i]);

  sit_content_formats_unref (formats);
}

SitDragOperation *
_sit_wayland_surface_drag_begin (SitSurface         *surface,
                                 SitDevice          *device,
                                 SitContentProvider *content,
                                 SitDragAction       actions,
                                 double              dx,
                                 double              dy)
{
  SitWaylandDrag *drag_wayland;
  SitDragOperation *drag;
  SitSeat *seat;
  SitDisplay *display;

  display = sit_device_get_display (device);
  seat = sit_device_get_seat (device);

  drag_wayland = g_object_new (SIT_TYPE_WAYLAND_DRAG,
                               "surface", surface,
                               "device", device,
                               "content", content,
                               "actions", actions,
                               NULL);

  drag = SIT_DRAG_OPERATION (drag_wayland);

  drag_wayland->dnd_surface = g_object_new (SIT_TYPE_WAYLAND_DRAG_SURFACE,
                                            "display", display,
                                            NULL);

  sit_wayland_drag_create_data_source (drag);

  if (wl_data_device_manager_get_version (SIT_WAYLAND_DISPLAY (display)->data_device_manager) >= WL_DATA_SOURCE_SET_ACTIONS_SINCE_VERSION)
    wl_data_source_set_actions (drag_wayland->data_source, sit_to_wl_actions (actions));

  sit_wayland_seat_set_drag (seat, drag);

  wl_data_device_start_drag (sit_wayland_device_get_data_device (device),
                             drag_wayland->data_source,
                             sit_wayland_surface_get_wl_surface (surface),
                             sit_wayland_surface_get_wl_surface (drag_wayland->dnd_surface),
                             _sit_wayland_seat_get_implicit_grab_serial (seat, device, NULL));

  sit_drag_operation_update_cursor (drag);

  sit_seat_ungrab (seat);

  return drag;
}
