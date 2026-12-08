/*
 * Copyright © 2011, 2013 Canonical Limited
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */


#pragma once

#include "sitapplicationwindow.h"
#include "sitwindowprivate.h"
#include "sitapplicationwindow.h"

#include "sitactionmuxerprivate.h"
#include "sitapplicationaccelsprivate.h"

#include "sitenumsprivate.h"
#include "sitprivatetypebuiltins.h"

G_BEGIN_DECLS

void                    sit_application_window_set_id                   (SitApplicationWindow     *window,
                                                                         guint                     id);
GActionGroup *          sit_application_window_get_action_group         (SitApplicationWindow     *window);
void                    sit_application_handle_window_realize           (SitApplication           *application,
                                                                         SitWindow                *window);
void                    sit_application_handle_window_map               (SitApplication           *application,
                                                                         SitWindow                *window);
SitActionMuxer *        sit_application_get_parent_muxer_for_window     (SitWindow                *window);

SitActionMuxer *        sit_application_get_action_muxer                (SitApplication           *application);
void                    sit_application_insert_action_group             (SitApplication           *application,
                                                                         const char               *name,
                                                                         GActionGroup             *action_group);

SitApplicationAccels *  sit_application_get_application_accels          (SitApplication           *application);

void                    sit_application_set_screensaver_active          (SitApplication           *application,
                                                                         gboolean                  active);

void             sit_application_save                            (SitApplication       *application);
void             sit_application_forget                          (SitApplication       *application);

#define SIT_TYPE_APPLICATION_IMPL                           (sit_application_impl_get_type ())
#define SIT_APPLICATION_IMPL_CLASS(class)                   (G_TYPE_CHECK_CLASS_CAST ((class),                     \
                                                             SIT_TYPE_APPLICATION_IMPL,                            \
                                                             SitApplicationImplClass))
#define SIT_APPLICATION_IMPL_GET_CLASS(obj)                 (G_TYPE_INSTANCE_GET_CLASS ((obj),                     \
                                                             SIT_TYPE_APPLICATION_IMPL,                            \
                                                             SitApplicationImplClass))

typedef struct
{
  GObject parent_instance;
  SitApplication *application;
  SitDisplay *display;
} SitApplicationImpl;

typedef struct
{
  GObjectClass parent_class;

  void        (* startup)                   (SitApplicationImpl          *impl,
                                             gboolean                     support_save);
  void        (* shutdown)                  (SitApplicationImpl          *impl);

  void        (* before_emit)               (SitApplicationImpl          *impl,
                                             GVariant                    *platform_data);

  void        (* window_added)              (SitApplicationImpl          *impl,
                                             SitWindow                   *window,
                                             GVariant                    *state);
  void        (* window_removed)            (SitApplicationImpl          *impl,
                                             SitWindow                   *window);
  void        (* window_forget)             (SitApplicationImpl          *impl,
                                             SitWindow                   *window);
  void        (* active_window_changed)     (SitApplicationImpl          *impl,
                                             SitWindow                   *window);
  void        (* handle_window_realize)     (SitApplicationImpl          *impl,
                                             SitWindow                   *window);
  void        (* handle_window_map)         (SitApplicationImpl          *impl,
                                             SitWindow                   *window);

  void        (* set_app_menu)              (SitApplicationImpl          *impl,
                                             GMenuModel                  *app_menu);
  void        (* set_menubar)               (SitApplicationImpl          *impl,
                                             GMenuModel                  *menubar);

  guint       (* inhibit)                   (SitApplicationImpl          *impl,
                                             SitWindow                   *window,
                                             SitApplicationInhibitFlags   flags,
                                             const char                  *reason);
  void        (* uninhibit)                 (SitApplicationImpl          *impl,
                                             guint                        cookie);
  gboolean    (* is_inhibited)              (SitApplicationImpl          *impl,
                                             SitApplicationInhibitFlags   flags);

  SitRestoreReason
               (* get_restore_reason)       (SitApplicationImpl          *impl);

  void         (* clear_restore_reason)     (SitApplicationImpl          *impl);

  void         (* collect_global_state)     (SitApplicationImpl          *impl,
                                             GVariantBuilder             *state);
  void         (* restore_global_state)     (SitApplicationImpl          *impl,
                                             GVariant                    *state);
  void         (* collect_window_state)     (SitApplicationImpl          *impl,
                                             SitWindow                   *window,
                                             GVariantBuilder             *state);
  void         (* store_state)              (SitApplicationImpl          *impl,
                                             GVariant                    *state);
  void         (* forget_state)             (SitApplicationImpl          *impl);
  GVariant *   (* retrieve_state)           (SitApplicationImpl          *impl);
} SitApplicationImplClass;

#define SIT_TYPE_APPLICATION_IMPL_DBUS                      (sit_application_impl_dbus_get_type ())
#define SIT_APPLICATION_IMPL_DBUS_CLASS(class)              (G_TYPE_CHECK_CLASS_CAST ((class),                     \
                                                             SIT_TYPE_APPLICATION_IMPL_DBUS,                       \
                                                             SitApplicationImplDBusClass))
#define SIT_APPLICATION_IMPL_DBUS_GET_CLASS(obj)            (G_TYPE_INSTANCE_GET_CLASS ((obj),                     \
                                                             SIT_TYPE_APPLICATION_IMPL_DBUS,                       \
                                                             SitApplicationImplDBusClass))

typedef struct
{
  SitApplicationImpl impl;

  GDBusConnection *session;
  GCancellable    *cancellable;

  const char      *application_id;
  const char      *unique_name;
  const char      *object_path;

  char            *app_menu_path;
  guint            app_menu_id;

  char            *menubar_path;
  guint            menubar_id;

  char            *instance_id;
  SitRestoreReason reason;

  /* Portal support */
  GDBusProxy      *inhibit_proxy;
  GSList          *inhibit_handles;
  guint            state_changed_handler;
  char            *session_path;
  guint            session_state;
} SitApplicationImplDBus;

typedef struct
{
  SitApplicationImplClass parent_class;

} SitApplicationImplDBusClass;

GType                   sit_application_impl_get_type                   (void);
GType                   sit_application_impl_dbus_get_type              (void);
GType                   sit_application_impl_x11_get_type               (void);
GType                   sit_application_impl_wayland_get_type           (void);
GType                   sit_application_impl_quartz_get_type            (void);
GType                   sit_application_impl_android_get_type           (void);
GType                   sit_application_impl_win32_get_type             (void);

SitApplicationImpl *    sit_application_impl_new                        (SitApplication              *application,
                                                                         SitDisplay                  *display);
void                    sit_application_impl_startup                    (SitApplicationImpl          *impl,
                                                                         gboolean                     support_save);
void                    sit_application_impl_shutdown                   (SitApplicationImpl          *impl);
void                    sit_application_impl_before_emit                (SitApplicationImpl          *impl,
                                                                         GVariant                    *platform_data);
void                    sit_application_impl_window_added               (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window,
                                                                         GVariant                    *state);
void                    sit_application_impl_window_removed             (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window);
void                    sit_application_impl_window_forget              (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window);
void                    sit_application_impl_active_window_changed      (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window);
void                    sit_application_impl_handle_window_realize      (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window);
void                    sit_application_impl_handle_window_map          (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window);
void                    sit_application_impl_set_app_menu               (SitApplicationImpl          *impl,
                                                                         GMenuModel                  *app_menu);
void                    sit_application_impl_set_menubar                (SitApplicationImpl          *impl,
                                                                         GMenuModel                  *menubar);
guint                   sit_application_impl_inhibit                    (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window,
                                                                         SitApplicationInhibitFlags   flags,
                                                                         const char                  *reason);
void                    sit_application_impl_uninhibit                  (SitApplicationImpl          *impl,
                                                                         guint                        cookie);
gboolean                sit_application_impl_is_inhibited               (SitApplicationImpl          *impl,
                                                                         SitApplicationInhibitFlags   flags);

char *                 sit_application_impl_dbus_get_window_path       (SitApplicationImplDBus      *dbus,
                                                                         SitWindow                   *window);

void                    sit_application_impl_quartz_setup_menu          (GMenuModel                  *model,
                                                                         SitActionMuxer              *muxer);

SitRestoreReason        sit_application_impl_get_restore_reason         (SitApplicationImpl          *impl);

void                    sit_application_impl_clear_restore_reason       (SitApplicationImpl          *impl);

void                    sit_application_impl_collect_global_state       (SitApplicationImpl          *impl,
                                                                         GVariantBuilder             *builder);
void                    sit_application_impl_restore_global_state       (SitApplicationImpl          *impl,
                                                                         GVariant                    *state);

void                    sit_application_impl_collect_window_state       (SitApplicationImpl          *impl,
                                                                         SitWindow                   *window,
                                                                         GVariantBuilder             *builder);

void                    sit_application_impl_store_state                (SitApplicationImpl          *impl,
                                                                         GVariant                    *state);
void                    sit_application_impl_forget_state               (SitApplicationImpl          *impl);
GVariant *              sit_application_impl_retrieve_state             (SitApplicationImpl          *impl);

GVariant *              sit_application_impl_dbus_get_window_state      (SitApplicationImplDBus *dbus,
                                                                         SitWindow              *window);

G_END_DECLS

