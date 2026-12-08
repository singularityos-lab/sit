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

#include "sit/sitcolumnview.h"
#include "sit/sitlistview.h"
#include "sit/sitsizerequest.h"

#include "sit/sitcolumnviewsorterprivate.h"
#include "sit/sitcolumnviewrowwidgetprivate.h"

gboolean                sit_column_view_is_inert                (SitColumnView          *self);

SitColumnViewRowWidget *sit_column_view_get_header_widget       (SitColumnView          *self);
SitListView *           sit_column_view_get_list_view           (SitColumnView          *self);

void                    sit_column_view_measure_across          (SitColumnView          *self,
                                                                 int                    *minimum,
                                                                 int                    *natural);

void                    sit_column_view_distribute_width        (SitColumnView          *self,
                                                                 int                     width,
                                                                 SitRequestedSize       *sizes);

void                    sit_column_view_set_focus_column        (SitColumnView          *self,
                                                                 SitColumnViewColumn    *focus_column,
                                                                 gboolean                scroll);
SitColumnViewColumn *   sit_column_view_get_focus_column        (SitColumnView          *self);

