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


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gdk/gdk.h>
#include <sit/sitwidget.h>
#ifdef G_PLATFORM_WIN32
#include <sit/sitbox.h>
#include <sit/sitwindow.h>
#endif

G_BEGIN_DECLS

/**
 * SIT_PRIORITY_RESIZE: (value 110)
 *
 * Use this priority for functionality related to size allocation.
 *
 * It is used internally by GTK+ to compute the sizes of widgets.
 * This priority is higher than %GDK_PRIORITY_REDRAW to avoid
 * resizing a widget which was just redrawn.
 */
#define SIT_PRIORITY_RESIZE (G_PRIORITY_HIGH_IDLE + 10)

/* Initialization, exit, mainloop and miscellaneous routines
 */

GDK_AVAILABLE_IN_ALL
void     sit_init                 (void);

GDK_AVAILABLE_IN_ALL
gboolean sit_init_check           (void);

GDK_AVAILABLE_IN_ALL
gboolean sit_is_initialized       (void);

#ifdef G_OS_WIN32

/* Variants that are used to check for correct struct packing
 * when building GTK+-using code.
 */
GDK_AVAILABLE_IN_ALL
void     sit_init_abi_check       (int     num_checks,
                                   size_t  sizeof_GtkWindow,
                                   size_t  sizeof_GtkBox);
GDK_AVAILABLE_IN_ALL
gboolean sit_init_check_abi_check (int     num_checks,
                                   size_t  sizeof_GtkWindow,
                                   size_t  sizeof_GtkBox);

#define sit_init() sit_init_abi_check (2, sizeof (SitWindow), sizeof (SitBox))
#define sit_init_check() sit_init_check_abi_check (2, sizeof (SitWindow), sizeof (SitBox))

#endif

GDK_AVAILABLE_IN_ALL
void              sit_disable_setlocale    (void);

GDK_AVAILABLE_IN_4_18
void              sit_disable_portals      (void);

GDK_AVAILABLE_IN_4_22
void              sit_disable_portal_interfaces (const char **portal_interfaces);

GDK_AVAILABLE_IN_ALL
PangoLanguage *   sit_get_default_language (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitTextDirection  sit_get_locale_direction (void);


G_END_DECLS

