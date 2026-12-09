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

#define SIT_TYPE_CONTENT_DESERIALIZER         (sit_content_deserializer_get_type ())
#define SIT_CONTENT_DESERIALIZER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_CONTENT_DESERIALIZER, SitContentDeserializer))
#define SIT_IS_CONTENT_DESERIALIZER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_CONTENT_DESERIALIZER))

typedef struct _SitContentDeserializer SitContentDeserializer;

/**
 * SitContentDeserializeFunc:
 * @deserializer: a `SitContentDeserializer`
 *
 * The type of a function that can be registered with sit_content_register_deserializer().
 *
 * When the function gets called to operate on content, it can call functions on the
 * @deserializer object to obtain the mime type, input stream, user data, etc. for its
 * operation.
 */
typedef void (* SitContentDeserializeFunc) (SitContentDeserializer *deserializer);

SIT_AVAILABLE_IN_ALL
GType                   sit_content_deserializer_get_type               (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
const char *            sit_content_deserializer_get_mime_type          (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
GType                   sit_content_deserializer_get_gtype              (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
GValue *                sit_content_deserializer_get_value              (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
GInputStream *          sit_content_deserializer_get_input_stream       (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
int                     sit_content_deserializer_get_priority           (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
GCancellable *          sit_content_deserializer_get_cancellable        (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
gpointer                sit_content_deserializer_get_user_data          (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
void                    sit_content_deserializer_set_task_data          (SitContentDeserializer *deserializer,
                                                                         gpointer                data,
                                                                         GDestroyNotify          notify);
SIT_AVAILABLE_IN_ALL
gpointer                sit_content_deserializer_get_task_data          (SitContentDeserializer *deserializer);

SIT_AVAILABLE_IN_ALL
void                    sit_content_deserializer_return_success         (SitContentDeserializer *deserializer);
SIT_AVAILABLE_IN_ALL
void                    sit_content_deserializer_return_error           (SitContentDeserializer *deserializer,
                                                                         GError                 *error);

SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_union_deserialize_gtypes    (SitContentFormats      *formats);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_union_deserialize_mime_types(SitContentFormats      *formats);

SIT_AVAILABLE_IN_ALL
void                    sit_content_register_deserializer               (const char             *mime_type,
                                                                         GType                   type,
                                                                         SitContentDeserializeFunc deserialize,
                                                                         gpointer                data,
                                                                         GDestroyNotify          notify);
SIT_AVAILABLE_IN_ALL
void                    sit_content_deserialize_async                   (GInputStream           *stream,
                                                                         const char             *mime_type,
                                                                         GType                   type,
                                                                         int                     io_priority,
                                                                         GCancellable           *cancellable,
                                                                         GAsyncReadyCallback     callback,
                                                                         gpointer                user_data);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_deserialize_finish                  (GAsyncResult           *result,
                                                                         GValue                 *value,
                                                                         GError                **error);


G_END_DECLS

