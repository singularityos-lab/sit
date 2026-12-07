/*
 * Copyright © 2020 Red Hat, Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
/* for GDK_AVAILABLE_IN_ALL */
#include <gdk/gdk.h>


G_BEGIN_DECLS

#define SIT_TYPE_BOOKMARK_LIST (sit_bookmark_list_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitBookmarkList, sit_bookmark_list, SIT, BOOKMARK_LIST, GObject)

GDK_AVAILABLE_IN_ALL
SitBookmarkList *    sit_bookmark_list_new                  (const char *filename,
                                                             const char *attributes);

GDK_AVAILABLE_IN_ALL
const char *         sit_bookmark_list_get_filename         (SitBookmarkList *self);

GDK_AVAILABLE_IN_ALL
void                 sit_bookmark_list_set_attributes       (SitBookmarkList *self,
                                                             const char      *attributes);
GDK_AVAILABLE_IN_ALL
const char *         sit_bookmark_list_get_attributes       (SitBookmarkList *self);

GDK_AVAILABLE_IN_ALL
void                 sit_bookmark_list_set_io_priority      (SitBookmarkList *self,
                                                             int              io_priority);
GDK_AVAILABLE_IN_ALL
int                  sit_bookmark_list_get_io_priority      (SitBookmarkList *self);

GDK_AVAILABLE_IN_ALL
gboolean             sit_bookmark_list_is_loading           (SitBookmarkList *self);

G_END_DECLS

