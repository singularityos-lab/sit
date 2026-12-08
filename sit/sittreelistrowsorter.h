/*
 * Copyright © 2019 Matthias Clasen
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

#include <sit/sitexpression.h>
#include <sit/sitsorter.h>

G_BEGIN_DECLS

#define SIT_TYPE_TREE_LIST_ROW_SORTER             (sit_tree_list_row_sorter_get_type ())
GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitTreeListRowSorter, sit_tree_list_row_sorter, SIT, TREE_LIST_ROW_SORTER, SitSorter)

GDK_AVAILABLE_IN_ALL
SitTreeListRowSorter *  sit_tree_list_row_sorter_new                   (SitSorter            *sorter);

GDK_AVAILABLE_IN_ALL
SitSorter *             sit_tree_list_row_sorter_get_sorter            (SitTreeListRowSorter *self);
GDK_AVAILABLE_IN_ALL
void                    sit_tree_list_row_sorter_set_sorter            (SitTreeListRowSorter *self,
                                                                        SitSorter            *sorter);

G_END_DECLS

