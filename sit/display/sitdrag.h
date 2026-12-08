/* SIT - The GIMP Drawing Kit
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitdevice.h>
#include <sit/display/sitevents.h>

G_BEGIN_DECLS

#define SIT_TYPE_DRAG_OPERATION              (sit_drag_operation_get_type ())
#define SIT_DRAG_OPERATION(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_DRAG_OPERATION, SitDragOperation))
#define SIT_IS_DRAG_OPERATION(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_DRAG_OPERATION))

/**
 * SitDragCancelReason:
 * @SIT_DRAG_CANCEL_NO_TARGET: There is no suitable drop target.
 * @SIT_DRAG_CANCEL_USER_CANCELLED: Drag cancelled by the user
 * @SIT_DRAG_CANCEL_ERROR: Unspecified error.
 *
 * Used in `SitDragOperation` to the reason of a cancelled DND operation.
 */
typedef enum {
  SIT_DRAG_CANCEL_NO_TARGET,
  SIT_DRAG_CANCEL_USER_CANCELLED,
  SIT_DRAG_CANCEL_ERROR
} SitDragCancelReason;

SIT_AVAILABLE_IN_ALL
GType            sit_drag_operation_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *     sit_drag_operation_get_display          (SitDragOperation *drag);
SIT_AVAILABLE_IN_ALL
SitDevice *      sit_drag_operation_get_device           (SitDragOperation *drag);

SIT_AVAILABLE_IN_ALL
SitContentFormats *sit_drag_operation_get_formats        (SitDragOperation *drag);
SIT_AVAILABLE_IN_ALL
SitDragAction    sit_drag_operation_get_actions          (SitDragOperation *drag);
SIT_AVAILABLE_IN_ALL
SitDragAction    sit_drag_operation_get_selected_action  (SitDragOperation *drag);

SIT_AVAILABLE_IN_ALL
gboolean         sit_drag_action_is_unique     (SitDragAction   action) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDragOperation *        sit_drag_operation_begin                (SitSurface         *surface,
                                                SitDevice          *device,
                                                SitContentProvider *content,
                                                SitDragAction       actions,
                                                double              dx,
                                                double              dy);

SIT_AVAILABLE_IN_ALL
void            sit_drag_operation_drop_done   (SitDragOperation  *drag,
                                      gboolean  success);

SIT_AVAILABLE_IN_ALL
SitSurface      *sit_drag_operation_get_drag_surface (SitDragOperation *drag);

SIT_AVAILABLE_IN_ALL
void            sit_drag_operation_set_hotspot (SitDragOperation *drag,
                                      int      hot_x,
                                      int      hot_y);

SIT_AVAILABLE_IN_ALL
SitContentProvider *
                sit_drag_operation_get_content (SitDragOperation *drag);

SIT_AVAILABLE_IN_ALL
SitSurface *    sit_drag_operation_get_surface (SitDragOperation *drag);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDragOperation, g_object_unref)

G_END_DECLS

