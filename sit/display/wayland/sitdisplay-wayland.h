/*
 * sitdisplay-wayland.h
 *
 * Copyright 2001 Sun Microsystems Inc.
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

#pragma once

#include "config.h"

#include <stdint.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <sit/display/wayland/tablet-v2-client-protocol.h>
#include <sit/display/wayland/xdg-shell-client-protocol.h>
#include <sit/display/wayland/xdg-shell-unstable-v6-client-protocol.h>
#include <sit/display/wayland/xdg-foreign-unstable-v1-client-protocol.h>
#include <sit/display/wayland/keyboard-shortcuts-inhibit-unstable-v1-client-protocol.h>
#include <sit/display/wayland/server-decoration-client-protocol.h>
#include <sit/display/wayland/xdg-output-unstable-v1-client-protocol.h>
#include <sit/display/wayland/idle-inhibit-unstable-v1-client-protocol.h>
#include <sit/display/wayland/primary-selection-unstable-v1-client-protocol.h>
#include <sit/display/wayland/xdg-activation-v1-client-protocol.h>
#include <sit/display/wayland/fractional-scale-v1-client-protocol.h>
#include <sit/display/wayland/viewporter-client-protocol.h>
#include <sit/display/wayland/presentation-time-client-protocol.h>
#include <sit/display/wayland/single-pixel-buffer-v1-client-protocol.h>
#include <sit/display/wayland/xdg-dialog-v1-client-protocol.h>
#include <sit/display/wayland/xdg-system-bell-v1-client-protocol.h>
#include <sit/display/wayland/cursor-shape-v1-client-protocol.h>
#include <sit/display/wayland/xdg-toplevel-icon-v1-client-protocol.h>
#include <sit/display/wayland/xx-session-management-v1-client-protocol.h>
#include <sit/display/wayland/singularity-blur-unstable-v1-client-protocol.h>
#include <sit/display/wayland/wlr-layer-shell-unstable-v1-client-protocol.h>

#include <glib.h>
#include <sit/display/sitkeys.h>
#include <sit/display/sitsurface.h>
#include <sit/display.h>

#include "sitdisplaydisplayprivate.h"
#include "sitwaylanddevice.h"
#include "sitwaylanddisplay.h"
#include "sitdmabuf-wayland-private.h"

#include <epoxy/egl.h>

G_BEGIN_DECLS

typedef struct _SitWaylandColor SitWaylandColor;
typedef struct _SitWaylandSelection SitWaylandSelection;

typedef struct {
        gboolean     antialias;
        gboolean     hinting;
        int          dpi;
        const char *rgba;
        const char *hintstyle;
} GsdXftSettings;

typedef enum _SitWaylandShellVariant
{
  SIT_WAYLAND_SHELL_VARIANT_XDG_SHELL,
  SIT_WAYLAND_SHELL_VARIANT_ZXDG_SHELL_V6
} SitWaylandShellVariant;

struct _SitWaylandDisplay
{
  SitDisplay parent_instance;
  GList *toplevels;

  GsdXftSettings xft_settings;
  GDBusProxy *settings_portal;

  gboolean list_protocols;
  char **skip_protocols;


  /* Startup notification */
  char *startup_notification_id;

  uint32_t xdg_wm_base_id;
  int xdg_wm_base_version;
  uint32_t zxdg_shell_v6_id;
  SitWaylandShellVariant shell_variant;

  /* Wayland fields below */
  struct wl_display *wl_display;
  struct wl_registry *wl_registry;
  struct wl_compositor *compositor;
  struct wl_shm *shm;
  struct zwp_linux_dmabuf_v1 *linux_dmabuf;
  DmabufFormatsInfo *dmabuf_formats_info;
  struct xdg_wm_base *xdg_wm_base;
  struct zxdg_shell_v6 *zxdg_shell_v6;
  struct xdg_wm_dialog_v1 *xdg_wm_dialog;
  struct xdg_system_bell_v1 *system_bell;
  struct wl_data_device_manager *data_device_manager;
  struct wl_subcompositor *subcompositor;
  struct zwp_pointer_gestures_v1 *pointer_gestures;
  struct zwp_primary_selection_device_manager_v1 *primary_selection_manager;
  struct zwp_tablet_manager_v2 *tablet_manager;
  struct zxdg_exporter_v1 *xdg_exporter;
  struct zxdg_exporter_v2 *xdg_exporter_v2;
  struct zxdg_importer_v1 *xdg_importer;
  struct zxdg_importer_v2 *xdg_importer_v2;
  struct zwp_keyboard_shortcuts_inhibit_manager_v1 *keyboard_shortcuts_inhibit;
  struct org_kde_kwin_server_decoration_manager *server_decoration_manager;
  struct zxdg_output_manager_v1 *xdg_output_manager;
  struct zwp_idle_inhibit_manager_v1 *idle_inhibit_manager;
  struct xdg_activation_v1 *xdg_activation;
  struct wp_fractional_scale_manager_v1 *fractional_scale;
  struct wp_viewporter *viewporter;
  struct wp_presentation *presentation;
  struct wp_single_pixel_buffer_manager_v1 *single_pixel_buffer;
  struct wp_cursor_shape_manager_v1 *cursor_shape;
  struct xdg_toplevel_icon_manager_v1 *toplevel_icon;
  struct xx_session_manager_v1 *xx_session_manager;
  struct xx_session_v1 *xx_session;

  SitWaylandColor *color;

  GList *async_roundtrips;

  /* Keep track of the ID's of the known globals and their corresponding
   * names. This way we can check whether an interface is known, and
   * remove globals given its ID. This table is not expected to be very
   * large, meaning the lookup by interface name time is insignificant. */
  GHashTable *known_globals;
  GList *on_has_globals_closures;

  GList *event_queues;

  GList *current_popups;
  GList *current_grabbing_popups;

  int cursor_theme_size;

  GSource *event_source;
  GSource *poll_source;

  uint32_t server_decoration_mode;

  struct xkb_context *xkb_context;

  GListStore *monitors;

  char *session_id;

  gint64 last_bell_time_ms;

  gboolean initial_globals_done;

  struct zsingularity_blur_manager_v1 *background_effect_manager;
  uint32_t background_effect_manager_id;

  struct zwlr_layer_shell_v1 *layer_shell;
  uint32_t layer_shell_id;
};

struct _SitWaylandDisplayClass
{
  SitDisplayClass parent_class;
};

gboolean   sit_wayland_display_prefers_ssd    (SitDisplay            *display);

void       sit_wayland_display_system_bell    (SitDisplay            *display,
                                               SitSurface            *surface);

void       sit_wayland_display_dispatch_queue (SitDisplay            *display,
                                               struct wl_event_queue *event_queue);

SitDisplay *_sit_wayland_display_open (const char *display_name);

gboolean                sit_wayland_display_register_session    (SitDisplay *display,
                                                                 enum xx_session_manager_v1_reason reason,
                                                                 const char *name);

void                    sit_wayland_display_unregister_session  (SitDisplay *display);

const char *            sit_wayland_display_get_session_id      (SitDisplay *display);


G_END_DECLS

