/* sitfixedlayout.h: Fixed positioning layout manager
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Copyright 2019 GNOME Foundation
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

#define SIT_TYPE_FIXED_LAYOUT (sit_fixed_layout_get_type ())
#define SIT_TYPE_FIXED_LAYOUT_CHILD (sit_fixed_layout_child_get_type ())

/* SitFixedLayout */

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitFixedLayout, sit_fixed_layout, SIT, FIXED_LAYOUT, SitLayoutManager)

GDK_AVAILABLE_IN_ALL
SitLayoutManager *      sit_fixed_layout_new    (void);

/* SitFixedLayoutChild */

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitFixedLayoutChild, sit_fixed_layout_child, SIT, FIXED_LAYOUT_CHILD, SitLayoutChild)

GDK_AVAILABLE_IN_ALL
void            sit_fixed_layout_child_set_transform    (SitFixedLayoutChild *child,
                                                         GskTransform        *transform);
GDK_AVAILABLE_IN_ALL
GskTransform *  sit_fixed_layout_child_get_transform    (SitFixedLayoutChild *child);

G_END_DECLS
