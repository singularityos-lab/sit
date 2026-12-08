/* -*- Mode: C; c-file-style: "gnu"; tab-width: 8 -*- */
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

typedef struct _SitDropTargetAsync SitDropTargetAsync;
typedef struct _SitDropTargetAsyncClass SitDropTargetAsyncClass;


#define SIT_TYPE_DROP_TARGET_ASYNC         (sit_drop_target_async_get_type ())
#define SIT_DROP_TARGET_ASYNC(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DROP_TARGET_ASYNC, SitDropTargetAsync))
#define SIT_DROP_TARGET_ASYNC_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_DROP_TARGET_ASYNC, SitDropTargetAsyncClass))
#define SIT_IS_DROP_TARGET_ASYNC(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DROP_TARGET_ASYNC))
#define SIT_IS_DROP_TARGET_ASYNC_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_DROP_TARGET_ASYNC))
#define SIT_DROP_TARGET_ASYNC_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_DROP_TARGET_ASYNC, SitDropTargetAsyncClass))


GDK_AVAILABLE_IN_ALL
GType                   sit_drop_target_async_get_type          (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitDropTargetAsync *    sit_drop_target_async_new               (GdkContentFormats      *formats,
                                                                 GdkDragAction           actions);

GDK_AVAILABLE_IN_ALL
void                    sit_drop_target_async_set_formats       (SitDropTargetAsync     *self,
                                                                 GdkContentFormats      *formats);
GDK_AVAILABLE_IN_ALL
GdkContentFormats *     sit_drop_target_async_get_formats       (SitDropTargetAsync     *self);

GDK_AVAILABLE_IN_ALL
void                    sit_drop_target_async_set_actions       (SitDropTargetAsync     *self,
                                                                 GdkDragAction           actions);
GDK_AVAILABLE_IN_ALL
GdkDragAction           sit_drop_target_async_get_actions       (SitDropTargetAsync     *self);

GDK_AVAILABLE_IN_ALL
void                    sit_drop_target_async_reject_drop       (SitDropTargetAsync     *self,
                                                                 GdkDrop                *drop);


G_END_DECLS

