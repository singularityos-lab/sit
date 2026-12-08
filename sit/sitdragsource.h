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

#define SIT_TYPE_DRAG_SOURCE         (sit_drag_source_get_type ())
#define SIT_DRAG_SOURCE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DRAG_SOURCE, SitDragSource))
#define SIT_DRAG_SOURCE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_DRAG_SOURCE, SitDragSourceClass))
#define SIT_IS_DRAG_SOURCE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DRAG_SOURCE))
#define SIT_IS_DRAG_SOURCE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_DRAG_SOURCE))
#define SIT_DRAG_SOURCE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_DRAG_SOURCE, SitDragSourceClass))

typedef struct _SitDragSource SitDragSource;
typedef struct _SitDragSourceClass SitDragSourceClass;

SIT_AVAILABLE_IN_ALL
GType              sit_drag_source_get_type  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDragSource      *sit_drag_source_new        (void);

SIT_AVAILABLE_IN_ALL
void                sit_drag_source_set_content (SitDragSource     *source,
                                                 SitContentProvider *content);
SIT_AVAILABLE_IN_ALL
SitContentProvider *sit_drag_source_get_content (SitDragSource     *source);

SIT_AVAILABLE_IN_ALL
void               sit_drag_source_set_actions (SitDragSource     *source,
                                                SitDragAction      actions);
SIT_AVAILABLE_IN_ALL
SitDragAction      sit_drag_source_get_actions (SitDragSource     *source);

SIT_AVAILABLE_IN_ALL
void               sit_drag_source_set_icon    (SitDragSource     *source,
                                                SitPaintable      *paintable,
                                                int                hot_x,
                                                int                hot_y);
SIT_AVAILABLE_IN_ALL
void               sit_drag_source_drag_cancel (SitDragSource     *source);

SIT_AVAILABLE_IN_ALL
SitDragOperation *          sit_drag_source_get_drag    (SitDragSource     *source);

SIT_AVAILABLE_IN_ALL
gboolean           sit_drag_check_threshold    (SitWidget         *widget,
                                                int                start_x,
                                                int                start_y,
                                                int                current_x,
                                                int                current_y);


G_END_DECLS

