/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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

#include "sitrendernodeprivate.h"

#include "sitcairorenderer.h"
#include "gpu/sitglrenderer.h"

#include <cairo.h>
#ifdef CAIRO_HAS_SVG_SURFACE
#include <cairo-svg.h>
#endif
#include <hb-ot.h>


/* {{{ Serialization */

static void
sit_render_node_serialize_bytes_finish (GObject      *source,
                                        GAsyncResult *result,
                                        gpointer      serializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;

  if (g_output_stream_splice_finish (stream, result, &error) < 0)
    sit_content_serializer_return_error (serializer, error);
  else
    sit_content_serializer_return_success (serializer);
}

static void
sit_render_node_serialize_bytes (SitContentSerializer *serializer,
                                 GBytes               *bytes)
{
  GInputStream *input;

  input = g_memory_input_stream_new_from_bytes (bytes);

  g_output_stream_splice_async (sit_content_serializer_get_output_stream (serializer),
                                input,
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE,
                                sit_content_serializer_get_priority (serializer),
                                sit_content_serializer_get_cancellable (serializer),
                                sit_render_node_serialize_bytes_finish,
                                serializer);
  g_object_unref (input);
  g_bytes_unref (bytes);
}

#ifdef CAIRO_HAS_SVG_SURFACE
static cairo_status_t
sit_render_node_cairo_serializer_write (gpointer             user_data,
                                        const unsigned char *data,
                                        unsigned int         length)
{
  g_byte_array_append (user_data, data, length);

  return CAIRO_STATUS_SUCCESS;
}

static void
sit_render_node_svg_serializer (SitContentSerializer *serializer)
{
  SitRenderNode *node;
  cairo_surface_t *surface;
  cairo_t *cr;
  graphene_rect_t bounds;
  GByteArray *array;

  node = sit_value_get_render_node (sit_content_serializer_get_value (serializer));
  sit_render_node_get_bounds (node, &bounds);
  array = g_byte_array_new ();

  surface = cairo_svg_surface_create_for_stream (sit_render_node_cairo_serializer_write,
                                                 array,
                                                 bounds.size.width,
                                                 bounds.size.height);
  cairo_svg_surface_set_document_unit (surface, CAIRO_SVG_UNIT_PX);
  cairo_surface_set_device_offset (surface, -bounds.origin.x, -bounds.origin.y);

  cr = cairo_create (surface);
  sit_render_node_draw (node, cr);
  cairo_destroy (cr);

  cairo_surface_finish (surface);
  if (cairo_surface_status (surface) == CAIRO_STATUS_SUCCESS)
    {
      sit_render_node_serialize_bytes (serializer, g_byte_array_free_to_bytes (array));
    }
  else
    {
      GError *error = g_error_new_literal (G_IO_ERROR, G_IO_ERROR_FAILED,
                                           cairo_status_to_string (cairo_surface_status (surface)));
      sit_content_serializer_return_error (serializer, error);
      g_byte_array_unref (array);
    }
  cairo_surface_destroy (surface);
}
#endif

static void
sit_render_node_png_serializer (SitContentSerializer *serializer)
{
  SitRenderNode *node;
  SitTexture *texture;
  SitRenderer *renderer;
  GBytes *bytes;

  node = sit_value_get_render_node (sit_content_serializer_get_value (serializer));

  renderer = sit_gl_renderer_new ();
  if (!sit_renderer_realize (renderer, NULL, NULL))
    {
      g_object_unref (renderer);
      renderer = sit_cairo_renderer_new ();
      if (!sit_renderer_realize (renderer, NULL, NULL))
        {
          g_assert_not_reached ();
        }
    }
  texture = sit_renderer_render_texture (renderer, node, NULL);
  sit_renderer_unrealize (renderer);
  g_object_unref (renderer);

  bytes = sit_texture_save_to_png_bytes (texture);
  g_object_unref (texture);

  sit_render_node_serialize_bytes (serializer, bytes);
}

static void
sit_render_node_content_serializer (SitContentSerializer *serializer)
{
  const GValue *value;
  SitRenderNode *node;
  GBytes *bytes;

  value = sit_content_serializer_get_value (serializer);
  node = sit_value_get_render_node (value);
  bytes = sit_render_node_serialize (node);

  sit_render_node_serialize_bytes (serializer, bytes);
}

static void
sit_render_node_content_deserializer_finish (GObject      *source,
                                             GAsyncResult *result,
                                             gpointer      deserializer)
{
  GOutputStream *stream = G_OUTPUT_STREAM (source);
  GError *error = NULL;
  gssize written;
  GValue *value;
  SitRenderNode *node;
  GBytes *bytes;

  written = g_output_stream_splice_finish (stream, result, &error);
  if (written < 0)
    {
      sit_content_deserializer_return_error (deserializer, error);
      return;
    }

  bytes = g_memory_output_stream_steal_as_bytes (G_MEMORY_OUTPUT_STREAM (stream));

  /* For now, we ignore any parsing errors. We might want to revisit that if it turns
   * out copy/paste leads to too many errors */
  node = sit_render_node_deserialize (bytes, NULL, NULL);

  value = sit_content_deserializer_get_value (deserializer);
  sit_value_take_render_node (value, node);

  sit_content_deserializer_return_success (deserializer);
}

static void
sit_render_node_content_deserializer (SitContentDeserializer *deserializer)
{
  GOutputStream *output;

  output = g_memory_output_stream_new_resizable ();

  g_output_stream_splice_async (output,
                                sit_content_deserializer_get_input_stream (deserializer),
                                G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET,
                                sit_content_deserializer_get_priority (deserializer),
                                sit_content_deserializer_get_cancellable (deserializer),
                                sit_render_node_content_deserializer_finish,
                                deserializer);
  g_object_unref (output);
}

static void
sit_render_node_init_content_serializers (void)
{
  sit_content_register_serializer (SIT_TYPE_RENDER_NODE,
                                   "application/x-sit-render-node",
                                   sit_render_node_content_serializer,
                                   NULL,
                                   NULL);
  sit_content_register_serializer (SIT_TYPE_RENDER_NODE,
                                   "text/plain;charset=utf-8",
                                   sit_render_node_content_serializer,
                                   NULL,
                                   NULL);
  /* The serialization format only outputs ASCII, so we can do this */
  sit_content_register_serializer (SIT_TYPE_RENDER_NODE,
                                   "text/plain",
                                   sit_render_node_content_serializer,
                                   NULL,
                                   NULL);
#ifdef CAIRO_HAS_SVG_SURFACE
  sit_content_register_serializer (SIT_TYPE_RENDER_NODE,
                                   "image/svg+xml",
                                   sit_render_node_svg_serializer,
                                   NULL,
                                   NULL);
#endif
  sit_content_register_serializer (SIT_TYPE_RENDER_NODE,
                                   "image/png",
                                   sit_render_node_png_serializer,
                                   NULL,
                                   NULL);

  sit_content_register_deserializer ("application/x-sit-render-node",
                                     SIT_TYPE_RENDER_NODE,
                                     sit_render_node_content_deserializer,
                                     NULL,
                                     NULL);
}

/* }}} */
/* {{{ Type registration */

/*< private >
 * sit_render_node_init_types:
 *
 * Initialize all the `SitRenderNode` types provided by SIT.
 */
void
sit_render_node_init_types (void)
{
  static gsize register_types__volatile;

  if (g_once_init_enter (&register_types__volatile))
    {
      gboolean initialized = TRUE;
      sit_render_node_init_content_serializers ();
      g_once_init_leave (&register_types__volatile, initialized);
    }
}

/* vim:set foldmethod=marker: */
