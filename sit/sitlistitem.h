/*
 * Copyright © 2018 Benjamin Otte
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

#define SIT_TYPE_LIST_ITEM (sit_list_item_get_type ())
GDK_AVAILABLE_IN_ALL
GDK_DECLARE_INTERNAL_TYPE (SitListItem, sit_list_item, SIT, LIST_ITEM, GObject)

GDK_AVAILABLE_IN_ALL
gpointer        sit_list_item_get_item                          (SitListItem            *self);
GDK_AVAILABLE_IN_ALL
guint           sit_list_item_get_position                      (SitListItem            *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_ALL
gboolean        sit_list_item_get_selected                      (SitListItem            *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_ALL
gboolean        sit_list_item_get_selectable                    (SitListItem            *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_ALL
void            sit_list_item_set_selectable                    (SitListItem            *self,
                                                                 gboolean                selectable);
GDK_AVAILABLE_IN_ALL
gboolean        sit_list_item_get_activatable                   (SitListItem            *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_ALL
void            sit_list_item_set_activatable                   (SitListItem            *self,
                                                                 gboolean                activatable);
GDK_AVAILABLE_IN_4_12
gboolean        sit_list_item_get_focusable                     (SitListItem            *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_4_12
void            sit_list_item_set_focusable                     (SitListItem            *self,
                                                                 gboolean                focusable);

GDK_AVAILABLE_IN_ALL
void            sit_list_item_set_child                         (SitListItem            *self,
                                                                 SitWidget              *child);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_list_item_get_child                         (SitListItem            *self);

GDK_AVAILABLE_IN_4_12
void            sit_list_item_set_accessible_description        (SitListItem            *self,
                                                                 const char             *description);
GDK_AVAILABLE_IN_4_12
const char *    sit_list_item_get_accessible_description        (SitListItem            *self);

GDK_AVAILABLE_IN_4_12
void            sit_list_item_set_accessible_label              (SitListItem            *self,
                                                                 const char             *label);
GDK_AVAILABLE_IN_4_12
const char *    sit_list_item_get_accessible_label              (SitListItem            *self);

G_END_DECLS

