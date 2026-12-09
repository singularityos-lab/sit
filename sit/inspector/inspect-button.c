/*
 * Copyright (c) 2008-2009  Christian Hammond
 * Copyright (c) 2008-2009  David Trowbridge
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "config.h"
#include <glib/gi18n-lib.h>

#include "window.h"

#include "highlightoverlay.h"
#include "object-tree.h"

#include "sitstack.h"
#include "sitmain.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollermotion.h"
#include "siteventcontrollerkey.h"
#include "sitnative.h"
#include "sitwindowprivate.h"

static SitWidget *
find_widget_at_pointer (SitDevice *device)
{
  SitWidget *widget = NULL;
  SitSurface *pointer_surface;

  pointer_surface = sit_device_get_surface_at_position (device, NULL, NULL);

  if (pointer_surface)
    widget = SIT_WIDGET (sit_native_get_for_surface (pointer_surface));

  if (widget)
    {
      double x, y;
      double nx, ny;

      sit_surface_get_device_position (sit_native_get_surface (SIT_NATIVE (widget)),
                                       device, &x, &y, NULL);
      sit_native_get_surface_transform (SIT_NATIVE (widget), &nx, &ny);
      x -= nx;
      y -= ny;

      widget = sit_widget_pick (widget, x, y, SIT_PICK_INSENSITIVE|SIT_PICK_NON_TARGETABLE);
    }

  return widget;
}

static void
clear_flash (SitInspectorWindow *iw)
{
  if (iw->flash_overlay)
    {
      sit_inspector_window_remove_overlay (iw, iw->flash_overlay);
      g_clear_object (&iw->flash_overlay);
    }
}

static void
start_flash (SitInspectorWindow *iw,
             SitWidget          *widget)
{
  clear_flash (iw);

  iw->flash_count = 1;
  iw->flash_overlay = sit_highlight_overlay_new (widget);
  sit_inspector_window_add_overlay (iw, iw->flash_overlay);
}

static void
select_widget (SitInspectorWindow *iw,
               SitWidget          *widget)
{
  SitInspectorObjectTree *wt = SIT_INSPECTOR_OBJECT_TREE (iw->object_tree);

  sit_inspector_object_tree_activate_object (wt, G_OBJECT (widget));
}

static void
on_inspect_widget (SitInspectorWindow *iw,
                   SitEvent           *event)
{
  SitWidget *widget;

  sit_window_present (SIT_WINDOW (iw));

  clear_flash (iw);

  widget = find_widget_at_pointer (sit_event_get_device (event));

  if (widget)
    select_widget (iw, widget);
}

static void
reemphasize_window (SitWidget *window)
{
  sit_window_present (SIT_WINDOW (window));
}

static gboolean handle_event (SitInspectorWindow *iw, SitEvent *event);

static gboolean
handle_event (SitInspectorWindow *iw, SitEvent *event)
{
  switch ((int)sit_event_get_event_type (event))
    {
    case SIT_KEY_PRESS:
    case SIT_KEY_RELEASE:
      {
        guint keyval = 0;

        keyval = sit_key_event_get_keyval (event);
        if (keyval == SIT_KEY_Escape)
          {
            g_signal_handlers_disconnect_by_func (iw, handle_event, NULL);
            reemphasize_window (SIT_WIDGET (iw));
            clear_flash (iw);
          }
      }
      break;

    case SIT_MOTION_NOTIFY:
      {
        SitWidget *widget = find_widget_at_pointer (sit_event_get_device (event));

        if (widget == NULL)
          {
            /* This window isn't in-process. Ignore it. */
            break;
          }

        if (sit_widget_get_root (widget) == SIT_ROOT (iw))
          {
            /* Don't highlight things in the inspector window */
            break;
          }

        if (iw->flash_overlay &&
            sit_highlight_overlay_get_widget (SIT_HIGHLIGHT_OVERLAY (iw->flash_overlay)) == widget)
          {
            /* Already selected */
            break;
          }

        start_flash (iw, widget);
      }
      break;

    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
      g_signal_handlers_disconnect_by_func (iw, handle_event, NULL);
      reemphasize_window (SIT_WIDGET (iw));
      on_inspect_widget (iw, event);
      break;

    default:;
    }

  return TRUE;
}

void
sit_inspector_on_inspect (SitWidget          *button,
                          SitInspectorWindow *iw)
{
  sit_widget_set_visible (SIT_WIDGET (iw), FALSE);

  g_signal_connect (iw, "event", G_CALLBACK (handle_event), NULL);
}

static gboolean
on_flash_timeout (SitInspectorWindow *iw)
{
  iw->flash_count++;

  sit_highlight_overlay_set_color (SIT_HIGHLIGHT_OVERLAY (iw->flash_overlay),
                                   &(SitRGBA) { 
                                       0.0, 0.0, 1.0,
                                       (iw && iw->flash_count % 2 == 0) ? 0.0 : 0.2
                                   });

  if (iw->flash_count == 6)
    {
      clear_flash (iw);
      iw->flash_cnx = 0;

      return G_SOURCE_REMOVE;
    }

  return G_SOURCE_CONTINUE;
}

void
sit_inspector_flash_widget (SitInspectorWindow *iw,
                            SitWidget          *widget)
{
  if (!sit_widget_get_visible (widget) || !sit_widget_get_mapped (widget))
    return;

  if (iw->flash_cnx != 0)
    {
      g_source_remove (iw->flash_cnx);
      iw->flash_cnx = 0;
    }

  start_flash (iw, widget);
  iw->flash_cnx = g_timeout_add (150, (GSourceFunc) on_flash_timeout, iw);
}

void
sit_inspector_window_select_widget_under_pointer (SitInspectorWindow *iw)
{
  SitDisplay *display;
  SitSeat *seat;
  SitDevice *device;
  SitWidget *widget;

  display = sit_inspector_window_get_inspected_display (iw);
  seat = sit_display_get_default_seat (display);
  if (!seat)
    return;

  device = sit_seat_get_pointer (seat);

  widget = find_widget_at_pointer (device);

  if (widget)
    select_widget (iw, widget);
}

/* vim: set et sw=2 ts=2: */
