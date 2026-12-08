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

#include "sit/sitcolumnviewcolumn.h"

#include "sit/sitcolumnviewcellwidgetprivate.h"


void                    sit_column_view_column_set_column_view          (SitColumnViewColumn    *self,
                                                                         SitColumnView          *view);

void                    sit_column_view_column_set_position             (SitColumnViewColumn    *self,
                                                                         guint                   position);

void                    sit_column_view_column_add_cell                 (SitColumnViewColumn    *self,
                                                                         SitColumnViewCellWidget      *cell);
void                    sit_column_view_column_remove_cell              (SitColumnViewColumn    *self,
                                                                         SitColumnViewCellWidget      *cell);
SitColumnViewCellWidget *     sit_column_view_column_get_first_cell           (SitColumnViewColumn    *self);
SitWidget *             sit_column_view_column_get_header               (SitColumnViewColumn    *self);

void                    sit_column_view_column_update_factory           (SitColumnViewColumn    *self,
                                                                         gboolean                inert);
void                    sit_column_view_column_queue_resize             (SitColumnViewColumn    *self);
void                    sit_column_view_column_measure                  (SitColumnViewColumn    *self,
                                                                         int                    *minimum,
                                                                         int                    *natural);
void                    sit_column_view_column_allocate                 (SitColumnViewColumn    *self,
                                                                         int                     offset,
                                                                         int                     size);
void                    sit_column_view_column_get_allocation           (SitColumnViewColumn    *self,
                                                                         int                    *offset,
                                                                         int                    *size);

void                    sit_column_view_column_notify_sort              (SitColumnViewColumn    *self);

void                    sit_column_view_column_set_header_position      (SitColumnViewColumn    *self,
                                                                         int                     offset);
void                    sit_column_view_column_get_header_allocation    (SitColumnViewColumn    *self,
                                                                         int                    *offset,
                                                                         int                    *size);

