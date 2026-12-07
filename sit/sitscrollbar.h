/* GTK - The GIMP Toolkit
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_SCROLLBAR            (sit_scrollbar_get_type ())
#define SIT_SCROLLBAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SCROLLBAR, SitScrollbar))
#define SIT_IS_SCROLLBAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SCROLLBAR))


typedef struct _SitScrollbar        SitScrollbar;


GDK_AVAILABLE_IN_ALL
GType       sit_scrollbar_get_type (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget * sit_scrollbar_new      (SitOrientation  orientation,
                                    SitAdjustment  *adjustment);
GDK_AVAILABLE_IN_ALL
void           sit_scrollbar_set_adjustment (SitScrollbar  *self,
                                             SitAdjustment *adjustment);
GDK_AVAILABLE_IN_ALL
SitAdjustment *sit_scrollbar_get_adjustment (SitScrollbar  *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScrollbar, g_object_unref)

G_END_DECLS

