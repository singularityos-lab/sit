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


#define SIT_TYPE_VIEWPORT            (sit_viewport_get_type ())
#define SIT_VIEWPORT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_VIEWPORT, SitViewport))
#define SIT_IS_VIEWPORT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_VIEWPORT))


typedef struct _SitViewport              SitViewport;


GDK_AVAILABLE_IN_ALL
GType          sit_viewport_get_type        (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_viewport_new             (SitAdjustment *hadjustment,
                                             SitAdjustment *vadjustment);

GDK_AVAILABLE_IN_ALL
gboolean       sit_viewport_get_scroll_to_focus (SitViewport *viewport);
GDK_AVAILABLE_IN_ALL
void           sit_viewport_set_scroll_to_focus (SitViewport *viewport,
                                                 gboolean     scroll_to_focus);

GDK_AVAILABLE_IN_ALL
void           sit_viewport_set_child           (SitViewport *viewport,
                                                 SitWidget   *child);
GDK_AVAILABLE_IN_ALL
SitWidget *    sit_viewport_get_child           (SitViewport *viewport);

GDK_AVAILABLE_IN_4_12
void           sit_viewport_scroll_to           (SitViewport   *viewport,
                                                 SitWidget     *descendant,
                                                 SitScrollInfo *scroll);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitViewport, g_object_unref)

G_END_DECLS


