/* sittooltip.h
 *
 * Copyright (C) 2006-2007 Imendio AB
 * Contact: Kristian Rietveld <kris@imendio.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_TOOLTIP                 (sit_tooltip_get_type ())
#define SIT_TOOLTIP(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TOOLTIP, SitTooltip))
#define SIT_IS_TOOLTIP(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TOOLTIP))

SIT_AVAILABLE_IN_ALL
GType sit_tooltip_get_type (void);

SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_markup              (SitTooltip         *tooltip,
                                          const char         *markup);
SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_text                (SitTooltip         *tooltip,
                                          const char         *text);
SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_icon                (SitTooltip         *tooltip,
                                          SitPaintable       *paintable);
SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_icon_from_icon_name (SitTooltip         *tooltip,
				          const char         *icon_name);
SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_icon_from_gicon     (SitTooltip         *tooltip,
					  GIcon              *gicon);
SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_custom	         (SitTooltip         *tooltip,
                                          SitWidget          *custom_widget);

SIT_AVAILABLE_IN_ALL
void sit_tooltip_set_tip_area            (SitTooltip         *tooltip,
                                          const SitRectangle *rect);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTooltip, g_object_unref)

G_END_DECLS

