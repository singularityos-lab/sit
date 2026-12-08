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

#include "sitcolumnviewcolumn.h"

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_CELL_WIDGET         (sit_column_view_cell_widget_get_type ())
#define SIT_COLUMN_VIEW_CELL_WIDGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLUMN_VIEW_CELL_WIDGET, SitColumnViewCellWidget))
#define SIT_COLUMN_VIEW_CELL_WIDGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_COLUMN_VIEW_CELL_WIDGET, SitColumnViewCellWidgetClass))
#define SIT_IS_COLUMN_VIEW_CELL_WIDGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLUMN_VIEW_CELL_WIDGET))
#define SIT_IS_COLUMN_VIEW_CELL_WIDGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_COLUMN_VIEW_CELL_WIDGET))
#define SIT_COLUMN_VIEW_CELL_WIDGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_COLUMN_VIEW_CELL_WIDGET, SitColumnViewCellWidgetClass))

typedef struct _SitColumnViewCellWidget SitColumnViewCellWidget;
typedef struct _SitColumnViewCellWidgetClass SitColumnViewCellWidgetClass;

GType                           sit_column_view_cell_widget_get_type           (void) G_GNUC_CONST;

SitWidget *                     sit_column_view_cell_widget_new                (SitColumnViewColumn             *column,
                                                                                gboolean                         inert);

void                            sit_column_view_cell_widget_set_child          (SitColumnViewCellWidget         *self,
                                                                                SitWidget                       *child);

void                            sit_column_view_cell_widget_remove             (SitColumnViewCellWidget         *self);

SitColumnViewCellWidget *       sit_column_view_cell_widget_get_next           (SitColumnViewCellWidget         *self);
SitColumnViewCellWidget *       sit_column_view_cell_widget_get_prev           (SitColumnViewCellWidget         *self);
SitColumnViewColumn *           sit_column_view_cell_widget_get_column         (SitColumnViewCellWidget         *self);
void                            sit_column_view_cell_widget_unset_column       (SitColumnViewCellWidget         *self);

G_END_DECLS
