/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010, Red Hat, Inc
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

#pragma once

#include "sitdrag.h"

G_BEGIN_DECLS


#define SIT_DRAG_OPERATION_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DRAG_OPERATION, SitDragOperationClass))
#define SIT_IS_DRAG_OPERATION_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DRAG_OPERATION))
#define SIT_DRAG_OPERATION_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DRAG_OPERATION, SitDragOperationClass))

typedef struct _SitDragOperationClass SitDragOperationClass;


struct _SitDragOperationClass {
  GObjectClass parent_class;

  SitSurface*  (*get_drag_surface) (SitDragOperation *drag);
  void        (*set_hotspot)   (SitDragOperation  *drag,
                                int              hot_x,
                                int              hot_y);
  void        (*drop_done)     (SitDragOperation   *drag,
                                gboolean          success);

  void        (*update_cursor)  (SitDragOperation      *drag);
  void        (*cancel)         (SitDragOperation      *drag,
                                 SitDragCancelReason  reason);
  void        (*drop_performed) (SitDragOperation  *drag,
                                 guint32          time);
  void        (*dnd_finished)   (SitDragOperation  *drag);

  gboolean    (*handle_event)   (SitDragOperation  *drag,
                                 SitEvent  *event);
};

struct _SitDragOperation {
  GObject parent_instance;
};

void     sit_drag_operation_update_cursor       (SitDragOperation        *drag);
void     sit_drag_operation_set_actions         (SitDragOperation        *drag,
                                       SitDragAction   actions);
void     sit_drag_operation_set_selected_action (SitDragOperation        *drag,
                                       SitDragAction   action);

void     sit_drag_operation_cancel              (SitDragOperation        *drag,
                                       SitDragCancelReason  reason);
gboolean sit_drag_operation_handle_source_event (SitEvent       *event);
SitCursor * sit_drag_operation_get_cursor       (SitDragOperation        *drag,
                                       SitDragAction   action);

void     sit_drag_operation_write_async         (SitDragOperation             *drag,
                                       const char          *mime_type,
                                       GOutputStream       *stream,
                                       int                  io_priority,
                                       GCancellable        *cancellable,
                                       GAsyncReadyCallback  callback,
                                       gpointer             user_data);
gboolean sit_drag_operation_write_finish        (SitDragOperation             *drag,
                                       GAsyncResult        *result,
                                       GError             **error);


G_END_DECLS

