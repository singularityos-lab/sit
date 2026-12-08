/* sitboxlayout.h: Box layout manager
 *
 * Copyright 2019  GNOME Foundation
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitenums.h>
#include <sit/sitlayoutmanager.h>

G_BEGIN_DECLS

#define SIT_TYPE_BOX_LAYOUT (sit_box_layout_get_type())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitBoxLayout, sit_box_layout, SIT, BOX_LAYOUT, SitLayoutManager)

SIT_AVAILABLE_IN_ALL
SitLayoutManager *      sit_box_layout_new                      (SitOrientation  orientation);

SIT_AVAILABLE_IN_ALL
void                    sit_box_layout_set_homogeneous          (SitBoxLayout        *box_layout,
                                                                 gboolean             homogeneous);
SIT_AVAILABLE_IN_ALL
gboolean                sit_box_layout_get_homogeneous          (SitBoxLayout        *box_layout);
SIT_AVAILABLE_IN_ALL
void                    sit_box_layout_set_spacing              (SitBoxLayout        *box_layout,
                                                                 guint                spacing);
SIT_AVAILABLE_IN_ALL
guint                   sit_box_layout_get_spacing              (SitBoxLayout        *box_layout);
SIT_AVAILABLE_IN_ALL
void                    sit_box_layout_set_baseline_position    (SitBoxLayout        *box_layout,
                                                                 SitBaselinePosition  position);
SIT_AVAILABLE_IN_ALL
SitBaselinePosition     sit_box_layout_get_baseline_position    (SitBoxLayout        *box_layout);

SIT_AVAILABLE_IN_4_12
void                    sit_box_layout_set_baseline_child       (SitBoxLayout        *box_layout,
                                                                 int                  child);
SIT_AVAILABLE_IN_4_12
int                     sit_box_layout_get_baseline_child       (SitBoxLayout        *box_layout);

G_END_DECLS
