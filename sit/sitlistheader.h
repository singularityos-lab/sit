/*
 * Copyright © 2023 Benjamin Otte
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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_LIST_HEADER (sit_list_header_get_type ())
SIT_AVAILABLE_IN_4_12
SIT_DECLARE_INTERNAL_TYPE (SitListHeader, sit_list_header, SIT, LIST_HEADER, GObject)

SIT_AVAILABLE_IN_4_12
gpointer        sit_list_header_get_item                        (SitListHeader          *self);
SIT_AVAILABLE_IN_4_12
guint           sit_list_header_get_start                       (SitListHeader          *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
guint           sit_list_header_get_end                         (SitListHeader          *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_12
guint           sit_list_header_get_n_items                     (SitListHeader          *self) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_12
void            sit_list_header_set_child                       (SitListHeader          *self,
                                                                 SitWidget              *child);
SIT_AVAILABLE_IN_4_12
SitWidget *     sit_list_header_get_child                       (SitListHeader          *self);

G_END_DECLS

