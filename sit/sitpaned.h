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

#define SIT_TYPE_PANED                  (sit_paned_get_type ())
#define SIT_PANED(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PANED, SitPaned))
#define SIT_IS_PANED(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PANED))

typedef struct _SitPaned SitPaned;

GDK_AVAILABLE_IN_ALL
GType       sit_paned_get_type     (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget * sit_paned_new          (SitOrientation orientation);
GDK_AVAILABLE_IN_ALL
void        sit_paned_set_start_child (SitPaned       *paned,
                                       SitWidget      *child);
GDK_AVAILABLE_IN_ALL
SitWidget * sit_paned_get_start_child (SitPaned       *paned);
GDK_AVAILABLE_IN_ALL
void        sit_paned_set_resize_start_child (SitPaned *paned,
                                              gboolean  resize);
GDK_AVAILABLE_IN_ALL
gboolean    sit_paned_get_resize_start_child (SitPaned *paned);

GDK_AVAILABLE_IN_ALL
void        sit_paned_set_end_child   (SitPaned       *paned,
                                       SitWidget      *child);
GDK_AVAILABLE_IN_ALL
SitWidget * sit_paned_get_end_child   (SitPaned       *paned);

GDK_AVAILABLE_IN_ALL
void        sit_paned_set_shrink_start_child (SitPaned *paned,
                                              gboolean  resize);
GDK_AVAILABLE_IN_ALL
gboolean    sit_paned_get_shrink_start_child (SitPaned *paned);

GDK_AVAILABLE_IN_ALL
void        sit_paned_set_resize_end_child (SitPaned *paned,
                                              gboolean  resize);
GDK_AVAILABLE_IN_ALL
gboolean    sit_paned_get_resize_end_child (SitPaned *paned);

GDK_AVAILABLE_IN_ALL
void        sit_paned_set_shrink_end_child (SitPaned *paned,
                                              gboolean  resize);
GDK_AVAILABLE_IN_ALL
gboolean    sit_paned_get_shrink_end_child (SitPaned *paned);

GDK_AVAILABLE_IN_ALL
int         sit_paned_get_position (SitPaned       *paned);
GDK_AVAILABLE_IN_ALL
void        sit_paned_set_position (SitPaned       *paned,
                                    int             position);

GDK_AVAILABLE_IN_ALL
void        sit_paned_set_wide_handle (SitPaned    *paned,
                                       gboolean     wide);
GDK_AVAILABLE_IN_ALL
gboolean    sit_paned_get_wide_handle (SitPaned    *paned);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPaned, g_object_unref)

G_END_DECLS

