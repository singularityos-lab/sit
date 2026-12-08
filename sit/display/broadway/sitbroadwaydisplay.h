/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2013 Alexander Larsson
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

#if !defined (__SITBROADWAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/broadway/sitbroadway.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

#ifdef SIT_COMPILATION
typedef struct _SitBroadwayDisplay SitBroadwayDisplay;
#else
typedef SitDisplay SitBroadwayDisplay;
#endif
typedef struct _SitBroadwayDisplayClass SitBroadwayDisplayClass;

#define SIT_TYPE_BROADWAY_DISPLAY              (sit_broadway_display_get_type())
#define SIT_BROADWAY_DISPLAY(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_DISPLAY, SitBroadwayDisplay))
#define SIT_BROADWAY_DISPLAY_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_DISPLAY, SitBroadwayDisplayClass))
#define SIT_IS_BROADWAY_DISPLAY(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_BROADWAY_DISPLAY))
#define SIT_IS_BROADWAY_DISPLAY_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_DISPLAY))
#define SIT_BROADWAY_DISPLAY_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_DISPLAY, SitBroadwayDisplayClass))

SIT_AVAILABLE_IN_ALL
GType                   sit_broadway_display_get_type            (void);

SIT_DEPRECATED_IN_4_18
void                    sit_broadway_display_show_keyboard       (SitBroadwayDisplay *display);
SIT_DEPRECATED_IN_4_18
void                    sit_broadway_display_hide_keyboard       (SitBroadwayDisplay *display);

SIT_DEPRECATED_IN_4_18
int                     sit_broadway_display_get_surface_scale   (SitDisplay *display);
SIT_DEPRECATED_IN_4_18
void                    sit_broadway_display_set_surface_scale   (SitDisplay *display,
                                                                  int         scale);

G_END_DECLS

