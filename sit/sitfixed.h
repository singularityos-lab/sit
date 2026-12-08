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

#define SIT_TYPE_FIXED                  (sit_fixed_get_type ())
#define SIT_FIXED(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FIXED, SitFixed))
#define SIT_FIXED_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FIXED, SitFixedClass))
#define SIT_IS_FIXED(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FIXED))
#define SIT_IS_FIXED_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FIXED))
#define SIT_FIXED_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FIXED, SitFixedClass))

typedef struct _SitFixed              SitFixed;
typedef struct _SitFixedClass         SitFixedClass;

struct _SitFixed
{
  SitWidget parent_instance;
};

struct _SitFixedClass
{
  SitWidgetClass parent_class;

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType sit_fixed_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_fixed_new                (void);
GDK_AVAILABLE_IN_ALL
void            sit_fixed_put                   (SitFixed     *fixed,
                                                 SitWidget    *widget,
                                                 double        x,
                                                 double        y);
GDK_AVAILABLE_IN_ALL
void            sit_fixed_remove                (SitFixed     *fixed,
                                                 SitWidget    *widget);
GDK_AVAILABLE_IN_ALL
void            sit_fixed_move                  (SitFixed     *fixed,
                                                 SitWidget    *widget,
                                                 double        x,
                                                 double        y);
GDK_AVAILABLE_IN_ALL
void            sit_fixed_get_child_position    (SitFixed     *fixed,
                                                 SitWidget    *widget,
                                                 double       *x,
                                                 double       *y);

GDK_AVAILABLE_IN_ALL
void            sit_fixed_set_child_transform   (SitFixed     *fixed,
                                                 SitWidget    *widget,
                                                 GskTransform *transform);
GDK_AVAILABLE_IN_ALL
GskTransform *  sit_fixed_get_child_transform   (SitFixed     *fixed,
                                                 SitWidget    *widget);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFixed, g_object_unref)

G_END_DECLS

