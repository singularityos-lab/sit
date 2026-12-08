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

#include "sitdisplaydropprivate.h"
#include "sitdisplaydrop-wayland.h"

#include "sitcontentformats.h"
#include "sitdisplay-wayland.h"
#include <glib/gi18n-lib.h>
#include "sitseat-wayland.h"

#include "sitdeviceprivate.h"

#include <glib-unix.h>
#include <gio/gunixinputstream.h>
#include <gio/gunixoutputstream.h>
#include <string.h>

#define SIT_TYPE_WAYLAND_DROP              (sit_wayland_drop_get_type ())
#define SIT_WAYLAND_DROP(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_DROP, SitWaylandDrop))
#define SIT_WAYLAND_DROP_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WAYLAND_DROP, SitWaylandDropClass))
#define SIT_IS_WAYLAND_DROP(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_DROP))
#define SIT_IS_WAYLAND_DROP_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WAYLAND_DROP))
#define SIT_WAYLAND_DROP_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WAYLAND_DROP, SitWaylandDropClass))

typedef struct _SitWaylandDrop SitWaylandDrop;
typedef struct _SitWaylandDropClass SitWaylandDropClass;

struct _SitWaylandDrop
{
  SitDropOperation drop;

  struct wl_data_offer *offer;
  uint32_t source_actions;
  uint32_t action;
  uint32_t serial;
};

struct _SitWaylandDropClass
{
  SitDropOperationClass parent_class;
};

GType sit_wayland_drop_get_type (void);

G_DEFINE_TYPE (SitWaylandDrop, sit_wayland_drop, SIT_TYPE_DROP_OPERATION)

static void
sit_wayland_drop_finalize (GObject *object)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (object);

  g_clear_pointer (&wayland_drop->offer, wl_data_offer_destroy);

  G_OBJECT_CLASS (sit_wayland_drop_parent_class)->finalize (object);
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
sit_wayland_drop_drop_set_status (SitWaylandDrop *drop_wayland,
                                  gboolean        accepted)
{
  if (accepted)
    {
      const char *const *mimetypes;
      gsize i, n_mimetypes;
      
      /* This is a local drag, treat it like that */
      if (sit_drop_operation_get_drag (SIT_DROP_OPERATION (drop_wayland)))
        {
          wl_data_offer_accept (drop_wayland->offer, drop_wayland->serial, SIT_WAYLAND_LOCAL_DND_MIME_TYPE);
          return;
        }

      mimetypes = sit_content_formats_get_mime_types (sit_drop_operation_get_formats (SIT_DROP_OPERATION (drop_wayland)), &n_mimetypes);
      for (i = 0; i < n_mimetypes; i++)
        {
          if (mimetypes[i] != g_intern_static_string ("DELETE"))
            break;
        }

      if (i < n_mimetypes)
        {
          wl_data_offer_accept (drop_wayland->offer, drop_wayland->serial, mimetypes[i]);
          return;
        }
    }

  wl_data_offer_accept (drop_wayland->offer, drop_wayland->serial, NULL);
}

static void
sit_wayland_drop_commit_status (SitWaylandDrop *wayland_drop,
                                SitDragAction   actions,
                                SitDragAction   preferred)
{
  SitDisplay *display;

  display = sit_drop_operation_get_display (SIT_DROP_OPERATION (wayland_drop));

  if (wl_data_device_manager_get_version (SIT_WAYLAND_DISPLAY (display)->data_device_manager) >=
      WL_DATA_OFFER_SET_ACTIONS_SINCE_VERSION)
    {
      uint32_t dnd_actions;
      uint32_t preferred_action;

      dnd_actions = sit_to_wl_actions (actions);
      preferred_action = sit_to_wl_actions (preferred);

      wl_data_offer_set_actions (wayland_drop->offer, dnd_actions, preferred_action);
    }

  sit_wayland_drop_drop_set_status (wayland_drop, actions != 0);
}

static void
sit_wayland_drop_status (SitDropOperation       *drop,
                         SitDragAction  actions,
                         SitDragAction  preferred)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (drop);

  sit_wayland_drop_commit_status (wayland_drop, actions, preferred);
}

static void
sit_wayland_drop_finish (SitDropOperation       *drop,
                         SitDragAction  action)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (drop);
  SitDisplay *display = sit_drop_operation_get_display (drop);

  if (action)
    {
      sit_wayland_drop_commit_status (wayland_drop, action, action);

      if (wl_data_device_manager_get_version (SIT_WAYLAND_DISPLAY (display)->data_device_manager) >=
          WL_DATA_OFFER_FINISH_SINCE_VERSION)
        wl_data_offer_finish (wayland_drop->offer);
    }

  g_clear_pointer (&wayland_drop->offer, wl_data_offer_destroy);
}

static void
sit_wayland_drop_read_async (SitDropOperation             *drop,
                             SitContentFormats   *formats,
                             int                  io_priority,
                             GCancellable        *cancellable,
                             GAsyncReadyCallback  callback,
                             gpointer             user_data)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (drop);
  GInputStream *stream;
  const char *mime_type;
  int pipe_fd[2];
  GError *error = NULL;
  GTask *task;

  task = g_task_new (drop, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_wayland_drop_read_async);

  if (SIT_DISPLAY_NOTE_ENABLED_FOR (sit_drop_operation_get_display (drop), DND))
    {
      char *s = sit_content_formats_to_string (formats);
      sit_debug_message ("%p: read for %s", drop, s);
      g_free (s);
    }
  mime_type = sit_content_formats_match_mime_type (formats,
                                                   sit_drop_operation_get_formats (drop));
  if (mime_type == NULL)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                               _("No compatible transfer format found"));
      g_object_unref (task);
      return;
    }

  g_task_set_task_data (task, (gpointer) mime_type, NULL);

  if (!g_unix_open_pipe (pipe_fd, O_CLOEXEC, &error))
    {
      g_task_return_error (task, error);
      g_object_unref (task);
      return;
    }

  wl_data_offer_receive (wayland_drop->offer, mime_type, pipe_fd[1]);
  stream = g_unix_input_stream_new (pipe_fd[0], TRUE);
  close (pipe_fd[1]);
  g_task_return_pointer (task, stream, g_object_unref);
  g_object_unref (task);
}

static GInputStream *
sit_wayland_drop_read_finish (SitDropOperation       *drop,
                              GAsyncResult  *result,
                              const char   **out_mime_type,
                              GError       **error)
{
  GTask *task;

  g_return_val_if_fail (g_task_is_valid (result, G_OBJECT (drop)), NULL);
  task = G_TASK (result);
  g_return_val_if_fail (g_task_get_source_tag (task) == sit_wayland_drop_read_async, NULL);

  if (out_mime_type)
    *out_mime_type = g_task_get_task_data (task);

  return g_task_propagate_pointer (task, error);
}

static void
sit_wayland_drop_class_init (SitWaylandDropClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitDropOperationClass *drop_class = SIT_DROP_OPERATION_CLASS (klass);

  object_class->finalize = sit_wayland_drop_finalize;

  drop_class->status = sit_wayland_drop_status;
  drop_class->finish = sit_wayland_drop_finish;
  drop_class->read_async = sit_wayland_drop_read_async;
  drop_class->read_finish = sit_wayland_drop_read_finish;
}

static void
sit_wayland_drop_init (SitWaylandDrop *drop)
{
}

SitDropOperation *
sit_wayland_drop_new (SitDevice            *device,
                      SitDragOperation              *drag,
                      SitContentFormats    *formats,
                      SitSurface           *surface,
                      struct wl_data_offer *offer,
                      uint32_t              serial)

{
  SitWaylandDrop *drop;

  drop = g_object_new (SIT_TYPE_WAYLAND_DROP,
                       "device", device,
                       "drag", drag,
                       "formats", formats,
                       "surface", surface,
                       NULL);
  drop->offer = offer;
  drop->serial = serial;

  return SIT_DROP_OPERATION (drop);
}

static void
sit_wayland_drop_update_actions (SitWaylandDrop *drop)
{
  SitDragAction sit_actions = 0;
  uint32_t wl_actions;

  if (drop->action == 0 ||
      drop->action & WL_DATA_DEVICE_MANAGER_DND_ACTION_ASK)
    wl_actions = drop->source_actions;
  else
    wl_actions = drop->action;

  if (wl_actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY)
    sit_actions |= SIT_ACTION_COPY;
  if (wl_actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE)
    sit_actions |= SIT_ACTION_MOVE;

  sit_drop_operation_set_actions (SIT_DROP_OPERATION (drop), sit_actions);
}

void
sit_wayland_drop_set_source_actions (SitDropOperation *drop,
                                     uint32_t source_actions)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (drop);

  wayland_drop->source_actions = source_actions;

  sit_wayland_drop_update_actions (wayland_drop);
}

void
sit_wayland_drop_set_action (SitDropOperation *drop,
                             uint32_t action)
{
  SitWaylandDrop *wayland_drop = SIT_WAYLAND_DROP (drop);

  wayland_drop->action = action;

  sit_wayland_drop_update_actions (wayland_drop);
}

