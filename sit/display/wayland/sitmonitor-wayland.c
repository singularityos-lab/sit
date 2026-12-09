/*
 * Copyright © 2016 Red Hat, Inc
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

#include <glib.h>
#include <gio/gio.h>
#include "sitdisplay-wayland.h"
#include "sitdihedralprivate.h"
#include "sitmonitor-wayland.h"

/* {{{ GObject implementation */

/**
 * SitWaylandMonitor:
 *
 * The Wayland implementation of `SitMonitor`.
 *
 * Beyond the [class@Sit.Monitor] API, the Wayland implementation
 * offers access to the Wayland `wl_output` object with
 * [method@SitWayland.WaylandMonitor.get_wl_output].
 */

G_DEFINE_TYPE (SitWaylandMonitor, sit_wayland_monitor, SIT_TYPE_MONITOR)

static void
sit_wayland_monitor_init (SitWaylandMonitor *monitor)
{
}

static void
sit_wayland_monitor_finalize (GObject *object)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *)object;

  g_clear_pointer (&monitor->xdg_output, zxdg_output_v1_destroy);

  if (wl_output_get_version (monitor->output) >= WL_OUTPUT_RELEASE_SINCE_VERSION)
    g_clear_pointer (&monitor->output, wl_output_release);
  else
    g_clear_pointer (&monitor->output, wl_output_destroy);

  G_OBJECT_CLASS (sit_wayland_monitor_parent_class)->finalize (object);
}

static void
sit_wayland_monitor_class_init (SitWaylandMonitorClass *class)
{
  G_OBJECT_CLASS (class)->finalize = sit_wayland_monitor_finalize;
}

/* }}} */
/* {{{ xdg_output listener */

static gboolean
display_has_xdg_output_support (SitWaylandDisplay *display_wayland)
{
  return (display_wayland->xdg_output_manager != NULL);
}

static gboolean
monitor_has_xdg_output (SitWaylandMonitor *monitor)
{
  return (monitor->xdg_output != NULL);
}

static void
xdg_output_handle_logical_position (void                  *data,
                                    struct zxdg_output_v1 *xdg_output,
                                    int32_t                x,
                                    int32_t                y)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *) data;

  SIT_DISPLAY_NOTE (MISC, "handle logical position xdg-output %d, position %d %d",
                   monitor->id, x, y);

  monitor->logical_geometry.x = x;
  monitor->logical_geometry.y = y;
}

static void
xdg_output_handle_logical_size (void                  *data,
                                struct zxdg_output_v1 *xdg_output,
                                int32_t                width,
                                int32_t                height)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *) data;

  SIT_DISPLAY_NOTE (MISC, "handle logical size xdg-output %d, size %d %d",
                   monitor->id, width, height);

  monitor->logical_geometry.width = width;
  monitor->logical_geometry.height = height;
}

static void
xdg_output_handle_done (void                  *data,
                        struct zxdg_output_v1 *xdg_output)
{
}

static void
xdg_output_handle_name (void                  *data,
                        struct zxdg_output_v1 *xdg_output,
                        const char            *name)
{
}

static void
xdg_output_handle_description (void                  *data,
                               struct zxdg_output_v1 *xdg_output,
                               const char            *description)
{
}

static const struct zxdg_output_v1_listener xdg_output_listener = {
    xdg_output_handle_logical_position,
    xdg_output_handle_logical_size,
    xdg_output_handle_done,
    xdg_output_handle_name,
    xdg_output_handle_description,
};

/* }}} */
/* {{{ wl_output listener */

static const char *
subpixel_to_string (int layout)
{
  int i;
  struct { int layout; const char *name; } layouts[] = {
    { WL_OUTPUT_SUBPIXEL_UNKNOWN, "unknown" },
    { WL_OUTPUT_SUBPIXEL_NONE, "none" },
    { WL_OUTPUT_SUBPIXEL_HORIZONTAL_RGB, "rgb" },
    { WL_OUTPUT_SUBPIXEL_HORIZONTAL_BGR, "bgr" },
    { WL_OUTPUT_SUBPIXEL_VERTICAL_RGB, "vrgb" },
    { WL_OUTPUT_SUBPIXEL_VERTICAL_BGR, "vbgr" },
    { 0xffffffff, NULL }
  };

  for (i = 0; layouts[i].name; i++)
    {
      if (layouts[i].layout == layout)
        return layouts[i].name;
    }
  return NULL;
}

static void
output_handle_geometry (void             *data,
                        struct wl_output *wl_output,
                        int               x,
                        int               y,
                        int               physical_width,
                        int               physical_height,
                        int               subpixel,
                        const char       *make,
                        const char       *model,
                        int32_t           transform)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *)data;

  SIT_DISPLAY_NOTE (MISC, "handle geometry output %d, position %d %d, phys. size %d x %d mm, subpixel layout %s, manufacturer %s, model %s, transform %s",
                   monitor->id, x, y,
                   physical_width, physical_height,
                   subpixel_to_string (subpixel),
                   make, model,
                   sit_dihedral_get_name ((SitDihedral) transform));

  monitor->output_geometry.x = x;
  monitor->output_geometry.y = y;

  switch (transform)
    {
    case WL_OUTPUT_TRANSFORM_90:
    case WL_OUTPUT_TRANSFORM_270:
    case WL_OUTPUT_TRANSFORM_FLIPPED_90:
    case WL_OUTPUT_TRANSFORM_FLIPPED_270:
      sit_monitor_set_physical_size (SIT_MONITOR (monitor),
                                     physical_height, physical_width);
      break;
    default:
      sit_monitor_set_physical_size (SIT_MONITOR (monitor),
                                     physical_width, physical_height);
    }

  sit_monitor_set_subpixel_layout (SIT_MONITOR (monitor), subpixel);
  sit_monitor_set_manufacturer (SIT_MONITOR (monitor), make);
  sit_monitor_set_model (SIT_MONITOR (monitor), model);
}

static void
apply_monitor_change (SitWaylandMonitor *monitor)
{
  double scale;

  SIT_DISPLAY_NOTE (MISC, "monitor %d changed position %d %d, size %d %d",
                   monitor->id,
                   monitor->output_geometry.x, monitor->output_geometry.y,
                   monitor->output_geometry.width, monitor->output_geometry.height);

  if (monitor_has_xdg_output (monitor))
    {
      scale = MAX (monitor->output_geometry.width / (double) monitor->logical_geometry.width,
                   monitor->output_geometry.height / (double) monitor->logical_geometry.height);
    }
  else
    {
      scale = sit_monitor_get_scale_factor (SIT_MONITOR (monitor));

      monitor->logical_geometry.x = monitor->output_geometry.x / scale;
      monitor->logical_geometry.y = monitor->output_geometry.y / scale;
      monitor->logical_geometry.width = monitor->output_geometry.width / scale;
      monitor->logical_geometry.height = monitor->output_geometry.height / scale;
    }

  sit_monitor_set_geometry (SIT_MONITOR (monitor), &monitor->logical_geometry);
  sit_monitor_set_scale (SIT_MONITOR (monitor), scale);
}

static void
output_handle_done (void             *data,
                    struct wl_output *wl_output)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *)data;

  SIT_DISPLAY_NOTE (MISC, "handle done output %d", monitor->id);

  apply_monitor_change (monitor);
}

static void
output_handle_scale (void             *data,
                     struct wl_output *wl_output,
                     int32_t           scale)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *)data;

  SIT_DISPLAY_NOTE (MISC, "handle scale output %d, scale %d", monitor->id, scale);

  sit_monitor_set_scale_factor (SIT_MONITOR (monitor), scale);
}

static void
output_handle_mode (void             *data,
                    struct wl_output *wl_output,
                    uint32_t          flags,
                    int               width,
                    int               height,
                    int               refresh)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *)data;

  SIT_DISPLAY_NOTE (MISC, "handle mode output %d, size %d %d, rate %d",
                   monitor->id, width, height, refresh);

  if ((flags & WL_OUTPUT_MODE_CURRENT) == 0)
    return;

  monitor->output_geometry.width = width;
  monitor->output_geometry.height = height;

  sit_monitor_set_refresh_rate (SIT_MONITOR (monitor), refresh);
}

static void
output_handle_name (void *data,
                    struct wl_output *wl_output,
                    const char *name)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *) data;

  SIT_DISPLAY_NOTE (MISC, "handle name output %d: %s", monitor->id, name);

  sit_monitor_set_connector (SIT_MONITOR (monitor), name);
}

static void
output_handle_description (void *data,
                           struct wl_output *wl_output,
                           const char *description)
{
  SitWaylandMonitor *monitor = (SitWaylandMonitor *) data;

  SIT_DISPLAY_NOTE (MISC, "handle description output %d: %s", monitor->id, description);

  sit_monitor_set_description (SIT_MONITOR (monitor), description);
}

static const struct wl_output_listener output_listener =
{
  output_handle_geometry,
  output_handle_mode,
  output_handle_done,
  output_handle_scale,
  output_handle_name,
  output_handle_description,
};

/* }}} */
/* {{{ Private API */

void
sit_wayland_display_init_xdg_output (SitWaylandDisplay *self)
{
  uint32_t i, n;

  SIT_DISPLAY_NOTE (MISC, "init xdg-output support, %d monitor(s) already present",
                   g_list_model_get_n_items (G_LIST_MODEL (self->monitors)));

  n = g_list_model_get_n_items (G_LIST_MODEL (self->monitors));
  for (i = 0; i < n; i++)
    {
      SitWaylandMonitor *monitor = g_list_model_get_item (G_LIST_MODEL (self->monitors), i);
      sit_wayland_monitor_get_xdg_output (monitor);
      g_object_unref (monitor);
    }
}

void
sit_wayland_monitor_get_xdg_output (SitWaylandMonitor *monitor)
{
  SitDisplay *display = SIT_MONITOR (monitor)->display;
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (display);

  SIT_DISPLAY_NOTE (MISC, "get xdg-output for monitor %d", monitor->id);

  monitor->xdg_output =
    zxdg_output_manager_v1_get_xdg_output (display_wayland->xdg_output_manager,
                                           monitor->output);

  zxdg_output_v1_add_listener (monitor->xdg_output,
                               &xdg_output_listener,
                               monitor);
}

void
sit_wayland_display_add_output (SitWaylandDisplay *display_wayland,
                                uint32_t           id,
                                struct wl_output  *output)
{
  SitWaylandMonitor *monitor;
  uint32_t version;

  version = wl_proxy_get_version ((struct wl_proxy *) output);

  monitor = g_object_new (SIT_TYPE_WAYLAND_MONITOR,
                          "display", SIT_DISPLAY (display_wayland),
                          NULL);

  monitor->id = id;
  monitor->output = output;

  wl_output_add_listener (output, &output_listener, monitor);

  SIT_DISPLAY_NOTE (MISC, "add output %u, version %u", id, version);

  if (display_has_xdg_output_support (display_wayland))
    sit_wayland_monitor_get_xdg_output (monitor);

  g_list_store_append (display_wayland->monitors, monitor);

  g_object_unref (monitor);
}

void
sit_wayland_display_remove_output (SitWaylandDisplay *self,
                                   uint32_t           id)
{
  uint32_t i, n;

  SIT_DISPLAY_NOTE (MISC, "remove output %u", id);

  n = g_list_model_get_n_items (G_LIST_MODEL (self->monitors));
  for (i = 0; i < n; i++)
    {
      SitWaylandMonitor *monitor = g_list_model_get_item (G_LIST_MODEL (self->monitors), i);

      if (monitor->id == id)
        {
          g_list_store_remove (self->monitors, i);
          sit_monitor_invalidate (SIT_MONITOR (monitor));
          g_object_unref (monitor);
          break;
        }

      g_object_unref (monitor);
    }
}

SitMonitor *
sit_wayland_display_get_monitor (SitWaylandDisplay *display,
                                 struct wl_output  *output)
{
  uint32_t i, n;

  n = g_list_model_get_n_items (G_LIST_MODEL (display->monitors));
  for (i = 0; i < n; i++)
    {
      SitWaylandMonitor *monitor = g_list_model_get_item (G_LIST_MODEL (display->monitors), i);

      g_object_unref (monitor);

      if (monitor->output == output)
        return (SitMonitor *) monitor;
    }

  return NULL;
}

/* }}} */
/* {{{ Public API */

/**
 * sit_wayland_monitor_get_wl_output: (skip)
 * @monitor: (type SitWaylandMonitor): a `SitMonitor`
 *
 * Returns the Wayland `wl_output` of a `SitMonitor`.
 *
 * Returns: (transfer none): a Wayland `wl_output`
 */
struct wl_output *
sit_wayland_monitor_get_wl_output (SitMonitor *monitor)
{
  g_return_val_if_fail (SIT_IS_WAYLAND_MONITOR (monitor), NULL);

  return SIT_WAYLAND_MONITOR (monitor)->output;
}

/* }}} */
/* vim:set foldmethod=marker: */
