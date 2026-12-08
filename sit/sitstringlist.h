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
/* for SIT_AVAILABLE_IN_ALL */
#include <sit/display.h>


G_BEGIN_DECLS

#define SIT_TYPE_STRING_OBJECT (sit_string_object_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitStringObject, sit_string_object, SIT, STRING_OBJECT, GObject)

SIT_AVAILABLE_IN_ALL
SitStringObject *       sit_string_object_new        (const char      *string);
SIT_AVAILABLE_IN_ALL
const char *            sit_string_object_get_string (SitStringObject *self);

#define SIT_TYPE_STRING_LIST (sit_string_list_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitStringList, sit_string_list, SIT, STRING_LIST, GObject)

SIT_AVAILABLE_IN_ALL
SitStringList * sit_string_list_new             (const char * const    *strings);

SIT_AVAILABLE_IN_ALL
void            sit_string_list_append          (SitStringList         *self,
                                                 const char            *string);

SIT_AVAILABLE_IN_ALL
void            sit_string_list_take            (SitStringList         *self,
                                                 char                  *string);

SIT_AVAILABLE_IN_ALL
void            sit_string_list_remove          (SitStringList         *self,
                                                 guint                  position);

SIT_AVAILABLE_IN_ALL
void            sit_string_list_splice          (SitStringList         *self,
                                                 guint                  position,
                                                 guint                  n_removals,
                                                 const char * const    *additions);

SIT_AVAILABLE_IN_ALL
const char *    sit_string_list_get_string      (SitStringList         *self,
                                                 guint                  position);

SIT_AVAILABLE_IN_4_18
guint           sit_string_list_find            (SitStringList         *self,
                                                 const char            *string);

G_END_DECLS

