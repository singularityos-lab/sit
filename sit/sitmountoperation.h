/* GTK - The GIMP Toolkit
 * Copyright (C) Christian Kellner <gicmo@gnome.org>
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

G_BEGIN_DECLS

#define SIT_TYPE_MOUNT_OPERATION         (sit_mount_operation_get_type ())
#define SIT_MOUNT_OPERATION(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_MOUNT_OPERATION, SitMountOperation))
#define SIT_MOUNT_OPERATION_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST((k), SIT_TYPE_MOUNT_OPERATION, SitMountOperationClass))
#define SIT_IS_MOUNT_OPERATION(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_MOUNT_OPERATION))
#define SIT_IS_MOUNT_OPERATION_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_MOUNT_OPERATION))
#define SIT_MOUNT_OPERATION_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_MOUNT_OPERATION, SitMountOperationClass))

typedef struct _SitMountOperation         SitMountOperation;
typedef struct _SitMountOperationClass    SitMountOperationClass;
typedef struct _SitMountOperationPrivate  SitMountOperationPrivate;

struct _SitMountOperation
{
  GMountOperation parent_instance;

  SitMountOperationPrivate *priv;
};

/**
 * SitMountOperationClass:
 * @parent_class: The parent class.
 */
struct _SitMountOperationClass
{
  GMountOperationClass parent_class;

  /*< private >*/

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};


GDK_AVAILABLE_IN_ALL
GType            sit_mount_operation_get_type   (void);
GDK_AVAILABLE_IN_ALL
GMountOperation *sit_mount_operation_new        (SitWindow         *parent);
GDK_AVAILABLE_IN_ALL
gboolean         sit_mount_operation_is_showing (SitMountOperation *op);
GDK_AVAILABLE_IN_ALL
void             sit_mount_operation_set_parent (SitMountOperation *op,
                                                 SitWindow         *parent);
GDK_AVAILABLE_IN_ALL
SitWindow *      sit_mount_operation_get_parent (SitMountOperation *op);
GDK_AVAILABLE_IN_ALL
void             sit_mount_operation_set_display(SitMountOperation *op,
                                                 GdkDisplay        *display);
GDK_AVAILABLE_IN_ALL
GdkDisplay *     sit_mount_operation_get_display(SitMountOperation *op);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitMountOperation, g_object_unref)

G_END_DECLS

