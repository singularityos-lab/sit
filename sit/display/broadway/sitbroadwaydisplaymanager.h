/* sitbroadwaydisplaymanager.h
 *
 * Copyright (C) 2005-2007  Imendio AB
 * Copyright 2010 Red Hat, Inc.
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

#if !defined(__SITBROADWAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/broadway/sitbroadway.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_BROADWAY_DISPLAY_MANAGER    (sit_broadway_display_manager_get_type ())
#define SIT_BROADWAY_DISPLAY_MANAGER(object) (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_DISPLAY_MANAGER, SitBroadwayDisplayManager))

#ifdef SIT_COMPILATION
typedef struct _SitBroadwayDisplayManager SitBroadwayDisplayManager;
#else
typedef SitDisplayManager _SitBroadwayDisplayManager;
#endif
typedef struct _SitDisplayManagerClass SitBroadwayDisplayManagerClass;

SIT_AVAILABLE_IN_ALL
GType sit_broadway_display_manager_get_type (void);

G_END_DECLS

