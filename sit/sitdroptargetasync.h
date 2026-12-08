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
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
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


SIT_AVAILABLE_IN_ALL
GType                   sit_drop_target_async_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDropTargetAsync *    sit_drop_target_async_new               (SitContentFormats      *formats,
                                                                 SitDragAction           actions);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_async_set_formats       (SitDropTargetAsync     *self,
                                                                 SitContentFormats      *formats);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_drop_target_async_get_formats       (SitDropTargetAsync     *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_async_set_actions       (SitDropTargetAsync     *self,
                                                                 SitDragAction           actions);
SIT_AVAILABLE_IN_ALL
SitDragAction           sit_drop_target_async_get_actions       (SitDropTargetAsync     *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_target_async_reject_drop       (SitDropTargetAsync     *self,
                                                                 SitDropOperation                *drop);


G_END_DECLS

