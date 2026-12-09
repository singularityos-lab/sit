/*
 * Copyright © 2020 Matthias Clasen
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
#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_DRAG_ICON (sit_drag_icon_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitDragIcon, sit_drag_icon, SIT, DRAG_ICON, SitWidget)

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_drag_icon_get_for_drag                      (SitDragOperation                *drag);

SIT_AVAILABLE_IN_ALL
void            sit_drag_icon_set_child                         (SitDragIcon            *self,
                                                                 SitWidget              *child);
SIT_AVAILABLE_IN_ALL
SitWidget *     sit_drag_icon_get_child                         (SitDragIcon            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drag_icon_set_from_paintable (SitDragOperation      *drag,
                                                  SitPaintable *paintable,
                                                  int           hot_x,
                                                  int           hot_y);

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_drag_icon_create_widget_for_value           (const GValue           *value);

G_END_DECLS


