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


#define SIT_TYPE_BOX            (sit_box_get_type ())
#define SIT_BOX(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BOX, SitBox))
#define SIT_BOX_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BOX, SitBoxClass))
#define SIT_IS_BOX(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BOX))
#define SIT_IS_BOX_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BOX))
#define SIT_BOX_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BOX, SitBoxClass))


typedef struct _SitBox              SitBox;
typedef struct _SitBoxClass         SitBoxClass;

struct _SitBox
{
  SitWidget parent_instance;
};

/**
 * SitBoxClass:
 * @parent_class: The parent class.
 */
struct _SitBoxClass
{
  SitWidgetClass parent_class;

  /*< private >*/

  gpointer padding[8];
};


GDK_AVAILABLE_IN_ALL
GType       sit_box_get_type            (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*  sit_box_new                 (SitOrientation  orientation,
                                         int             spacing);
GDK_AVAILABLE_IN_ALL
void        sit_box_set_homogeneous     (SitBox         *box,
                                         gboolean        homogeneous);
GDK_AVAILABLE_IN_ALL
gboolean    sit_box_get_homogeneous     (SitBox         *box);
GDK_AVAILABLE_IN_ALL
void        sit_box_set_spacing         (SitBox         *box,
                                         int             spacing);
GDK_AVAILABLE_IN_ALL
int         sit_box_get_spacing         (SitBox         *box);
GDK_AVAILABLE_IN_ALL
void        sit_box_set_baseline_position (SitBox             *box,
                                           SitBaselinePosition position);
GDK_AVAILABLE_IN_ALL
SitBaselinePosition sit_box_get_baseline_position (SitBox         *box);

GDK_AVAILABLE_IN_4_12
void        sit_box_set_baseline_child (SitBox         *box,
                                        int             child);
GDK_AVAILABLE_IN_4_12
int         sit_box_get_baseline_child (SitBox         *box);

GDK_AVAILABLE_IN_ALL
void        sit_box_append             (SitBox         *box,
                                        SitWidget      *child);
GDK_AVAILABLE_IN_ALL
void        sit_box_prepend            (SitBox         *box,
                                        SitWidget      *child);
GDK_AVAILABLE_IN_ALL
void        sit_box_remove             (SitBox         *box,
                                        SitWidget      *child);

GDK_AVAILABLE_IN_ALL
void        sit_box_insert_child_after (SitBox         *box,
                                        SitWidget      *child,
                                        SitWidget      *sibling);

GDK_AVAILABLE_IN_ALL
void        sit_box_reorder_child_after (SitBox         *box,
                                         SitWidget      *child,
                                         SitWidget      *sibling);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitBox, g_object_unref)

G_END_DECLS

