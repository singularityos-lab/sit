/*
 * Copyright © 2011 Canonical Limited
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

#include <sit/sitwindow.h>
#include <sit/deprecated/sitshortcutswindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_APPLICATION_WINDOW            (sit_application_window_get_type ())
#define SIT_APPLICATION_WINDOW(inst)           (G_TYPE_CHECK_INSTANCE_CAST ((inst), \
                                                SIT_TYPE_APPLICATION_WINDOW, SitApplicationWindow))
#define SIT_APPLICATION_WINDOW_CLASS(class)    (G_TYPE_CHECK_CLASS_CAST ((class),   \
                                                SIT_TYPE_APPLICATION_WINDOW, SitApplicationWindowClass))
#define SIT_IS_APPLICATION_WINDOW(inst)        (G_TYPE_CHECK_INSTANCE_TYPE ((inst), \
                                                SIT_TYPE_APPLICATION_WINDOW))
#define SIT_IS_APPLICATION_WINDOW_CLASS(class) (G_TYPE_CHECK_CLASS_TYPE ((class),   \
                                                SIT_TYPE_APPLICATION_WINDOW))
#define SIT_APPLICATION_WINDOW_GET_CLASS(inst) (G_TYPE_INSTANCE_GET_CLASS ((inst),  \
                                                SIT_TYPE_APPLICATION_WINDOW, SitApplicationWindowClass))

typedef struct _SitApplicationWindowClass   SitApplicationWindowClass;
typedef struct _SitApplicationWindow        SitApplicationWindow;

struct _SitApplicationWindow
{
  SitWindow parent_instance;
};

/**
 * SitApplicationWindowClass:
 * @parent_class: The parent class.
 */
struct _SitApplicationWindowClass
{
  SitWindowClass parent_class;

  /*< private >*/
  gpointer padding[8];
};

SIT_AVAILABLE_IN_ALL
GType       sit_application_window_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget * sit_application_window_new               (SitApplication      *application);

SIT_AVAILABLE_IN_ALL
void        sit_application_window_set_show_menubar (SitApplicationWindow *window,
                                                     gboolean              show_menubar);
SIT_AVAILABLE_IN_ALL
gboolean    sit_application_window_get_show_menubar (SitApplicationWindow *window);

SIT_AVAILABLE_IN_ALL
guint       sit_application_window_get_id           (SitApplicationWindow *window);

SIT_DEPRECATED_IN_4_18
void        sit_application_window_set_help_overlay (SitApplicationWindow *window,
                                                     SitShortcutsWindow   *help_overlay);
SIT_DEPRECATED_IN_4_18
SitShortcutsWindow *
            sit_application_window_get_help_overlay (SitApplicationWindow *window);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitApplicationWindow, g_object_unref)

G_END_DECLS

