/* sitcustomlayout.h: Simple layout manager
 * Copyright 2019  GNOME Foundation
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

#define SIT_TYPE_CUSTOM_LAYOUT (sit_custom_layout_get_type ())

/**
 * SitCustomRequestModeFunc:
 * @widget: the widget to be queried
 *
 * Queries a widget for its preferred size request mode.
 *
 * Returns: the size request mode
 */
typedef SitSizeRequestMode (* SitCustomRequestModeFunc) (SitWidget *widget);

/**
 * SitCustomMeasureFunc:
 * @widget: the widget to be measured
 * @orientation: the direction to be measured
 * @for_size: the size to be measured for
 * @minimum: (out): the measured minimum size of the widget
 * @natural: (out): the measured natural size of the widget
 * @minimum_baseline: (out): the measured minimum baseline of the widget
 * @natural_baseline: (out): the measured natural baseline of the widget
 *
 * A function to be used by `SitCustomLayout` to measure a widget.
 */
typedef void (* SitCustomMeasureFunc) (SitWidget      *widget,
                                       SitOrientation  orientation,
                                       int             for_size,
                                       int            *minimum,
                                       int            *natural,
                                       int            *minimum_baseline,
                                       int            *natural_baseline);

/**
 * SitCustomAllocateFunc:
 * @widget: the widget to allocate
 * @width: the new width of the widget
 * @height: the new height of the widget
 * @baseline: the new baseline of the widget, or -1
 *
 * A function to be used by `SitCustomLayout` to allocate a widget.
 */
typedef void (* SitCustomAllocateFunc) (SitWidget    *widget,
                                        int           width,
                                        int           height,
                                        int           baseline);

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitCustomLayout, sit_custom_layout, SIT, CUSTOM_LAYOUT, SitLayoutManager)

SIT_AVAILABLE_IN_ALL
SitLayoutManager *      sit_custom_layout_new   (SitCustomRequestModeFunc request_mode,
                                                 SitCustomMeasureFunc     measure,
                                                 SitCustomAllocateFunc    allocate);

G_END_DECLS
