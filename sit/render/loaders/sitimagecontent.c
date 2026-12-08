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

#include "config.h"

#include "sit/render/loaders/sitimageloaderprivate.h"

static const char * const image_mime_types[] = {
  "image/png",
  "image/jpeg",
  "image/tiff",
  "image/webp",
  "image/gif",
  "image/bmp",
  "image/x-bmp",
  "image/x-ms-bmp",
  "image/vnd.microsoft.icon",
  "image/x-icon",
  "image/x-xpixmap",
  "image/svg+xml",
  NULL,
};

const char * const *
sit_image_get_mime_types (void)
{
  return image_mime_types;
}

static void
texture_deserializer_finish (GObject      *source,
                             GAsyncResult *result,
                             gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GBytes *bytes;
  GError *error = NULL;
  SitTexture *texture;
  gssize written;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }

  bytes = g_memory_output_stream_steal_as_bytes (G_MEMORY_OUTPUT_STREAM (stream));

  texture = sit_texture_new_from_image_bytes (bytes, 1, &error);
  g_bytes_unref (bytes);
  if (texture == NULL)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }

  g_value_take_object (sit_content_deserializer_get_value (deserializer), texture);
  sit_content_deserializer_return_success (deserializer);
}

static void
texture_deserializer (SitContentDeserializer *deserializer)
{
  GOutputStream *output;

  output = g_memory_output_stream_new_resizable ();

  g_output_stream_splice_async (output,
                                sit_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE
                                | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET,
                                sit_content_deserializer_get_priority (deserializer),
                                sit_content_deserializer_get_cancellable (deserializer),
                                texture_deserializer_finish,
                                deserializer);
  g_object_unref (output);
}

void
sit_image_content_init (void)
{
  static gsize initialized = 0;

  if (!g_once_init_enter (&initialized))
    return;

  for (gsize i = 0; image_mime_types[i] != NULL; i++)
    sit_content_register_deserializer (image_mime_types[i],
                                       SIT_TYPE_TEXTURE,
                                       texture_deserializer,
                                       NULL,
                                       NULL);

  g_once_init_leave (&initialized, 1);
}
