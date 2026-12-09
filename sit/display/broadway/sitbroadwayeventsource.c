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

#include "sitbroadwayeventsource.h"

#include "siteventsprivate.h"
#include "sitframeclockprivate.h"
#include "sitsurfaceprivate.h"

#include <stdlib.h>

static gboolean sit_event_source_prepare  (GSource     *source,
                                           int         *timeout);
static gboolean sit_event_source_check    (GSource     *source);
static gboolean sit_event_source_dispatch (GSource     *source,
                                           GSourceFunc  callback,
                                           gpointer     user_data);
static void     sit_event_source_finalize (GSource     *source);

#define HAS_FOCUS(toplevel)                                     \
  ((toplevel)->has_focus || (toplevel)->has_pointer_focus)

struct _SitEventSource
{
  GSource source;

  SitDisplay *display;
  GPollFD event_poll_fd;
};

static GSourceFuncs event_funcs = {
  sit_event_source_prepare,
  sit_event_source_check,
  sit_event_source_dispatch,
  sit_event_source_finalize
};

static GList *event_sources = NULL;

static gboolean
sit_event_source_prepare (GSource *source,
                          int     *timeout)
{
  SitDisplay *display = ((SitEventSource*) source)->display;
  gboolean retval;

  *timeout = -1;

  retval = (_sit_event_queue_find_first (display) != NULL);

  return retval;
}

static gboolean
sit_event_source_check (GSource *source)
{
  SitEventSource *event_source = (SitEventSource*) source;
  gboolean retval;

  if (event_source->display->event_pause_count > 0 ||
      event_source->event_poll_fd.revents & G_IO_IN)
    retval = (_sit_event_queue_find_first (event_source->display) != NULL);
  else
    retval = FALSE;

  return retval;
}

static void
handle_focus_change (SitEvent *event)
{
  SitEvent *focus_event;
  gboolean focus_in = (sit_event_get_event_type (event) == SIT_ENTER_NOTIFY);

  if (sit_crossing_event_get_detail (event) == SIT_NOTIFY_INFERIOR)
    return;

  if (!sit_crossing_event_get_focus (event) )
    return;

  focus_event = sit_focus_event_new (sit_event_get_surface (event),
				     sit_event_get_device (event),
				     focus_in);
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_display_put_event (sit_event_get_display (event), focus_event);
G_GNUC_END_IGNORE_DEPRECATIONS
  sit_event_unref (focus_event);
}

void
_sit_broadway_events_got_input (SitDisplay *display,
                                BroadwayInputMsg *message)
{
  SitBroadwayDisplay *display_broadway;
  SitSurface *surface;
  SitEvent *event = NULL;
  GList *node;

  display_broadway = SIT_BROADWAY_DISPLAY (display);

  switch (message->base.type) {
  case BROADWAY_EVENT_ENTER:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->pointer.event_surface_id));
    if (surface)
      {
        event = sit_crossing_event_new (SIT_ENTER_NOTIFY,
                                        surface,
                                        display_broadway->core_pointer,
                                        message->base.time,
                                        message->pointer.state,
                                        message->pointer.win_x,
                                        message->pointer.win_y,
                                        message->crossing.mode,
                                        SIT_NOTIFY_ANCESTOR);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);

	handle_focus_change (event);
      }
    break;
  case BROADWAY_EVENT_LEAVE:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->pointer.event_surface_id));
    if (surface)
      {
        event = sit_crossing_event_new (SIT_LEAVE_NOTIFY,
                                        surface,
                                        display_broadway->core_pointer,
                                        message->base.time,
                                        message->pointer.state,
                                        message->pointer.win_x,
                                        message->pointer.win_y,
                                        message->crossing.mode,
                                        SIT_NOTIFY_ANCESTOR);

	handle_focus_change (event);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }
    break;
  case BROADWAY_EVENT_POINTER_MOVE:
    if (_sit_broadway_moveresize_handle_event (display, message))
      break;

    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->pointer.event_surface_id));
    if (surface)
      {
        event = sit_motion_event_new (surface,
                                      display_broadway->core_pointer,
                                      NULL,
                                      message->base.time,
                                      message->pointer.state,
                                      message->pointer.win_x,
                                      message->pointer.win_y,
                                      NULL);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }

    break;
  case BROADWAY_EVENT_BUTTON_PRESS:
  case BROADWAY_EVENT_BUTTON_RELEASE:
    if (message->base.type != BROADWAY_EVENT_BUTTON_PRESS &&
        _sit_broadway_moveresize_handle_event (display, message))
      break;

    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->pointer.event_surface_id));
    if (surface)
      {
        event = sit_button_event_new (message->base.type == BROADWAY_EVENT_BUTTON_PRESS
                                        ? SIT_BUTTON_PRESS
                                        : SIT_BUTTON_RELEASE,
                                      surface,
                                      display_broadway->core_pointer,
                                      NULL,
                                      message->base.time,
                                      message->pointer.state,
                                      message->button.button,
                                      message->pointer.win_x,
                                      message->pointer.win_y,
                                      NULL);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }

    break;
  case BROADWAY_EVENT_SCROLL:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->pointer.event_surface_id));
    if (surface)
      {
        event = sit_scroll_event_new_discrete (surface,
                                               display_broadway->core_pointer,
                                               NULL,
                                               message->base.time,
                                               message->pointer.state,
                                               message->scroll.dir == 0
                                                 ? SIT_SCROLL_UP
                                                 : SIT_SCROLL_DOWN,
                                               SIT_SCROLL_RELATIVE_DIRECTION_UNKNOWN);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }

    break;
  case BROADWAY_EVENT_TOUCH:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->touch.event_surface_id));
    if (surface)
      {
        SitEventType event_type = 0;
        SitModifierType state;

        switch (message->touch.touch_type) {
        case 0:
          event_type = SIT_TOUCH_BEGIN;
          break;
        case 1:
          event_type = SIT_TOUCH_UPDATE;
          break;
        case 2:
          event_type = SIT_TOUCH_END;
          break;
        default:
          g_printerr ("_sit_broadway_events_got_input - Unknown touch type %d\n", message->touch.touch_type);
        }

        if (event_type != SIT_TOUCH_BEGIN &&
            message->touch.is_emulated && _sit_broadway_moveresize_handle_event (display, message))
          break;

        state = message->touch.state;
        if (event_type == SIT_TOUCH_BEGIN || event_type == SIT_TOUCH_UPDATE)
          state |= SIT_BUTTON1_MASK;

        event = sit_touch_event_new (event_type,
                                     GUINT_TO_POINTER (message->touch.sequence_id),
                                     surface,
                                     display_broadway->core_pointer,
                                     message->base.time,
                                     state,
                                     message->touch.win_x,
                                     message->touch.win_y,
                                     NULL,
                                     message->touch.is_emulated);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }

    break;
  case BROADWAY_EVENT_KEY_PRESS:
  case BROADWAY_EVENT_KEY_RELEASE:
    surface = g_hash_table_lookup (display_broadway->id_ht,
                                  GINT_TO_POINTER (message->key.surface_id));
    if (surface)
      {
        SitTranslatedKey translated;
        translated.keyval = message->key.key;
        translated.consumed = 0;
        translated.layout = 0;
        translated.level = 0;
        event = sit_key_event_new (message->base.type == BROADWAY_EVENT_KEY_PRESS
                                     ? SIT_KEY_PRESS
                                     : SIT_KEY_RELEASE,
                                   surface,
                                   display_broadway->core_keyboard,
                                   message->base.time,
                                   message->key.key,
                                   message->key.state,
                                   FALSE,
                                   &translated,
                                   &translated,
                                   NULL);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }

    break;
  case BROADWAY_EVENT_GRAB_NOTIFY:
  case BROADWAY_EVENT_UNGRAB_NOTIFY:
    _sit_display_device_grab_update (display,
                                     display_broadway->core_pointer,
                                     message->base.serial);
    break;

  case BROADWAY_EVENT_CONFIGURE_NOTIFY:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->configure_notify.id));
    if (surface)
      {
        sit_surface_request_layout (surface);

        if (surface->resize_count >= 1)
          {
            surface->resize_count -= 1;

            if (surface->resize_count == 0)
              _sit_broadway_moveresize_configure_done (display, surface);
          }
      }
    break;

  case BROADWAY_EVENT_ROUNDTRIP_NOTIFY:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->roundtrip_notify.id));
    if (surface)
      _sit_broadway_roundtrip_notify (surface, message->roundtrip_notify.tag, message->roundtrip_notify.local);
    break;

  case BROADWAY_EVENT_SCREEN_SIZE_CHANGED:
    _sit_broadway_display_size_changed (display, &message->screen_resize_notify);
    break;

  case BROADWAY_EVENT_FOCUS:
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->focus.old_id));
    if (surface)
      {
        event = sit_focus_event_new (surface,
                                     display_broadway->core_keyboard,
                                     FALSE);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }
    surface = g_hash_table_lookup (display_broadway->id_ht, GINT_TO_POINTER (message->focus.new_id));
    if (surface)
      {
        event = sit_focus_event_new (surface,
                                     display_broadway->core_keyboard,
                                     TRUE);

        node = _sit_event_queue_append (display, event);
        _sit_windowing_got_event (display, node, event, message->base.serial);
      }
    break;

  default:
    g_printerr ("_sit_broadway_events_got_input - Unknown input command %c\n", message->base.type);
    break;
  }
}

void
_sit_broadway_display_queue_events (SitDisplay *display)
{
}

static gboolean
sit_event_source_dispatch (GSource     *source,
                           GSourceFunc  callback,
                           gpointer     user_data)
{
  SitDisplay *display = ((SitEventSource*) source)->display;
  SitEvent *event;

  event = sit_display_get_event (display);

  if (event)
    {
      _sit_event_emit (event);

      sit_event_unref (event);
    }

  return TRUE;
}

static void
sit_event_source_finalize (GSource *source)
{
  SitEventSource *event_source = (SitEventSource *)source;

  event_sources = g_list_remove (event_sources, event_source);
}

GSource *
_sit_broadway_event_source_new (SitDisplay *display)
{
  GSource *source;
  SitEventSource *event_source;
  char *name;

  source = g_source_new (&event_funcs, sizeof (SitEventSource));
  name = g_strdup_printf ("SIT Broadway Event source (%s)",
                          sit_display_get_name (display));
  g_source_set_name (source, name);
  g_free (name);
  event_source = (SitEventSource *) source;
  event_source->display = display;

  g_source_set_priority (source, SIT_PRIORITY_EVENTS);
  g_source_set_can_recurse (source, TRUE);
  g_source_attach (source, NULL);

  event_sources = g_list_prepend (event_sources, source);

  return source;
}
