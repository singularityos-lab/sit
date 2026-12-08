/* sitgridlayout.h: Layout manager for grid-like widgets
 * Copyright 2019  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 */
#pragma once

#include <sit/sitlayoutmanager.h>

G_BEGIN_DECLS

#define SIT_TYPE_GRID_LAYOUT (sit_grid_layout_get_type ())
#define SIT_TYPE_GRID_LAYOUT_CHILD (sit_grid_layout_child_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitGridLayout, sit_grid_layout, SIT, GRID_LAYOUT, SitLayoutManager)

SIT_AVAILABLE_IN_ALL
SitLayoutManager *      sit_grid_layout_new                             (void);

SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_row_homogeneous             (SitGridLayout       *grid,
                                                                         gboolean             homogeneous);
SIT_AVAILABLE_IN_ALL
gboolean                sit_grid_layout_get_row_homogeneous             (SitGridLayout       *grid);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_row_spacing                 (SitGridLayout       *grid,
                                                                         guint                spacing);
SIT_AVAILABLE_IN_ALL
guint                   sit_grid_layout_get_row_spacing                 (SitGridLayout       *grid);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_column_homogeneous          (SitGridLayout       *grid,
                                                                         gboolean             homogeneous);
SIT_AVAILABLE_IN_ALL
gboolean                sit_grid_layout_get_column_homogeneous          (SitGridLayout       *grid);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_column_spacing              (SitGridLayout       *grid,
                                                                         guint                spacing);
SIT_AVAILABLE_IN_ALL
guint                   sit_grid_layout_get_column_spacing              (SitGridLayout       *grid);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_row_baseline_position       (SitGridLayout       *grid,
                                                                         int                  row,
                                                                         SitBaselinePosition  pos);
SIT_AVAILABLE_IN_ALL
SitBaselinePosition     sit_grid_layout_get_row_baseline_position       (SitGridLayout       *grid,
                                                                         int                  row);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_set_baseline_row                (SitGridLayout       *grid,
                                                                         int                  row);
SIT_AVAILABLE_IN_ALL
int                     sit_grid_layout_get_baseline_row                (SitGridLayout       *grid);

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitGridLayoutChild, sit_grid_layout_child, SIT, GRID_LAYOUT_CHILD, SitLayoutChild)

SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_child_set_row                   (SitGridLayoutChild  *child,
                                                                         int                  row);
SIT_AVAILABLE_IN_ALL
int                     sit_grid_layout_child_get_row                   (SitGridLayoutChild  *child);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_child_set_column                (SitGridLayoutChild  *child,
                                                                         int                  column);
SIT_AVAILABLE_IN_ALL
int                     sit_grid_layout_child_get_column                (SitGridLayoutChild  *child);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_child_set_column_span           (SitGridLayoutChild  *child,
                                                                         int                  span);
SIT_AVAILABLE_IN_ALL
int                     sit_grid_layout_child_get_column_span           (SitGridLayoutChild  *child);
SIT_AVAILABLE_IN_ALL
void                    sit_grid_layout_child_set_row_span              (SitGridLayoutChild  *child,
                                                                         int                  span);
SIT_AVAILABLE_IN_ALL
int                     sit_grid_layout_child_get_row_span              (SitGridLayoutChild  *child);

G_END_DECLS
