/* sitoverlaylayout.h: Overlay layout manager
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Copyright 2019 Red Hat, Inc.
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

#define SIT_TYPE_OVERLAY_LAYOUT (sit_overlay_layout_get_type ())
#define SIT_TYPE_OVERLAY_LAYOUT_CHILD (sit_overlay_layout_child_get_type ())

/* SitOverlayLayout */

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitOverlayLayout, sit_overlay_layout, SIT, OVERLAY_LAYOUT, SitLayoutManager)

GDK_AVAILABLE_IN_ALL
SitLayoutManager *      sit_overlay_layout_new    (void);

/* SitOverlayLayoutChild */

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitOverlayLayoutChild, sit_overlay_layout_child, SIT, OVERLAY_LAYOUT_CHILD, SitLayoutChild)

GDK_AVAILABLE_IN_ALL
void            sit_overlay_layout_child_set_measure (SitOverlayLayoutChild *child,
                                                      gboolean               measure);

GDK_AVAILABLE_IN_ALL
gboolean        sit_overlay_layout_child_get_measure (SitOverlayLayoutChild *child);

GDK_AVAILABLE_IN_ALL
void            sit_overlay_layout_child_set_clip_overlay (SitOverlayLayoutChild *child,
                                                           gboolean               clip_overlay);

GDK_AVAILABLE_IN_ALL
gboolean        sit_overlay_layout_child_get_clip_overlay (SitOverlayLayoutChild *child);

G_END_DECLS
