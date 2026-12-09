/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/. 
 */

#pragma once

#if !defined (__SITBROADWAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/broadway/sitbroadway.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_BROADWAY_CURSOR              (sit_broadway_cursor_get_type ())
#define SIT_BROADWAY_CURSOR(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_CURSOR, SitBroadwayCursor))
#define SIT_BROADWAY_CURSOR_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BROADWAY_CURSOR, SitBroadwayCursorClass))
#define SIT_IS_BROADWAY_CURSOR(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_BROADWAY_CURSOR))
#define SIT_IS_BROADWAY_CURSOR_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BROADWAY_CURSOR))
#define SIT_BROADWAY_CURSOR_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BROADWAY_CURSOR, SitBroadwayCursorClass))

#ifdef SIT_COMPILATION
typedef struct _SitBroadwayCursor SitBroadwayCursor;
#else
typedef SitCursor SitBroadwayCursor;
#endif
typedef struct _SitBroadwayCursorClass SitBroadwayCursorClass;

SIT_AVAILABLE_IN_ALL
GType    sit_broadway_cursor_get_type          (void);

G_END_DECLS

