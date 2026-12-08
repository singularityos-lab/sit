/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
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

#define SIT_TYPE_CENTER_LAYOUT (sit_center_layout_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitCenterLayout, sit_center_layout, SIT, CENTER_LAYOUT, SitLayoutManager)

SIT_AVAILABLE_IN_ALL
SitLayoutManager *      sit_center_layout_new                   (void);
SIT_AVAILABLE_IN_ALL
void                    sit_center_layout_set_orientation       (SitCenterLayout     *self,
                                                                 SitOrientation       orientation);
SIT_AVAILABLE_IN_ALL
SitOrientation          sit_center_layout_get_orientation       (SitCenterLayout     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_center_layout_set_baseline_position (SitCenterLayout     *self,
                                                                 SitBaselinePosition  baseline_position);
SIT_AVAILABLE_IN_ALL
SitBaselinePosition     sit_center_layout_get_baseline_position (SitCenterLayout     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_center_layout_set_start_widget      (SitCenterLayout     *self,
                                                                 SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_center_layout_get_start_widget      (SitCenterLayout     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_center_layout_set_center_widget     (SitCenterLayout     *self,
                                                                 SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_center_layout_get_center_widget     (SitCenterLayout     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_center_layout_set_end_widget        (SitCenterLayout     *self,
                                                                 SitWidget           *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *             sit_center_layout_get_end_widget        (SitCenterLayout     *self);

SIT_AVAILABLE_IN_4_12
void                    sit_center_layout_set_shrink_center_last (SitCenterLayout    *self,
                                                                  gboolean            shrink_center_last);
SIT_AVAILABLE_IN_4_12
gboolean                sit_center_layout_get_shrink_center_last (SitCenterLayout    *self);

G_END_DECLS
