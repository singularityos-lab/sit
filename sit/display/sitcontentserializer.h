/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 Benjamin Otte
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_CONTENT_SERIALIZER         (sit_content_serializer_get_type ())
#define SIT_CONTENT_SERIALIZER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_CONTENT_SERIALIZER, SitContentSerializer))
#define SIT_IS_CONTENT_SERIALIZER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_CONTENT_SERIALIZER))

typedef struct _SitContentSerializer SitContentSerializer;

/**
 * SitContentSerializeFunc:
 * @serializer: a `SitContentSerializer`
 *
 * The type of a function that can be registered with sit_content_register_serializer().
 *
 * When the function gets called to operate on content, it can call functions on the
 * @serializer object to obtain the mime type, output stream, user data, etc. for its
 * operation.
 */
typedef void (* SitContentSerializeFunc) (SitContentSerializer *serializer);

SIT_AVAILABLE_IN_ALL
GType                   sit_content_serializer_get_type                 (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
const char *            sit_content_serializer_get_mime_type            (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
GType                   sit_content_serializer_get_gtype                (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
const GValue *          sit_content_serializer_get_value                (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
GOutputStream *         sit_content_serializer_get_output_stream        (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
int                     sit_content_serializer_get_priority             (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
GCancellable *          sit_content_serializer_get_cancellable          (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
gpointer                sit_content_serializer_get_user_data            (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
void                    sit_content_serializer_set_task_data            (SitContentSerializer   *serializer,
                                                                         gpointer                data,
                                                                         GDestroyNotify          notify);
SIT_AVAILABLE_IN_ALL
gpointer                sit_content_serializer_get_task_data            (SitContentSerializer   *serializer);

SIT_AVAILABLE_IN_ALL
void                    sit_content_serializer_return_success           (SitContentSerializer   *serializer);
SIT_AVAILABLE_IN_ALL
void                    sit_content_serializer_return_error             (SitContentSerializer   *serializer,
                                                                         GError                 *error);

SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_union_serialize_gtypes      (SitContentFormats      *formats);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_union_serialize_mime_types  (SitContentFormats      *formats);

SIT_AVAILABLE_IN_ALL
void                    sit_content_register_serializer                 (GType                   type,
                                                                         const char             *mime_type,
                                                                         SitContentSerializeFunc serialize,
                                                                         gpointer                data,
                                                                         GDestroyNotify          notify);
SIT_AVAILABLE_IN_ALL
void                    sit_content_serialize_async                     (GOutputStream          *stream,
                                                                         const char             *mime_type,
                                                                         const GValue           *value,
                                                                         int                     io_priority,
                                                                         GCancellable           *cancellable,
                                                                         GAsyncReadyCallback     callback,
                                                                         gpointer                user_data);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_serialize_finish                    (GAsyncResult           *result,
                                                                         GError                **error);


G_END_DECLS

