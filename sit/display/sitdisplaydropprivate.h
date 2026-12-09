/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include "sitdisplaydrop.h"

G_BEGIN_DECLS


#define SIT_DROP_OPERATION_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DROP_OPERATION, SitDropOperationClass))
#define SIT_IS_DROP_OPERATION_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DROP_OPERATION))
#define SIT_DROP_OPERATION_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DROP_OPERATION, SitDropOperationClass))

typedef struct _SitDropOperationClass SitDropOperationClass;


struct _SitDropOperation {
  GObject parent_instance;
};

struct _SitDropOperationClass {
  GObjectClass parent_class;

  void                  (* status)                              (SitDropOperation                *self,
                                                                 SitDragAction           actions,
                                                                 SitDragAction           preferred);
  void                  (* finish)                              (SitDropOperation                *self,
                                                                 SitDragAction           action);

  void                  (* read_async)                          (SitDropOperation                *self,
                                                                 SitContentFormats      *formats,
                                                                 int                     io_priority,
                                                                 GCancellable           *cancellable,
                                                                 GAsyncReadyCallback     callback,
                                                                 gpointer                user_data);
  GInputStream *        (* read_finish)                         (SitDropOperation                *self,
                                                                 GAsyncResult           *result,
                                                                 const char            **out_mime_type,
                                                                 GError                **error);
};

void                    sit_drop_operation_set_actions                    (SitDropOperation                *self,
                                                                 SitDragAction           actions);

void                    sit_drop_operation_emit_enter_event               (SitDropOperation                *self,
                                                                 gboolean                dont_queue,
                                                                 double                  x,
                                                                 double                  y,
                                                                 guint32                 time);
void                    sit_drop_operation_emit_motion_event              (SitDropOperation                *self,
                                                                 gboolean                dont_queue,
                                                                 double                  x,
                                                                 double                  y,
                                                                 guint32                 time);
void                    sit_drop_operation_emit_leave_event               (SitDropOperation                *self,
                                                                 gboolean                dont_queue,
                                                                 guint32                 time);
void                    sit_drop_operation_emit_drop_event                (SitDropOperation                *self,
                                                                 gboolean                dont_queue,
                                                                 double                  x,
                                                                 double                  y,
                                                                 guint32                 time);
gboolean                sit_drop_operation_is_finished                    (SitDropOperation                *self);

G_END_DECLS

