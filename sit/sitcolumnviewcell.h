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
#include <sit/sitlistitem.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_CELL (sit_column_view_cell_get_type ())
GDK_AVAILABLE_IN_4_12
GDK_DECLARE_INTERNAL_TYPE(SitColumnViewCell, sit_column_view_cell, SIT, COLUMN_VIEW_CELL, SitListItem)

GDK_AVAILABLE_IN_4_12
gpointer        sit_column_view_cell_get_item                   (SitColumnViewCell      *self);
GDK_AVAILABLE_IN_4_12
guint           sit_column_view_cell_get_position               (SitColumnViewCell      *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_4_12
gboolean        sit_column_view_cell_get_selected               (SitColumnViewCell      *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_4_12
gboolean        sit_column_view_cell_get_focusable              (SitColumnViewCell      *self) G_GNUC_PURE;
GDK_AVAILABLE_IN_4_12
void            sit_column_view_cell_set_focusable              (SitColumnViewCell      *self,
                                                                 gboolean                focusable);

GDK_AVAILABLE_IN_4_12
void            sit_column_view_cell_set_child                  (SitColumnViewCell      *self,
                                                                 SitWidget              *child);
GDK_AVAILABLE_IN_4_12
SitWidget *     sit_column_view_cell_get_child                  (SitColumnViewCell      *self);

G_END_DECLS

