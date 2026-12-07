/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#include <glib-object.h>
#include <gdk/gdk.h>
#include <gdk/gdkprivate.h>
#include <gdk/gdkdebugprivate.h>

#include "sitcsstypesprivate.h"
#include "sitenumsprivate.h"
#include "sittexthandleprivate.h"
#include "sitplacessidebarprivate.h"
#include "siteventcontrollerprivate.h"
#include "sitwindowgroup.h"
#include "sitdebug.h"

G_BEGIN_DECLS

#define SIT_PARAM_READABLE G_PARAM_READABLE|G_PARAM_STATIC_NAME|G_PARAM_STATIC_NICK|G_PARAM_STATIC_BLURB
#define SIT_PARAM_WRITABLE G_PARAM_WRITABLE|G_PARAM_STATIC_NAME|G_PARAM_STATIC_NICK|G_PARAM_STATIC_BLURB
#define SIT_PARAM_READWRITE G_PARAM_READWRITE|G_PARAM_STATIC_NAME|G_PARAM_STATIC_NICK|G_PARAM_STATIC_BLURB

#define OPPOSITE_ORIENTATION(_orientation) (1 - (_orientation))

#ifndef G_ENABLE_CONSISTENCY_CHECKS
/* This is true for buildtypes release and debugoptimized */
#define sit_internal_return_if_fail(__expr) G_STMT_START{ (void)0; }G_STMT_END
#define sit_internal_return_val_if_fail(__expr, __val) G_STMT_START{ (void)0; }G_STMT_END
#else
/* This is true for debug builds */
#define sit_internal_return_if_fail(__expr) g_return_if_fail(__expr)
#define sit_internal_return_val_if_fail(__expr, __val) g_return_val_if_fail(__expr, __val)
#endif

const char * _sit_get_datadir            (void) G_GNUC_CONST;
const char * _sit_get_libdir             (void) G_GNUC_CONST;
const char * _sit_get_sysconfdir         (void) G_GNUC_CONST;
const char * _sit_get_localedir          (void) G_GNUC_CONST;
const char * _sit_get_data_prefix        (void) G_GNUC_CONST;

gboolean      _sit_fnmatch                (const char *pattern,
                                           const char *string,
                                           gboolean    no_leading_period,
                                           gboolean    casefold);

char *        _sit_make_ci_glob_pattern   (const char *pattern);


char        * _sit_get_lc_ctype           (void) G_GNUC_MALLOC;

void          _sit_ensure_resources       (void);

void          sit_main_sync               (void);

SitWidget *   sit_window_group_get_current_grab (SitWindowGroup *window_group);
void          sit_grab_add                      (SitWidget      *widget);
void          sit_grab_remove                   (SitWidget      *widget);

gboolean _sit_boolean_handled_accumulator (GSignalInvocationHint *ihint,
                                           GValue                *return_accu,
                                           const GValue          *handler_return,
                                           gpointer               dummy);

gboolean _sit_single_string_accumulator   (GSignalInvocationHint *ihint,
                                           GValue                *return_accu,
                                           const GValue          *handler_return,
                                           gpointer               dummy);

gboolean         sit_propagate_event_internal  (SitWidget       *widget,
                                                GdkEvent        *event,
                                                SitWidget       *topmost);
gboolean   sit_propagate_event          (SitWidget       *widget,
                                         GdkEvent        *event);
gboolean   sit_main_do_event            (GdkEvent        *event);

SitWidget *sit_get_event_widget         (GdkEvent  *event);

guint32    sit_get_current_event_time   (void);

void check_crossing_invariants (SitWidget       *widget,
                                SitCrossingData *crossing);

double _sit_get_slowdown (void);
void    _sit_set_slowdown (double slowdown_factor);

char *sit_get_portal_request_path (GDBusConnection  *connection,
                                   char            **token) G_GNUC_MALLOC;
char *sit_get_portal_session_path (GDBusConnection  *connection,
                                   char            **token) G_GNUC_MALLOC;
guint sit_get_portal_interface_version (GDBusConnection *connection,
                                        const char      *interface_name);

#define PORTAL_BUS_NAME "org.freedesktop.portal.Desktop"
#define PORTAL_OBJECT_PATH "/org/freedesktop/portal/desktop"
#define PORTAL_REQUEST_INTERFACE "org.freedesktop.portal.Request"
#define PORTAL_SESSION_INTERFACE "org.freedesktop.portal.Session"
#define PORTAL_FILECHOOSER_INTERFACE "org.freedesktop.portal.FileChooser"
#define PORTAL_PRINT_INTERFACE "org.freedesktop.portal.Print"
#define PORTAL_SCREENSHOT_INTERFACE "org.freedesktop.portal.Screenshot"
#define PORTAL_INHIBIT_INTERFACE "org.freedesktop.portal.Inhibit"
#define PORTAL_OPENURI_INTERFACE "org.freedesktop.portal.OpenURI"

void            sit_set_display_debug_flags        (GdkDisplay    *display,
                                                    SitDebugFlags  flags);
SitDebugFlags   sit_get_display_debug_flags        (GdkDisplay    *display);
gboolean        sit_get_any_display_debug_flag_set (void);

GBytes *get_emoji_data (void);

#define SIT_DISPLAY_DEBUG_CHECK(display,type)                   \
  (sit_get_any_display_debug_flag_set () &&                     \
   G_UNLIKELY (sit_get_display_debug_flags (display) & SIT_DEBUG_##type))

#define SIT_DEBUG(type,...)                                     \
  G_STMT_START {                                                \
    if (SIT_DEBUG_CHECK (type))                                 \
      gdk_debug_message (__VA_ARGS__);                          \
  } G_STMT_END

#define SIT_DISPLAY_DEBUG(display,type,...)                     \
  G_STMT_START {                                                \
    if (SIT_DISPLAY_DEBUG_CHECK (display,type))                 \
      gdk_debug_message (__VA_ARGS__);                          \
  } G_STMT_END

char * _sit_elide_underscores (const char *original);

void setlocale_initialization (void);

void sit_synthesize_crossing_events (SitRoot         *toplevel,
                                     SitCrossingType  crossing_type,
                                     SitWidget       *old_target,
                                     SitWidget       *new_target,
                                     double           surface_x,
                                     double           surface_y,
                                     GdkCrossingMode  mode,
                                     GdkDrop         *drop);

#ifdef G_OS_WIN32

void _sit_load_dll_with_libgtk3_manifest (const wchar_t *dllname);

#endif /* G_OS_WIN32 */

G_END_DECLS

