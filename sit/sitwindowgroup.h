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

#include "sitwindow.h"

G_BEGIN_DECLS

#define SIT_TYPE_WINDOW_GROUP             (sit_window_group_get_type ())
#define SIT_WINDOW_GROUP(object)          (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WINDOW_GROUP, SitWindowGroup))
#define SIT_WINDOW_GROUP_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WINDOW_GROUP, SitWindowGroupClass))
#define SIT_IS_WINDOW_GROUP(object)       (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WINDOW_GROUP))
#define SIT_IS_WINDOW_GROUP_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WINDOW_GROUP))
#define SIT_WINDOW_GROUP_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WINDOW_GROUP, SitWindowGroupClass))

struct _SitWindowGroup
{
  GObject parent_instance;

  SitWindowGroupPrivate *priv;
};

struct _SitWindowGroupClass
{
  GObjectClass parent_class;

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};


/* Window groups
 */
GDK_AVAILABLE_IN_ALL
GType            sit_window_group_get_type      (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWindowGroup * sit_window_group_new           (void);
GDK_AVAILABLE_IN_ALL
void             sit_window_group_add_window    (SitWindowGroup     *window_group,
                                                 SitWindow          *window);
GDK_AVAILABLE_IN_ALL
void             sit_window_group_remove_window (SitWindowGroup     *window_group,
                                                 SitWindow          *window);
GDK_AVAILABLE_IN_ALL
GList *          sit_window_group_list_windows  (SitWindowGroup     *window_group);


G_END_DECLS


