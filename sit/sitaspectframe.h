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
 * Modified by the GTK+ Team and others 1997-2001.  See the AUTHORS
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

#define SIT_TYPE_ASPECT_FRAME            (sit_aspect_frame_get_type ())
#define SIT_ASPECT_FRAME(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ASPECT_FRAME, SitAspectFrame))
#define SIT_IS_ASPECT_FRAME(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ASPECT_FRAME))

typedef struct _SitAspectFrame      SitAspectFrame;

GDK_AVAILABLE_IN_ALL
GType      sit_aspect_frame_get_type   (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget* sit_aspect_frame_new        (float            xalign,
                                        float            yalign,
                                        float            ratio,
                                        gboolean         obey_child);

GDK_AVAILABLE_IN_ALL
void       sit_aspect_frame_set_xalign (SitAspectFrame *self,
                                        float           xalign);
GDK_AVAILABLE_IN_ALL
float      sit_aspect_frame_get_xalign (SitAspectFrame *self);

GDK_AVAILABLE_IN_ALL
void       sit_aspect_frame_set_yalign (SitAspectFrame *self,
                                        float           yalign);
GDK_AVAILABLE_IN_ALL
float      sit_aspect_frame_get_yalign (SitAspectFrame *self);

GDK_AVAILABLE_IN_ALL
void       sit_aspect_frame_set_ratio  (SitAspectFrame *self,
                                        float           ratio);
GDK_AVAILABLE_IN_ALL
float      sit_aspect_frame_get_ratio  (SitAspectFrame *self);

GDK_AVAILABLE_IN_ALL
void       sit_aspect_frame_set_obey_child (SitAspectFrame *self,
                                            gboolean        obey_child);
GDK_AVAILABLE_IN_ALL
gboolean   sit_aspect_frame_get_obey_child (SitAspectFrame *self);

GDK_AVAILABLE_IN_ALL
void       sit_aspect_frame_set_child  (SitAspectFrame *self,
                                        SitWidget      *child);
GDK_AVAILABLE_IN_ALL
SitWidget *sit_aspect_frame_get_child  (SitAspectFrame *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAspectFrame, g_object_unref)

G_END_DECLS

