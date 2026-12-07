/*
 * Copyright © 2010 Codethink Limited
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_APPLICATION            (sit_application_get_type ())
#define SIT_APPLICATION(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_APPLICATION, SitApplication))
#define SIT_APPLICATION_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_APPLICATION, SitApplicationClass))
#define SIT_IS_APPLICATION(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_APPLICATION))
#define SIT_IS_APPLICATION_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_APPLICATION))
#define SIT_APPLICATION_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_APPLICATION, SitApplicationClass))

typedef struct _SitApplication        SitApplication;
typedef struct _SitApplicationClass   SitApplicationClass;

struct _SitApplication
{
  GApplication parent_instance;
};

/**
 * SitApplicationClass:
 * @parent_class: The parent class.
 * @window_added: Signal emitted when a `SitWindow` is added to
 *    application through sit_application_add_window().
 * @window_removed: Signal emitted when a `SitWindow` is removed from
 *    application, either as a side-effect of being destroyed or
 *    explicitly through sit_application_remove_window().
 */
struct _SitApplicationClass
{
  GApplicationClass parent_class;

  /*< public >*/

  void (*window_added)   (SitApplication *application,
                          SitWindow      *window);
  void (*window_removed) (SitApplication *application,
                          SitWindow      *window);

  /*< private >*/
  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType            sit_application_get_type      (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitApplication * sit_application_new           (const char        *application_id,
                                                GApplicationFlags  flags);

GDK_AVAILABLE_IN_ALL
void             sit_application_add_window    (SitApplication    *application,
                                                SitWindow         *window);

GDK_AVAILABLE_IN_ALL
void             sit_application_remove_window (SitApplication    *application,
                                                SitWindow         *window);
GDK_AVAILABLE_IN_ALL
GList *          sit_application_get_windows   (SitApplication    *application);

GDK_AVAILABLE_IN_ALL
GMenuModel *     sit_application_get_menubar   (SitApplication    *application);
GDK_AVAILABLE_IN_ALL
void             sit_application_set_menubar   (SitApplication    *application,
                                                GMenuModel        *menubar);

typedef enum
{
  SIT_APPLICATION_INHIBIT_LOGOUT  = (1 << 0),
  SIT_APPLICATION_INHIBIT_SWITCH  = (1 << 1),
  SIT_APPLICATION_INHIBIT_SUSPEND = (1 << 2),
  SIT_APPLICATION_INHIBIT_IDLE    = (1 << 3)
} SitApplicationInhibitFlags;

GDK_AVAILABLE_IN_ALL
guint            sit_application_inhibit            (SitApplication             *application,
                                                     SitWindow                  *window,
                                                     SitApplicationInhibitFlags  flags,
                                                     const char                 *reason);
GDK_AVAILABLE_IN_ALL
void             sit_application_uninhibit          (SitApplication             *application,
                                                     guint                       cookie);

GDK_AVAILABLE_IN_ALL
SitWindow *      sit_application_get_window_by_id   (SitApplication             *application,
                                                     guint                       id);

GDK_AVAILABLE_IN_ALL
SitWindow *      sit_application_get_active_window  (SitApplication             *application);

GDK_AVAILABLE_IN_ALL
char **         sit_application_list_action_descriptions        (SitApplication       *application);

GDK_AVAILABLE_IN_ALL
char **         sit_application_get_accels_for_action           (SitApplication       *application,
                                                                  const char           *detailed_action_name);
GDK_AVAILABLE_IN_ALL
char **         sit_application_get_actions_for_accel           (SitApplication       *application,
                                                                  const char           *accel);


GDK_AVAILABLE_IN_ALL
void             sit_application_set_accels_for_action           (SitApplication       *application,
                                                                  const char           *detailed_action_name,
                                                                  const char * const  *accels);

GDK_AVAILABLE_IN_ALL
GMenu *          sit_application_get_menu_by_id                  (SitApplication       *application,
                                                                  const char           *id);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitApplication, g_object_unref)

G_END_DECLS

