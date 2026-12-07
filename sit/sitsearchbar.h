/* GTK - The GIMP Toolkit
 * Copyright (C) 2013 Red Hat, Inc.
 *
 * Authors:
 * - Bastien Nocera <bnocera@redhat.com>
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
 * Modified by the GTK+ Team and others 2013.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/siteditable.h>

G_BEGIN_DECLS

#define SIT_TYPE_SEARCH_BAR                 (sit_search_bar_get_type ())
#define SIT_SEARCH_BAR(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SEARCH_BAR, SitSearchBar))
#define SIT_IS_SEARCH_BAR(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SEARCH_BAR))

typedef struct _SitSearchBar        SitSearchBar;

GDK_AVAILABLE_IN_ALL
GType       sit_search_bar_get_type        (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget*  sit_search_bar_new             (void);

GDK_AVAILABLE_IN_ALL
void        sit_search_bar_connect_entry   (SitSearchBar *bar,
                                            SitEditable  *entry);

GDK_AVAILABLE_IN_ALL
gboolean    sit_search_bar_get_search_mode (SitSearchBar *bar);
GDK_AVAILABLE_IN_ALL
void        sit_search_bar_set_search_mode (SitSearchBar *bar,
                                            gboolean      search_mode);

GDK_AVAILABLE_IN_ALL
gboolean    sit_search_bar_get_show_close_button (SitSearchBar *bar);
GDK_AVAILABLE_IN_ALL
void        sit_search_bar_set_show_close_button (SitSearchBar *bar,
                                                  gboolean      visible);

GDK_AVAILABLE_IN_ALL
void        sit_search_bar_set_key_capture_widget (SitSearchBar *bar,
                                                   SitWidget    *widget);
GDK_AVAILABLE_IN_ALL
SitWidget * sit_search_bar_get_key_capture_widget (SitSearchBar *bar);

GDK_AVAILABLE_IN_ALL
void        sit_search_bar_set_child          (SitSearchBar *bar,
                                               SitWidget    *child);
GDK_AVAILABLE_IN_ALL
SitWidget * sit_search_bar_get_child          (SitSearchBar *bar);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSearchBar, g_object_unref)

G_END_DECLS

