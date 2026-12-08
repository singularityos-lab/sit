/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2017 Red Hat, Inc.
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

#include "sitclipboardprivate.h"
#include "sitclipboard-wayland.h"

#include "sitcontentformats.h"
#include <glib/gi18n-lib.h>
#include "sitdevice-wayland-private.h"
#include "sitdisplay-wayland.h"
#include "sitdisplayprivate.h"

#include <glib-unix.h>
#include <gio/gunixinputstream.h>
#include <gio/gunixoutputstream.h>

typedef struct _SitWaylandClipboardClass SitWaylandClipboardClass;

struct _SitWaylandClipboard
{
  SitClipboard parent;

  struct wl_data_offer *offer;
  SitContentFormats *offer_formats;

  struct wl_data_source *source;
};

struct _SitWaylandClipboardClass
{
  SitClipboardClass parent_class;
};

G_DEFINE_TYPE (SitWaylandClipboard, sit_wayland_clipboard, SIT_TYPE_CLIPBOARD)

static void
sit_wayland_clipboard_discard_offer (SitWaylandClipboard *cb)
{
  g_clear_pointer (&cb->offer_formats, sit_content_formats_unref);
  g_clear_pointer (&cb->offer, wl_data_offer_destroy);
}

static void
sit_wayland_clipboard_discard_source (SitWaylandClipboard *cb)
{
  g_clear_pointer (&cb->source, wl_data_source_destroy);
}

static void
sit_wayland_clipboard_finalize (GObject *object)
{
  SitWaylandClipboard *cb = SIT_WAYLAND_CLIPBOARD (object);

  sit_wayland_clipboard_discard_offer (cb);
  sit_wayland_clipboard_discard_source (cb);
  
  G_OBJECT_CLASS (sit_wayland_clipboard_parent_class)->finalize (object);
}

static void
sit_wayland_clipboard_data_source_target (void                  *data,
                                          struct wl_data_source *source,
                                          const char            *mime_type)
{
  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: Huh? data_source.target() events?", data);
}

static void
sit_wayland_clipboard_write_done (GObject      *clipboard,
                                  GAsyncResult *result,
                                  gpointer      user_data)
{
  GError *error = NULL;

  if (!sit_clipboard_write_finish (SIT_CLIPBOARD (clipboard), result, &error))
    {
      SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (clipboard)), CLIPBOARD,
                         "%p: failed to write stream: %s", clipboard, error->message);
      g_error_free (error);
    }
}

static void
sit_wayland_clipboard_data_source_send (void                  *data,
                                        struct wl_data_source *source,
                                        const char            *mime_type,
                                        int32_t                fd)
{
  SitWaylandClipboard *cb = SIT_WAYLAND_CLIPBOARD (data);
  GOutputStream *stream;

  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: data source send request for %s on fd %d",
                     source, mime_type, fd);

  mime_type = sit_intern_mime_type (mime_type);
  if (!mime_type)
    {
      close (fd);
      return;
    }

  stream = g_unix_output_stream_new (fd, TRUE);

  sit_clipboard_write_async (SIT_CLIPBOARD (cb),
                             mime_type,
                             stream,
                             G_PRIORITY_DEFAULT,
                             NULL,
                             sit_wayland_clipboard_write_done,
                             cb);
  g_object_unref (stream);
}

static void
sit_wayland_clipboard_data_source_cancelled (void                  *data,
                                             struct wl_data_source *source)
{
  SitWaylandClipboard *cb = SIT_WAYLAND_CLIPBOARD (data);

  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: data source cancelled", data);

  if (cb->source == source)
    {
      sit_wayland_clipboard_discard_source (cb);
      sit_wayland_clipboard_claim_remote (cb, NULL, sit_content_formats_new (NULL, 0));
    }
}

static void
sit_wayland_clipboard_data_source_dnd_drop_performed (void                  *data,
                                                      struct wl_data_source *source)
{
  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: Huh? data_source.dnd_drop_performed() events?", data);
}

static void
sit_wayland_clipboard_data_source_dnd_finished (void                  *data,
                                               struct wl_data_source *source)
{
  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: Huh? data_source.dnd_finished() events?", data);
}

static void
sit_wayland_clipboard_data_source_action (void                  *data,
                                          struct wl_data_source *source,
                                          uint32_t               action)
{
  SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (data)), CLIPBOARD,
                     "%p: Huh? data_source.action() events?", data);
}

static const struct wl_data_source_listener data_source_listener = {
  sit_wayland_clipboard_data_source_target,
  sit_wayland_clipboard_data_source_send,
  sit_wayland_clipboard_data_source_cancelled,
  sit_wayland_clipboard_data_source_dnd_drop_performed,
  sit_wayland_clipboard_data_source_dnd_finished,
  sit_wayland_clipboard_data_source_action,
};

static gboolean
sit_wayland_clipboard_claim (SitClipboard       *clipboard,
                             SitContentFormats  *formats,
                             gboolean            local,
                             SitContentProvider *content)
{
  SitWaylandClipboard *cb = SIT_WAYLAND_CLIPBOARD (clipboard);

  if (local)
    {
      SitWaylandDisplay *wayland_display = SIT_WAYLAND_DISPLAY (sit_clipboard_get_display (clipboard));
      SitDevice *device;
      const char * const *mime_types;
      gsize i, n_mime_types;

      sit_wayland_clipboard_discard_offer (cb);
      sit_wayland_clipboard_discard_source (cb);

      cb->source = wl_data_device_manager_create_data_source (wayland_display->data_device_manager);
      wl_data_source_add_listener (cb->source, &data_source_listener, cb);

      mime_types = sit_content_formats_get_mime_types (formats, &n_mime_types);
      for (i = 0; i < n_mime_types; i++)
        {
          wl_data_source_offer (cb->source, mime_types[i]);
        }

      device = sit_seat_get_pointer (sit_display_get_default_seat (SIT_DISPLAY (wayland_display)));
      sit_wayland_device_set_selection (device, cb->source);
    }

  return SIT_CLIPBOARD_CLASS (sit_wayland_clipboard_parent_class)->claim (clipboard, formats, local, content);
}

static void
sit_wayland_clipboard_read_async (SitClipboard        *clipboard,
                                  SitContentFormats   *formats,
                                  int                  io_priority,
                                  GCancellable        *cancellable,
                                  GAsyncReadyCallback  callback,
                                  gpointer             user_data)
{
  SitWaylandClipboard *cb = SIT_WAYLAND_CLIPBOARD (clipboard);
  GInputStream *stream;
  const char *mime_type;
  int pipe_fd[2];
  GError *error = NULL;
  GTask *task;

  task = g_task_new (clipboard, cancellable, callback, user_data);
  g_task_set_priority (task, io_priority);
  g_task_set_source_tag (task, sit_wayland_clipboard_read_async);

  if (SIT_DISPLAY_NOTE_ENABLED_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (cb)), CLIPBOARD))
    {
      char *s = sit_content_formats_to_string (formats);
      sit_debug_message ("%p: read for %s", cb, s);
      g_free (s);
    }
  mime_type = sit_content_formats_match_mime_type (formats, cb->offer_formats);
  if (mime_type == NULL)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                               _("No compatible transfer format found"));
      g_object_unref (task);
      return;
    }
  /* offer formats should be empty if we have no offer */
  g_assert (cb->offer);

  g_task_set_task_data (task, (gpointer) mime_type, NULL);

  if (!g_unix_open_pipe (pipe_fd, O_CLOEXEC, &error))
    {
      g_task_return_error (task, error);
      g_object_unref (task);
      return;
    }

  wl_data_offer_receive (cb->offer, mime_type, pipe_fd[1]);
  stream = g_unix_input_stream_new (pipe_fd[0], TRUE);
  close (pipe_fd[1]);
  g_task_return_pointer (task, stream, g_object_unref);
  g_object_unref (task);
}

static GInputStream *
sit_wayland_clipboard_read_finish (SitClipboard  *clipboard,
                                   GAsyncResult  *result,
                                   const char   **out_mime_type,
                                   GError       **error)
{
  GTask *task;

  g_return_val_if_fail (g_task_is_valid (result, G_OBJECT (clipboard)), NULL);
  task = G_TASK (result);
  g_return_val_if_fail (g_task_get_source_tag (task) == sit_wayland_clipboard_read_async, NULL);

  if (out_mime_type)
    *out_mime_type = g_task_get_task_data (task);

  return g_task_propagate_pointer (task, error);
}

static void
sit_wayland_clipboard_class_init (SitWaylandClipboardClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitClipboardClass *clipboard_class = SIT_CLIPBOARD_CLASS (class);

  object_class->finalize = sit_wayland_clipboard_finalize;

  clipboard_class->claim = sit_wayland_clipboard_claim;
  clipboard_class->read_async = sit_wayland_clipboard_read_async;
  clipboard_class->read_finish = sit_wayland_clipboard_read_finish;
}

static void
sit_wayland_clipboard_init (SitWaylandClipboard *cb)
{
}

SitClipboard *
sit_wayland_clipboard_new (SitDisplay *display)
{
  SitWaylandClipboard *cb;

  cb = g_object_new (SIT_TYPE_WAYLAND_CLIPBOARD,
                     "display", display,
                     NULL);

  return SIT_CLIPBOARD (cb);
}

void
sit_wayland_clipboard_claim_remote (SitWaylandClipboard  *cb,
                                    struct wl_data_offer *offer,
                                    SitContentFormats    *formats)
{
  g_return_if_fail (SIT_IS_WAYLAND_CLIPBOARD (cb));

  if (cb->source)
    {
      SIT_DISPLAY_NOTE_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (cb)), CLIPBOARD,
                         "%p: Ignoring clipboard offer for self", cb);
      sit_content_formats_unref (formats);
      return;
    }

  sit_wayland_clipboard_discard_offer (cb);

  if (SIT_DISPLAY_NOTE_ENABLED_FOR (sit_clipboard_get_display (SIT_CLIPBOARD (cb)), CLIPBOARD))
    {
      char *s = sit_content_formats_to_string (formats);
      sit_debug_message ("%p: remote clipboard claim for %s", cb, s);
      g_free (s);
    }
  cb->offer_formats = formats;
  cb->offer = offer;

  sit_clipboard_claim_remote (SIT_CLIPBOARD (cb),
                              cb->offer_formats);
}

