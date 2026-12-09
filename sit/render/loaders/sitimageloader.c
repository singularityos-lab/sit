/* Copyright (C) 2016 Red Hat, Inc.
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

#include "sit/render/sitrenderdebugprivate.h"
#include "sit/render/sitrendernodeprivate.h"
#include "sit/render/sitrendersnapshotprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sit/render/loaders/svg/sitsvgprivate.h"
#include "sit/display/sitdisplaydebugprivate.h"
#include "sit/display/sitmemorytextureprivate.h"
#include "sit/display/sittextureprivate.h"
#include "sit/display/loaders/sitpngprivate.h"

#include <glib/gi18n-lib.h>
#include <math.h>
#include <string.h>

/* {{{ Format detection */

gboolean
sit_is_svg (GBytes *bytes)
{
  const char *data;
  gsize size, i, limit;

  data = g_bytes_get_data (bytes, &size);
  limit = MIN (size, 4096);

  i = 0;
  if (limit >= 3 && memcmp (data, "\xef\xbb\xbf", 3) == 0)
    i = 3;

  while (i < limit && g_ascii_isspace (data[i]))
    i++;

  if (i >= limit || data[i] != '<')
    return FALSE;

  for (; i + 4 <= limit; i++)
    {
      if (memcmp (data + i, "<svg", 4) == 0)
        return TRUE;
    }

  return FALSE;
}

gboolean
sit_can_load_image (GBytes *bytes)
{
  return sit_texture_can_load (bytes) || sit_is_svg (bytes);
}

SitTexture *
sit_texture_new_from_image_bytes (GBytes  *bytes,
                                  double   scale,
                                  GError **error)
{
  if (sit_texture_can_load (bytes))
    return sit_texture_new_from_raster_bytes (bytes, error);

  if (sit_is_svg (bytes))
    return sit_texture_new_from_svg_bytes (bytes, scale, TRUE, NULL, 0, error);

  g_set_error_literal (error,
                       SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_UNSUPPORTED_FORMAT,
                       _("Unknown image format."));
  return NULL;
}

/* }}} */
/* {{{ svg helpers */

static SitTexture *
svg_to_texture (SitSvg  *svg,
                int      width,
                int      height,
                SitRGBA *colors,
                size_t   n_colors)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;
  cairo_surface_t *surface;
  cairo_t *cr;
  SitTexture *texture;

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  snapshot = sit_snapshot_new ();

  sit_symbolic_paintable_snapshot_symbolic (SIT_SYMBOLIC_PAINTABLE (svg),
                                            snapshot,
                                            width, height,
                                            colors, n_colors);

  node = sit_snapshot_free_to_node (snapshot);

  if (node)
    {
      cr = cairo_create (surface);
      sit_render_node_draw (node, cr);
      cairo_destroy (cr);

      sit_render_node_unref (node);
    }

  texture = sit_texture_new_for_surface (surface);
  cairo_surface_destroy (surface);

  return texture;
}

static void
svg_load_error (SitSvg       *svg,
                const GError *error,
                gpointer      user_data)
{
  char **unsupported = user_data;

  if (g_error_matches (error, SIT_SVG_ERROR, SIT_SVG_ERROR_NOT_IMPLEMENTED))
    {
      if (unsupported && !*unsupported)
        *unsupported = g_strdup (error->message);
    }
}

static SitSvg *
svg_from_bytes (GBytes     *bytes,
                gboolean    is_symbolic,
                gboolean    strict,
                char      **unsupported,
                GError    **error)
{
  SitSvg *svg;
  gulong handler_id;
  gboolean parsed;

  svg = sit_svg_new ();

  if (is_symbolic)
    sit_svg_set_features (svg, SIT_SVG_DEFAULT_FEATURES | SIT_SVG_TRADITIONAL_SYMBOLIC);

  handler_id = g_signal_connect (svg, "error", G_CALLBACK (svg_load_error), unsupported);
  parsed = sit_svg_load_from_bytes_checked (svg, bytes, strict ? error : NULL);
  g_signal_handler_disconnect (svg, handler_id);

  if (strict && !parsed)
    g_clear_object (&svg);

  return svg;
}

SitTexture *
sit_texture_new_from_svg_bytes (GBytes  *bytes,
                                double   scale,
                                gboolean strict,
                                SitRGBA *colors,
                                size_t   n_colors,
                                GError **error)
{
  SitSvg *svg;
  SitTexture *texture;
  int width, height;
  char *unsupported = NULL;

  svg = svg_from_bytes (bytes, FALSE, strict, &unsupported, error);
  if (unsupported)
    {
      SIT_RENDER_NOTE (ICONFALLBACK, "Expect misrendering: %s", unsupported);
      g_free (unsupported);
    }
  if (svg == NULL)
    return NULL;

  width = sit_paintable_get_intrinsic_width (SIT_PAINTABLE (svg));
  height = sit_paintable_get_intrinsic_height (SIT_PAINTABLE (svg));

  if (width == 0 || height == 0)
    {
      g_set_error_literal (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                           "Svg image has no intrinsic size; please set one");
      g_object_unref (svg);
      return NULL;
    }

  texture = svg_to_texture (svg,
                            ceil (scale * width),
                            ceil (scale * height),
                            colors, n_colors);
  g_object_unref (svg);

  return texture;
}

/* }}} */
/* {{{ Symbolic processing */

static SitTexture *
load_symbolic_svg (SitSvg      *svg,
                   int          width,
                   int          height,
                   const char  *fg_color,
                   const char  *success_color,
                   const char  *warning_color,
                   const char  *error_color,
                   GError     **error)
{
  SitRGBA colors[4];

  sit_rgba_parse (&colors[SIT_SYMBOLIC_COLOR_FOREGROUND], fg_color);
  sit_rgba_parse (&colors[SIT_SYMBOLIC_COLOR_SUCCESS], success_color);
  sit_rgba_parse (&colors[SIT_SYMBOLIC_COLOR_WARNING], warning_color);
  sit_rgba_parse (&colors[SIT_SYMBOLIC_COLOR_ERROR], error_color);

  return svg_to_texture (svg, width, height, colors, 4);
}

static gboolean
extract_plane (SitTexture *src,
               guchar     *dst_data,
               gsize       dst_width,
               gsize       dst_height,
               int         from_plane,
               int         to_plane)
{
  const guchar *src_data, *src_row;
  int width, height;
  gsize src_stride, dst_stride;
  guchar *dst_row;
  int x, y;
  gboolean all_clear = TRUE;
  SitTextureDownloader *downloader;
  GBytes *bytes;

  width = sit_texture_get_width (src);
  height = sit_texture_get_height (src);

  g_assert (width <= dst_width);
  g_assert (height <= dst_height);

  downloader = sit_texture_downloader_new (src);
  sit_texture_downloader_set_format (downloader, SIT_MEMORY_R8G8B8A8);
  bytes = sit_texture_downloader_download_bytes (downloader, &src_stride);

  src_data = g_bytes_get_data (bytes, NULL);

  dst_stride = dst_width * 4;

  for (y = 0; y < height; y++)
    {
      src_row = src_data + src_stride * y;
      dst_row = dst_data + dst_stride * y;
      for (x = 0; x < width; x++)
        {
          if (src_row[from_plane] != 0)
            all_clear = FALSE;

          dst_row[to_plane] = src_row[from_plane];
          src_row += 4;
          dst_row += 4;
        }
    }

  sit_texture_downloader_free (downloader);
  g_bytes_unref (bytes);

  return all_clear;
}

static SitTexture *
keep_alpha (SitTexture *src)
{
  SitTextureDownloader *downloader;
  GBytes *bytes;
  gsize stride;
  gsize width, height;
  guchar *data;
  gsize size;
  SitTexture *res;

  width = sit_texture_get_width (src);
  height = sit_texture_get_height (src);

  downloader = sit_texture_downloader_new (src);
  sit_texture_downloader_set_format (downloader, SIT_MEMORY_R8G8B8A8);
  data = g_bytes_unref_to_data (sit_texture_downloader_download_bytes (downloader, &stride), &size);

  for (gsize y = 0; y < height; y++)
    {
      guchar *row = data + stride * y;
      for (gsize x = 0; x < width; x++)
        {
          row[0] = row[1] = row[2] = 0;
          row += 4;
        }
    }

  bytes = g_bytes_new_take (data, size);
  res = sit_memory_texture_new (width, height, SIT_MEMORY_R8G8B8A8, bytes, stride);
  g_bytes_unref (bytes);
  g_object_unref (src);

  sit_texture_downloader_free (downloader);

  return res;
}

static SitTexture *
sit_texture_new_from_bytes_symbolic (GBytes    *bytes,
                                     int        width,
                                     int        height,
                                     gboolean  *out_only_fg,
                                     GError   **error)

{
  SitSvg *svg;
  const char *r_string = "rgb(255,0,0)";
  const char *g_string = "rgb(0,255,0)";
  gboolean only_fg;
  guchar *data;
  GBytes *data_bytes;
  SitTexture *texture;

  svg = sit_svg_new ();

  sit_svg_set_features (svg, SIT_SVG_DEFAULT_FEATURES | SIT_SVG_TRADITIONAL_SYMBOLIC);

  sit_svg_load_from_bytes (svg, bytes);

  if (width == 0 && height == 0)
    {
      width = sit_paintable_get_intrinsic_width (SIT_PAINTABLE (svg));
      height = sit_paintable_get_intrinsic_height (SIT_PAINTABLE (svg));
      if (width == 0 || height == 0)
        {
          g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                       "Symbolic icon has no intrinsic size; please set one in its SVG");
          g_object_unref (svg);
          return NULL;
        }
    }

  only_fg = (svg->used & (SIT_SVG_USES_SYMBOLIC_ERROR |
                          SIT_SVG_USES_SYMBOLIC_WARNING |
                          SIT_SVG_USES_SYMBOLIC_SUCCESS)) == 0;

  if (only_fg)
    {
      texture = svg_to_texture (svg, width, height, NULL, 0);

      if (texture)
        texture = keep_alpha (texture);

      if (out_only_fg)
        *out_only_fg = TRUE;

      g_object_unref (svg);

      return texture;
    }

  texture = NULL;

  data = NULL;
  data_bytes = NULL;

  for (int plane = 0; plane < 3; plane++)
    {
      SitTexture *loaded;

      /* Here we render the svg with all colors solid, this should
       * always make the alpha channel the same and it should match
       * the final alpha channel for all possible renderings. We
       * Just use it as-is for final alpha.
       *
       * For the 3 non-fg colors, we render once each with that
       * color as red, and every other color as green. The resulting
       * red will describe the amount of that color is in the
       * opaque part of the color. We store these as the rgb
       * channels, with the color of the fg being implicitly
       * the "rest", as all color fractions should add up to 1.
       */
      loaded = load_symbolic_svg (svg, width, height,
                                  g_string,
                                  plane == 0 ? r_string : g_string,
                                  plane == 1 ? r_string : g_string,
                                  plane == 2 ? r_string : g_string,
                                  error);
      if (loaded == NULL)
        goto out;

      if (plane == 0)
        {
          data = g_new0 (guchar, 4 * width * height);
          data_bytes = g_bytes_new_take (data, 4 * width * height);

          extract_plane (loaded, data, width, height, 3, 3);
        }

      only_fg &= extract_plane (loaded, data, width, height, 0, plane);

      g_object_unref (loaded);
    }

  texture = sit_memory_texture_new (width, height,
                                    SIT_MEMORY_R8G8B8A8,
                                    data_bytes,
                                    4 * width);

out:
  g_bytes_unref (data_bytes);
  g_object_unref (svg);

  if (out_only_fg)
    *out_only_fg = only_fg;

  return texture;
}

/* }}} */
/* {{{ Texture API */

static SitTexture *
sit_texture_new_from_bytes_with_fg (GBytes    *bytes,
                                    gboolean  *only_fg,
                                    GError   **error)
{
  GHashTable *options;
  SitTexture *texture;

  if (!sit_is_png (bytes))
    {
      if (only_fg)
        *only_fg = FALSE;
      return sit_texture_new_from_image_bytes (bytes, 1, error);
    }

  options = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
  texture = sit_load_png (bytes, options, error);
  if (only_fg)
    *only_fg = g_hash_table_contains (options, "only-foreground");
  g_hash_table_unref (options);

  return texture;
}

SitTexture *
sit_texture_new_from_filename_with_fg (const char    *filename,
                                       gboolean      *only_fg,
                                       GError       **error)
{
  GFile *file;
  GBytes *bytes;
  SitTexture *texture = NULL;

  file = g_file_new_for_path (filename);
  bytes = g_file_load_bytes (file, NULL, NULL, error);
  if (bytes)
    texture = sit_texture_new_from_bytes_with_fg (bytes, only_fg, error);
  g_bytes_unref (bytes);
  g_object_unref (file);

  return texture;
}

SitTexture *
sit_texture_new_from_resource_with_fg (const char *path,
                                       gboolean   *only_fg)
{
  GBytes *bytes;
  SitTexture *texture = NULL;

  bytes = g_resources_lookup_data (path, 0, NULL);
  if (bytes)
    texture = sit_texture_new_from_bytes_with_fg (bytes, only_fg, NULL);
  g_bytes_unref (bytes);

  return texture;
}

static GBytes *
input_stream_get_bytes (GInputStream  *stream,
                        GError       **error)
{
  GOutputStream *out;
  gssize res;
  GBytes *bytes;

  out = g_memory_output_stream_new_resizable ();
  res = g_output_stream_splice (out, stream, G_OUTPUT_STREAM_SPLICE_CLOSE_SOURCE | G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET, NULL, error);

  if (res == -1)
    {
      g_object_unref (out);
      return NULL;
    }

  bytes = g_memory_output_stream_steal_as_bytes (G_MEMORY_OUTPUT_STREAM (out));
  g_object_unref (out);

  return bytes;
}

SitTexture *
sit_texture_new_from_stream_with_fg (GInputStream  *stream,
                                     gboolean      *only_fg,
                                     GCancellable  *cancellable,
                                     GError       **error)
{
  GBytes *bytes;
  SitTexture *texture;

  bytes = input_stream_get_bytes (stream, error);
  if (!bytes)
    return NULL;

  texture = sit_texture_new_from_bytes_with_fg (bytes, only_fg, error);

  g_bytes_unref (bytes);

  return texture;
}

SitTexture *
sit_texture_new_from_stream_at_scale (GInputStream  *stream,
                                      int            width,
                                      int            height,
                                      gboolean      *only_fg,
                                      GCancellable  *cancellable,
                                      GError       **error)
{
  return sit_texture_new_from_stream_at_scale_full (stream, width, height, only_fg, NULL, cancellable, error);
}

SitTexture *
sit_texture_new_from_stream_at_scale_full (GInputStream  *stream,
                                           int            width,
                                           int            height,
                                           gboolean      *only_fg,
                                           gboolean      *vector,
                                           GCancellable  *cancellable,
                                           GError       **error)
{
  GBytes *bytes;
  SitSvg *svg;
  SitTexture *texture;
  char *unsupported = NULL;

  if (only_fg)
    *only_fg = FALSE;
  if (vector)
    *vector = FALSE;

  bytes = input_stream_get_bytes (stream, error);
  if (!bytes)
    return NULL;

  if (!sit_is_svg (bytes))
    {
      texture = sit_texture_new_from_raster_bytes (bytes, error);
      g_bytes_unref (bytes);
      return texture;
    }

  svg = svg_from_bytes (bytes, FALSE, FALSE, &unsupported, NULL);
  if (unsupported)
    {
      SIT_RENDER_NOTE (ICONFALLBACK, "Expect misrendering: %s", unsupported);
      g_free (unsupported);
    }
  else if (vector)
    *vector = TRUE;

  texture = svg_to_texture (svg, width, height, NULL, 0);

  g_object_unref (svg);
  g_bytes_unref (bytes);

  return texture;
}

SitTexture *
sit_texture_new_from_resource_at_scale (const char    *path,
                                        int            width,
                                        int            height,
                                        gboolean      *only_fg,
                                        GError       **error)
{
  GInputStream *stream;
  SitTexture *texture;

  stream = g_resources_open_stream (path, 0, error);
  if (stream == NULL)
    return NULL;

  texture = sit_texture_new_from_stream_at_scale (stream, width, height, only_fg, NULL, error);
  g_object_unref (stream);

  return texture;
}

SitTexture *
sit_texture_new_from_filename_at_scale (const char  *filename,
                                        int          width,
                                        int          height,
                                        gboolean    *only_fg,
                                        GError     **error)
{
  GFile *file;
  GInputStream *stream;
  SitTexture *texture;

  file = g_file_new_for_path (filename);
  stream = G_INPUT_STREAM (g_file_read (file, NULL, error));
  g_object_unref (file);

  if (!stream)
    return NULL;

  texture = sit_texture_new_from_stream_at_scale (stream, width, height, only_fg, NULL, error);
  g_object_unref (stream);

  return texture;
}

/* }}} */
/* {{{ Symbolic texture API */

SitTexture *
sit_texture_new_from_filename_symbolic (const char  *filename,
                                        int          width,
                                        int          height,
                                        gboolean    *only_fg,
                                        GError     **error)
{
  GFile *file;
  SitTexture *texture;

  file = g_file_new_for_path (filename);
  texture = sit_texture_new_from_file_symbolic (file,
                                                width, height,
                                                only_fg,
                                                error);
  g_object_unref (file);

  return texture;
}

SitTexture *
sit_texture_new_from_resource_symbolic (const char  *path,
                                        int          width,
                                        int          height,
                                        gboolean    *only_fg,
                                        GError     **error)
{
  GBytes *bytes;
  SitTexture *texture;

  bytes = g_resources_lookup_data (path, 0, error);
  if (!bytes)
    return NULL;

  texture = sit_texture_new_from_bytes_symbolic (bytes,
                                                 width, height,
                                                 only_fg,
                                                 error);

  g_bytes_unref (bytes);

  return texture;

}

SitTexture *
sit_texture_new_from_file_symbolic (GFile     *file,
                                    int        width,
                                    int        height,
                                    gboolean  *only_fg,
                                    GError   **error)
{
  GBytes *bytes;
  SitTexture *texture;

  bytes = g_file_load_bytes (file, NULL, NULL, error);
  if (!bytes)
    return NULL;

  texture = sit_texture_new_from_bytes_symbolic (bytes,
                                                 width, height,
                                                 only_fg,
                                                 error);

  g_bytes_unref (bytes);

  return texture;
}

/* }}} */
/* {{{ Public loading API */

/**
 * sit_texture_new_from_resource:
 * @resource_path: the path of the resource file
 *
 * Creates a new texture by loading an image from a resource.
 *
 * The file format is detected automatically. The supported formats
 * are PNG, JPEG, TIFF, WebP, GIF, BMP, ICO and SVG.
 *
 * It is a fatal error if @resource_path does not specify a valid
 * image resource and the program will abort if that happens.
 * If you are unsure about the validity of a resource, use
 * [ctor@Sit.Texture.new_from_file] to load it.
 *
 * This function is threadsafe, so that you can e.g. use GTask
 * and [method@Gio.Task.run_in_thread] to avoid blocking the main thread
 * while loading a big image.
 *
 * Return value: A newly-created `SitTexture`
 */
SitTexture *
sit_texture_new_from_resource (const char *resource_path)
{
  GBytes *bytes;
  SitTexture *texture;
  GError *error = NULL;

  g_return_val_if_fail (resource_path != NULL, NULL);

  bytes = g_resources_lookup_data (resource_path, 0, &error);
  if (bytes != NULL)
    {
      texture = sit_texture_new_from_bytes (bytes, &error);
      g_bytes_unref (bytes);
    }
  else
    texture = NULL;

  if (texture == NULL)
    g_error ("Resource path %s is not a valid image: %s", resource_path, error->message);

  return texture;
}

/**
 * sit_texture_new_from_file:
 * @file: `GFile` to load
 * @error: Return location for an error
 *
 * Creates a new texture by loading an image from a file.
 *
 * The file format is detected automatically. The supported formats
 * are PNG, JPEG, TIFF, WebP, GIF, BMP, ICO and SVG.
 *
 * If `NULL` is returned, then @error will be set.
 *
 * This function is threadsafe, so that you can e.g. use GTask
 * and [method@Gio.Task.run_in_thread] to avoid blocking the main thread
 * while loading a big image.
 *
 * ::: warning
 *     Note that this function should not be used with untrusted data.
 *     Use a proper image loading framework such as libglycin, which can
 *     load many image formats into a `SitTexture`.
 *
 * Return value: A newly-created `SitTexture`
 */
SitTexture *
sit_texture_new_from_file (GFile   *file,
                           GError **error)
{
  GBytes *bytes;
  SitTexture *texture;

  g_return_val_if_fail (G_IS_FILE (file), NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  bytes = g_file_load_bytes (file, NULL, NULL, error);
  if (bytes == NULL)
    return NULL;

  texture = sit_texture_new_from_bytes (bytes, error);

  g_bytes_unref (bytes);

  return texture;
}

/**
 * sit_texture_new_from_bytes:
 * @bytes: a `GBytes` containing the data to load
 * @error: Return location for an error
 *
 * Creates a new texture by loading an image from memory,
 *
 * The file format is detected automatically. The supported formats
 * are PNG, JPEG, TIFF, WebP, GIF, BMP, ICO and SVG.
 *
 * If `NULL` is returned, then @error will be set.
 *
 * This function is threadsafe, so that you can e.g. use GTask
 * and [method@Gio.Task.run_in_thread] to avoid blocking the main thread
 * while loading a big image.
 *
 * ::: warning
 *     Note that this function should not be used with untrusted data.
 *     Use a proper image loading framework such as libglycin, which can
 *     load many image formats into a `SitTexture`.
 *
 * Return value: A newly-created `SitTexture`
 *
 * Since: 4.6
 */
SitTexture *
sit_texture_new_from_bytes (GBytes  *bytes,
                            GError **error)
{
  g_return_val_if_fail (bytes != NULL, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  return sit_texture_new_from_image_bytes (bytes, 1, error);
}

/**
 * sit_texture_new_from_filename:
 * @path: (type filename): the filename to load
 * @error: Return location for an error
 *
 * Creates a new texture by loading an image from a file.
 *
 * The file format is detected automatically. The supported formats
 * are PNG, JPEG, TIFF, WebP, GIF, BMP, ICO and SVG.
 *
 * If `NULL` is returned, then @error will be set.
 *
 * This function is threadsafe, so that you can e.g. use GTask
 * and [method@Gio.Task.run_in_thread] to avoid blocking the main thread
 * while loading a big image.
 *
 * ::: warning
 *     Note that this function should not be used with untrusted data.
 *     Use a proper image loading framework such as libglycin, which can
 *     load many image formats into a `SitTexture`.
 *
 * Return value: A newly-created `SitTexture`
 *
 * Since: 4.6
 */
SitTexture *
sit_texture_new_from_filename (const char  *path,
                               GError     **error)
{
  SitTexture *texture;
  GFile *file;

  g_return_val_if_fail (path, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  file = g_file_new_for_path (path);

  texture = sit_texture_new_from_file (file, error);

  g_object_unref (file);

  return texture;
}

/* }}} */

/* vim:set foldmethod=marker: */
