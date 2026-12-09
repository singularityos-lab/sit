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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DROP_OPERATION              (sit_drop_operation_get_type ())
#define SIT_DROP_OPERATION(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_DROP_OPERATION, SitDropOperation))
#define SIT_IS_DROP_OPERATION(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_DROP_OPERATION))

SIT_AVAILABLE_IN_ALL
GType                   sit_drop_operation_get_type               (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *            sit_drop_operation_get_display            (SitDropOperation                *self);
SIT_AVAILABLE_IN_ALL
SitDevice *             sit_drop_operation_get_device             (SitDropOperation                *self);
SIT_AVAILABLE_IN_ALL
SitSurface *            sit_drop_operation_get_surface            (SitDropOperation                *self);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_drop_operation_get_formats            (SitDropOperation                *self);
SIT_AVAILABLE_IN_ALL
SitDragAction           sit_drop_operation_get_actions            (SitDropOperation                *self);
SIT_AVAILABLE_IN_ALL
SitDragOperation *               sit_drop_operation_get_drag               (SitDropOperation                *self);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_operation_status                 (SitDropOperation                *self,
                                                         SitDragAction           actions,
                                                         SitDragAction           preferred);
SIT_AVAILABLE_IN_ALL
void                    sit_drop_operation_finish                 (SitDropOperation                *self,
                                                         SitDragAction           action);

SIT_AVAILABLE_IN_ALL
void                    sit_drop_operation_read_async             (SitDropOperation                *self,
                                                         const char            **mime_types,
                                                         int                     io_priority,
                                                         GCancellable           *cancellable,
                                                         GAsyncReadyCallback     callback,
                                                         gpointer                user_data);
SIT_AVAILABLE_IN_ALL
GInputStream *          sit_drop_operation_read_finish            (SitDropOperation                *self,
                                                         GAsyncResult           *result,
                                                         const char            **out_mime_type,
                                                         GError                **error);
SIT_AVAILABLE_IN_ALL
void                    sit_drop_operation_read_value_async       (SitDropOperation                *self,
                                                         GType                   type,
                                                         int                     io_priority,
                                                         GCancellable           *cancellable,
                                                         GAsyncReadyCallback     callback,
                                                         gpointer                user_data);
SIT_AVAILABLE_IN_ALL
const GValue *          sit_drop_operation_read_value_finish      (SitDropOperation                *self,
                                                         GAsyncResult           *result,
                                                         GError                **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDropOperation, g_object_unref)

G_END_DECLS

