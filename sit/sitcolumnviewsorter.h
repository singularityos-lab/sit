/*
 * Copyright © 2022 Matthias Clasen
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

#include <sit/display.h>
#include <sit/sitsorter.h>
#include <sit/sitcolumnviewcolumn.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_SORTER             (sit_column_view_sorter_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitColumnViewSorter, sit_column_view_sorter, SIT, COLUMN_VIEW_SORTER, SitSorter)

SIT_AVAILABLE_IN_4_10
SitColumnViewColumn *   sit_column_view_sorter_get_primary_sort_column (SitColumnViewSorter *self);

SIT_AVAILABLE_IN_4_10
SitSortType             sit_column_view_sorter_get_primary_sort_order  (SitColumnViewSorter *self);

SIT_AVAILABLE_IN_4_10
guint                   sit_column_view_sorter_get_n_sort_columns      (SitColumnViewSorter *self);

SIT_AVAILABLE_IN_4_10
SitColumnViewColumn *   sit_column_view_sorter_get_nth_sort_column     (SitColumnViewSorter *self,
                                                                        guint                position,
                                                                        SitSortType         *sort_order);

G_END_DECLS


