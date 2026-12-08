/*
 * sitdisplay.h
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitevents.h>
#include <sit/display/sitseat.h>
#include <sit/display/sitmonitor.h>

G_BEGIN_DECLS

#define SIT_TYPE_DISPLAY              (sit_display_get_type ())
#define SIT_DISPLAY(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_DISPLAY, SitDisplay))
#define SIT_IS_DISPLAY(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_DISPLAY))

SIT_AVAILABLE_IN_ALL
GType       sit_display_get_type (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitDisplay *sit_display_open                (const char *display_name);

SIT_AVAILABLE_IN_ALL
const char * sit_display_get_name         (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
gboolean    sit_display_device_is_grabbed  (SitDisplay  *display,
                                            SitDevice   *device);
SIT_AVAILABLE_IN_ALL
void        sit_display_beep               (SitDisplay  *display);
SIT_AVAILABLE_IN_ALL
void        sit_display_sync               (SitDisplay  *display);
SIT_AVAILABLE_IN_ALL
void        sit_display_flush              (SitDisplay  *display);

SIT_AVAILABLE_IN_ALL
void        sit_display_close                  (SitDisplay  *display);
SIT_AVAILABLE_IN_ALL
gboolean    sit_display_is_closed          (SitDisplay  *display);

SIT_AVAILABLE_IN_ALL
gboolean    sit_display_is_composited      (SitDisplay  *display);
SIT_AVAILABLE_IN_ALL
gboolean    sit_display_is_rgba            (SitDisplay  *display);
SIT_AVAILABLE_IN_4_14
gboolean    sit_display_supports_shadow_width (SitDisplay *display);
SIT_AVAILABLE_IN_ALL
gboolean    sit_display_supports_input_shapes (SitDisplay    *display);

SIT_AVAILABLE_IN_4_4
gboolean    sit_display_prepare_gl         (SitDisplay  *self,
                                            GError     **error);
SIT_AVAILABLE_IN_4_6
SitGLContext *sit_display_create_gl_context(SitDisplay  *self,
                                            GError     **error);

SIT_AVAILABLE_IN_ALL
SitDisplay *sit_display_get_default (void);

SIT_AVAILABLE_IN_ALL
SitClipboard *          sit_display_get_clipboard               (SitDisplay     *display);
SIT_AVAILABLE_IN_ALL
SitClipboard *          sit_display_get_primary_clipboard       (SitDisplay     *display);

SIT_DEPRECATED_IN_4_10_FOR(sit_toplevel_set_startup_id)
void     sit_display_notify_startup_complete   (SitDisplay    *display,
                                                const char    *startup_id);
SIT_DEPRECATED_IN_4_10
const char * sit_display_get_startup_notification_id (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
SitAppLaunchContext *sit_display_get_app_launch_context (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
SitSeat * sit_display_get_default_seat (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
GList   * sit_display_list_seats       (SitDisplay *display);

SIT_AVAILABLE_IN_ALL
GListModel * sit_display_get_monitors          (SitDisplay *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
SitMonitor * sit_display_get_monitor_at_surface (SitDisplay *display,
                                                SitSurface  *surface);

SIT_DEPRECATED_IN_4_10
void      sit_display_put_event  (SitDisplay     *display,
                                  SitEvent       *event);

SIT_AVAILABLE_IN_ALL
gboolean       sit_display_map_keyval  (SitDisplay    *display,
                                        guint          keyval,
                                        SitKeymapKey **keys,
                                        int           *n_keys);

SIT_AVAILABLE_IN_ALL
gboolean       sit_display_map_keycode (SitDisplay    *display,
                                        guint          keycode,
                                        SitKeymapKey **keys,
                                        guint        **keyvals,
                                        int           *n_entries);

SIT_AVAILABLE_IN_ALL
gboolean       sit_display_translate_key (SitDisplay      *display,
                                          guint            keycode,
                                          SitModifierType  state,
                                          int              group,
                                          guint           *keyval,
                                          int             *effective_group,
                                          int             *level,
                                          SitModifierType *consumed);

SIT_AVAILABLE_IN_ALL
gboolean     sit_display_get_setting (SitDisplay *display,
                                      const char *name,
                                      GValue     *value);

SIT_AVAILABLE_IN_4_14
SitDmabufFormats *
             sit_display_get_dmabuf_formats (SitDisplay *display);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDisplay, g_object_unref)

G_END_DECLS

