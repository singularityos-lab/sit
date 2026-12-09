/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "sitwebpprivate.h"

#include <glib/gi18n-lib.h>
#include "sitprofilerprivate.h"

#include <webp/decode.h>
#include <webp/demux.h>

static void
set_corrupt_error (GError **error)
{
  g_set_error_literal (error,
                       SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_CORRUPT_IMAGE,
                       _("Error reading WebP data"));
}

static SitTexture *
load_first_frame (const guint8  *input,
                  gsize          size,
                  GError       **error)
{
  WebPAnimDecoderOptions options;
  WebPAnimDecoder *decoder;
  WebPAnimInfo info;
  WebPData webp_data;
  guint8 *frame;
  guchar *data;
  int timestamp;

  if (!WebPAnimDecoderOptionsInit (&options))
    {
      set_corrupt_error (error);
      return NULL;
    }

  options.color_mode = MODE_RGBA;
  options.use_threads = 0;

  webp_data.bytes = input;
  webp_data.size = size;

  decoder = WebPAnimDecoderNew (&webp_data, &options);
  if (decoder == NULL)
    {
      set_corrupt_error (error);
      return NULL;
    }

  if (!WebPAnimDecoderGetInfo (decoder, &info) ||
      !WebPAnimDecoderGetNext (decoder, &frame, &timestamp))
    {
      WebPAnimDecoderDelete (decoder);
      set_corrupt_error (error);
      return NULL;
    }

  data = sit_loader_alloc_rgba8 (info.canvas_width, info.canvas_height, error);
  if (data == NULL)
    {
      WebPAnimDecoderDelete (decoder);
      return NULL;
    }

  memcpy (data, frame, (gsize) info.canvas_width * info.canvas_height * 4);
  WebPAnimDecoderDelete (decoder);

  return sit_loader_texture_new_rgba8 (data,
                                       info.canvas_width,
                                       info.canvas_height,
                                       TRUE);
}

SitTexture *
sit_load_webp (GBytes  *bytes,
               GError **error)
{
  WebPBitstreamFeatures features;
  const guint8 *input;
  SitTexture *texture;
  guchar *data;
  gsize size;
  G_GNUC_UNUSED guint64 before = SIT_PROFILER_CURRENT_TIME;

  input = g_bytes_get_data (bytes, &size);

  if (WebPGetFeatures (input, size, &features) != VP8_STATUS_OK)
    {
      set_corrupt_error (error);
      return NULL;
    }

  if (features.has_animation)
    {
      texture = load_first_frame (input, size, error);
      sit_profiler_end_mark (before, "Load webp", NULL);
      return texture;
    }

  data = sit_loader_alloc_rgba8 (features.width, features.height, error);
  if (data == NULL)
    return NULL;

  if (WebPDecodeRGBAInto (input, size,
                          data,
                          (size_t) features.width * features.height * 4,
                          features.width * 4) == NULL)
    {
      g_free (data);
      set_corrupt_error (error);
      return NULL;
    }

  texture = sit_loader_texture_new_rgba8 (data,
                                          features.width,
                                          features.height,
                                          features.has_alpha);

  sit_profiler_end_mark (before, "Load webp", NULL);

  return texture;
}
