/*
 * Copyright © 2019 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
/* for GDK_AVAILABLE_IN_ALL */
#include <gdk/gdk.h>


G_BEGIN_DECLS

#define SIT_TYPE_DIRECTORY_LIST (sit_directory_list_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitDirectoryList, sit_directory_list, SIT, DIRECTORY_LIST, GObject)

GDK_AVAILABLE_IN_ALL
SitDirectoryList *      sit_directory_list_new                  (const char             *attributes,
                                                                 GFile                  *file);

GDK_AVAILABLE_IN_ALL
void                    sit_directory_list_set_file             (SitDirectoryList       *self,
                                                                 GFile                  *file);
GDK_AVAILABLE_IN_ALL
GFile *                 sit_directory_list_get_file             (SitDirectoryList       *self);
GDK_AVAILABLE_IN_ALL
void                    sit_directory_list_set_attributes       (SitDirectoryList       *self,
                                                                 const char             *attributes);
GDK_AVAILABLE_IN_ALL
const char *            sit_directory_list_get_attributes       (SitDirectoryList       *self);
GDK_AVAILABLE_IN_ALL
void                    sit_directory_list_set_io_priority      (SitDirectoryList       *self,
                                                                 int                     io_priority);
GDK_AVAILABLE_IN_ALL
int                     sit_directory_list_get_io_priority      (SitDirectoryList       *self);

GDK_AVAILABLE_IN_ALL
gboolean                sit_directory_list_is_loading           (SitDirectoryList       *self);
GDK_AVAILABLE_IN_ALL
const GError *          sit_directory_list_get_error            (SitDirectoryList       *self);

GDK_AVAILABLE_IN_ALL
void                    sit_directory_list_set_monitored        (SitDirectoryList       *self,
                                                                 gboolean                monitored);
GDK_AVAILABLE_IN_ALL
gboolean                sit_directory_list_get_monitored        (SitDirectoryList       *self);

G_END_DECLS

