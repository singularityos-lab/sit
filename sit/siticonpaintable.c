/* SitIconTheme - a loader for icon themes
 * gtk-icon-theme.c Copyright (C) 2002, 2003 Red Hat, Inc.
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

#include <glib.h>
#include <glib/gstdio.h>

#include "siticonpaintableprivate.h"

#include "siticonthemeprivate.h"
#include "sit/render/sitrendersnapshotprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sitversion.h"
#include "sittextureutilsprivate.h"
#include "sit/display/sittextureprivate.h"
#include "sit/display/sitprofilerprivate.h"

#ifdef HAVE_IRIDE
#include <libiride.h>
#endif


/**
 * SitIconPaintable:
 *
 * Contains information found when looking up an icon in `SitIconTheme`
 * or loading it from a file.
 *
 * `SitIconPaintable` implements `SitPaintable` and `SitSymbolicPaintable`.
 */

/* {{{ Utilities */

static inline gboolean
icon_uri_is_symbolic (const char *icon_name,
                      int         icon_name_len)
{
  if (g_str_has_suffix (icon_name, "-symbolic.svg") ||
      g_str_has_suffix (icon_name, ".symbolic.png") ||
      g_str_has_suffix (icon_name, "-symbolic-ltr.svg") ||
      g_str_has_suffix (icon_name, "-symbolic-rtl.svg"))
    return TRUE;

  return FALSE;
}

static void
sit_icon_paintable_set_file (SitIconPaintable *icon,
                             GFile            *file)
{
  if (!file)
    return;

  icon->loadable = G_LOADABLE_ICON (g_file_icon_new (file));
  icon->is_resource = g_file_has_uri_scheme (file, "resource");

  if (icon->is_resource)
    {
      char *uri = g_file_get_uri (file);
      icon->filename = g_strdup (uri + strlen ("resource://"));
      g_free (uri);
    }
  else
    {
      icon->filename = g_file_get_path (file);
    }

  icon->is_svg = g_str_has_suffix (icon->filename, ".svg");
  icon->is_symbolic = icon_uri_is_symbolic (icon->filename, -1);
}

static GFile *
new_resource_file (const char *filename)
{
  char *escaped = g_uri_escape_string (filename,
                                       G_URI_RESERVED_CHARS_ALLOWED_IN_PATH, FALSE);
  char *uri = g_strconcat ("resource://", escaped, NULL);
  GFile *file = g_file_new_for_uri (uri);

  g_free (escaped);
  g_free (uri);

  return file;
}

/* }}} */
/* {{{ Icon loading */

#ifdef HAVE_IRIDE
static SitTexture *
load_iride_sibling (const char *svg_filename,
                    gboolean    is_resource,
                    int         pixel_size,
                    gboolean    dark,
                    guint32     accent)
{
  GString *path;
  GBytes *data = NULL;
  SitTexture *texture = NULL;
  const guint8 *png;
  gsize png_len;
  guint32 size;

  path = g_string_new_len (svg_filename, strlen (svg_filename) - strlen (".svg"));
  g_string_append (path, ".iride");
  if (is_resource)
    {
      data = g_resources_lookup_data (path->str, G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
    }
  else
    {
      GMappedFile *file = g_mapped_file_new (path->str, FALSE, NULL);

      if (file)
        {
          data = g_mapped_file_get_bytes (file);
          g_mapped_file_unref (file);
        }
    }
  g_string_free (path, TRUE);

  if (!data)
    return NULL;

  if (g_bytes_get_size (data) > 0 &&
      iride_pick (g_bytes_get_data (data, NULL),
                  g_bytes_get_size (data),
                  MAX (pixel_size, 1),
                  &png, &png_len, &size) == 0)
    {
      if (!dark && accent == IRIDE_NO_ACCENT)
        {
          GBytes *bytes = g_bytes_new (png, png_len);

          texture = sit_texture_new_from_bytes (bytes, NULL);
          g_bytes_unref (bytes);
        }
      else
        {
          gsize stride = (gsize) size * 4;
          guint8 *pixels = g_malloc (stride * size * 2);

          if (iride_still (g_bytes_get_data (data, NULL),
                           g_bytes_get_size (data),
                           MAX (pixel_size, 1),
                           dark ? IRIDE_DARK : IRIDE_LIGHT,
                           accent,
                           pixels, stride * size * 2,
                           &size) == 0)
            {
              GBytes *bytes = g_bytes_new_take (g_realloc (pixels, stride * size), stride * size);

              texture = sit_memory_texture_new (size, size, SIT_MEMORY_B8G8R8A8_PREMULTIPLIED, bytes, stride);
              g_bytes_unref (bytes);
            }
          else
            g_free (pixels);
        }
    }

  g_bytes_unref (data);

  return texture;
}
#endif

#define RASTER_CACHE_REVISION 1
#define RASTER_CACHE_KEEP 2048
#define RASTER_CACHE_TRIM 1536

static char *
raster_cache_dir (void)
{
  return g_build_filename (g_get_user_cache_dir (), "sit", "icons", NULL);
}

static char *
raster_cache_path (const char *filename,
                   int         pixel_size)
{
  GStatBuf st;
  char *key, *sum, *name, *dir, *path;

  if (g_stat (filename, &st) != 0)
    return NULL;

  key = g_strdup_printf ("%s|%d|%" G_GINT64_FORMAT "|%" G_GINT64_FORMAT "|%" G_GUINT64_FORMAT "|%d.%d.%d|%d",
                         filename, pixel_size,
                         (gint64) st.st_mtime, (gint64) st.st_size, (guint64) st.st_ino,
                         SIT_MAJOR_VERSION, SIT_MINOR_VERSION, SIT_MICRO_VERSION,
                         RASTER_CACHE_REVISION);
  sum = g_compute_checksum_for_string (G_CHECKSUM_SHA256, key, -1);
  name = g_strconcat (sum, ".png", NULL);
  dir = raster_cache_dir ();
  path = g_build_filename (dir, name, NULL);

  g_free (dir);
  g_free (name);
  g_free (sum);
  g_free (key);

  return path;
}

static SitTexture *
raster_cache_load (const char *path)
{
  GMappedFile *file;
  GBytes *bytes;
  SitTexture *texture;

  file = g_mapped_file_new (path, FALSE, NULL);
  if (!file)
    return NULL;

  bytes = g_mapped_file_get_bytes (file);
  g_mapped_file_unref (file);
  texture = sit_texture_new_from_bytes (bytes, NULL);
  g_bytes_unref (bytes);

  return texture;
}

typedef struct {
  char *path;
  gint64 used;
} RasterCacheEntry;

static int
raster_cache_entry_cmp (gconstpointer a,
                        gconstpointer b)
{
  const RasterCacheEntry *x = a, *y = b;

  return x->used < y->used ? -1 : x->used > y->used;
}

static void
raster_cache_trim (const char *dir)
{
  GDir *d;
  GArray *entries;
  const char *name;

  d = g_dir_open (dir, 0, NULL);
  if (!d)
    return;

  entries = g_array_new (FALSE, FALSE, sizeof (RasterCacheEntry));
  while ((name = g_dir_read_name (d)))
    {
      RasterCacheEntry e;
      GStatBuf st;

      if (!g_str_has_suffix (name, ".png"))
        continue;
      e.path = g_build_filename (dir, name, NULL);
      e.used = g_stat (e.path, &st) == 0 ? (gint64) MAX (st.st_atime, st.st_mtime) : 0;
      g_array_append_val (entries, e);
    }
  g_dir_close (d);

  if (entries->len > RASTER_CACHE_KEEP)
    {
      g_array_sort (entries, raster_cache_entry_cmp);
      for (guint i = 0; i < entries->len - RASTER_CACHE_TRIM; i++)
        g_unlink (g_array_index (entries, RasterCacheEntry, i).path);
    }

  for (guint i = 0; i < entries->len; i++)
    g_free (g_array_index (entries, RasterCacheEntry, i).path);
  g_array_free (entries, TRUE);
}

static void
raster_cache_store (const char *path,
                    SitTexture *texture)
{
  GBytes *png;
  char *dir;

  dir = g_path_get_dirname (path);
  if (g_mkdir_with_parents (dir, 0700) == 0)
    {
      png = sit_texture_save_to_png_bytes (texture);
      if (g_file_set_contents_full (path,
                                    g_bytes_get_data (png, NULL),
                                    g_bytes_get_size (png),
                                    G_FILE_SET_CONTENTS_CONSISTENT,
                                    0600, NULL))
        raster_cache_trim (dir);
      g_bytes_unref (png);
    }
  g_free (dir);
}

/* This function contains the complicated logic for deciding
 * on the size at which to load the icon and loading it at
 * that size.
 */
static void
icon_ensure_node__locked (SitIconPaintable *icon,
                          gboolean          in_thread)
{
  gint64 before;
  int pixel_size;
  GError *load_error = NULL;
  SitTexture *texture = NULL;
  gboolean only_fg = FALSE;
  gboolean single_path = FALSE;
  gboolean has_strokes = FALSE;

  icon_cache_mark_used_if_cached (icon);

  if (icon->node)
    return;

  before = SIT_PROFILER_CURRENT_TIME;

  /* This is the natural pixel size for the requested icon size + scale in this directory.
   * We precalculate this so we can use it as a rasterization size for svgs.
   */
  pixel_size = icon->desired_size * icon->desired_scale;

  /* At this point, we need to actually get the icon; either from the
   * builtin image or by loading the file
   */
  if (icon->is_resource)
    {
      if (icon->is_svg)
        {
          if (icon->is_symbolic)
            {
              if (icon->allow_node)
                icon->node = sit_render_node_new_from_resource_symbolic (icon->filename,
                                                                         &only_fg,
                                                                         &single_path,
                                                                         &has_strokes,
                                                                         &icon->width,
                                                                         &icon->height);
              if (!icon->node)
                texture = sit_texture_new_from_resource_symbolic (icon->filename,
                                                                  pixel_size, pixel_size,
                                                                  &only_fg,
                                                                  &load_error);
            }
          else
            {
#ifdef HAVE_IRIDE
              texture = load_iride_sibling (icon->filename, TRUE, pixel_size, icon->dark, icon->accent);
#endif

              if (!texture)
                texture = sit_texture_new_from_resource_at_scale (icon->filename,
                                                                  pixel_size, pixel_size,
                                                                  &only_fg,
                                                                  &load_error);
            }
        }
      else
        texture = sit_texture_new_from_resource_with_fg (icon->filename, &only_fg);
    }
  else if (icon->filename)
    {
      if (icon->is_svg)
        {
          if (icon->is_symbolic)
            {
              if (icon->allow_node)
                icon->node = sit_render_node_new_from_filename_symbolic (icon->filename,
                                                                         &only_fg,
                                                                         &single_path,
                                                                         &has_strokes,
                                                                         &icon->width,
                                                                         &icon->height);
              if (!icon->node)
                texture = sit_texture_new_from_filename_symbolic (icon->filename,
                                                                  pixel_size, pixel_size,
                                                                  &only_fg,
                                                                  &load_error);
            }
          else
            {
              GFile *file = g_file_new_for_path (icon->filename);
              GInputStream *stream = NULL;

#ifdef HAVE_IRIDE
              texture = load_iride_sibling (icon->filename, FALSE, pixel_size, icon->dark, icon->accent);
#endif

              char *cached = NULL;
              gboolean vector = FALSE;

              if (!texture)
                {
                  cached = raster_cache_path (icon->filename, pixel_size);
                  if (cached)
                    texture = raster_cache_load (cached);
                }

              if (!texture)
                stream = G_INPUT_STREAM (g_file_read (file, NULL, &load_error));

              if (stream)
                {
                  texture = sit_texture_new_from_stream_at_scale_full (stream,
                                                                       pixel_size, pixel_size,
                                                                       &only_fg,
                                                                       &vector,
                                                                       NULL,
                                                                       &load_error);
                  g_object_unref (stream);
                  if (texture && vector && !only_fg && cached)
                    raster_cache_store (cached, texture);
                }

              g_free (cached);
              g_object_unref (file);
            }
        }
      else
        {
          texture = sit_texture_new_from_filename_with_fg (icon->filename, &only_fg, &load_error);
        }
    }
  else
    {
      GInputStream *stream;

      g_assert (icon->loadable);

      stream = g_loadable_icon_load (icon->loadable, pixel_size, NULL, NULL, &load_error);
      if (stream)
        {
          /* SVG icons are a special case - we just immediately scale them
           * to the desired size
           */
          if (icon->is_svg)
            texture = sit_texture_new_from_stream_at_scale (stream,
                                                            pixel_size, pixel_size,
                                                            &only_fg,
                                                            NULL,
                                                            &load_error);
          else
            texture = sit_texture_new_from_stream_with_fg (stream, &only_fg, NULL, &load_error);

          g_object_unref (stream);
        }
    }

  icon->only_fg = only_fg;
  icon->single_path = single_path;
  icon->has_strokes = has_strokes;

  if (icon->node)
    {
      g_assert (texture == NULL);
    }
  else
    {
      if (!texture)
        {
          g_warning ("Failed to load icon %s: %s", icon->filename, load_error ? load_error->message : "");
          g_clear_error (&load_error);
          texture = sit_texture_new_from_resource (IMAGE_MISSING_RESOURCE_PATH);
          g_set_str (&icon->icon_name, "image-missing");
          icon->is_symbolic = FALSE;
          icon->only_fg = FALSE;
        }

      icon->width = sit_texture_get_width (texture);
      icon->height = sit_texture_get_height (texture);
      icon->node = sit_texture_node_new (texture, &GRAPHENE_RECT_INIT (0, 0,
                                                                       icon->width,
                                                                       icon->height));
      g_object_unref (texture);
    }

  if (SIT_PROFILER_IS_RUNNING)
    {
      gint64 end = SIT_PROFILER_CURRENT_TIME;
      /* Don't report quick (< 0.5 msec) parses */
      if (end - before > 500000 || !in_thread)
        {
          sit_profiler_add_markf (before, (end - before), in_thread ?  "Icon load (thread)" : "Icon load" ,
                                  "%s size %d@%d", icon->filename, icon->desired_size, icon->desired_scale);
        }
    }
}

static SitRenderNode *
sit_icon_paintable_ensure_node (SitIconPaintable *self)
{
  SitRenderNode *node = NULL;

  g_mutex_lock (&self->texture_lock);

  icon_ensure_node__locked (self, FALSE);

  node = self->node;

  g_mutex_unlock (&self->texture_lock);

  g_assert (node != NULL);

  return node;
}

/* }}} */
/* {{{ Recoloring by color matrix */

static void
init_color_matrix (graphene_matrix_t *color_matrix,
                   graphene_vec4_t   *color_offset,
                   const SitRGBA     *foreground_color,
                   const SitRGBA     *success_color,
                   const SitRGBA     *warning_color,
                   const SitRGBA     *error_color)
{
  const SitRGBA fg_default = { 0.7450980392156863, 0.7450980392156863, 0.7450980392156863, 1.0};
  const SitRGBA success_default = { 0.3046921492332342,0.6015716792553597, 0.023437857633325704, 1.0};
  const SitRGBA warning_default = {0.9570458533607996, 0.47266346227206835, 0.2421911955443656, 1.0 };
  const SitRGBA error_default = { 0.796887159533074, 0 ,0, 1.0 };
  const SitRGBA *fg = foreground_color ? foreground_color : &fg_default;
  const SitRGBA *sc = success_color ? success_color : &success_default;
  const SitRGBA *wc = warning_color ? warning_color : &warning_default;
  const SitRGBA *ec = error_color ? error_color : &error_default;

  graphene_matrix_init_from_float (color_matrix,
                                   (float[16]) {
                                     sc->red - fg->red, sc->green - fg->green, sc->blue - fg->blue, 0,
                                     wc->red - fg->red, wc->green - fg->green, wc->blue - fg->blue, 0,
                                     ec->red - fg->red, ec->green - fg->green, ec->blue - fg->blue, 0,
                                     0, 0, 0, fg->alpha
                                   });
  graphene_vec4_init (color_offset, fg->red, fg->green, fg->blue, 0);
}

/* }}} */
/* {{{ SitSymbolicPaintable implementation */

static void
sit_icon_paintable_snapshot_with_weight (SitSymbolicPaintable *paintable,
                                         SitSnapshot          *snapshot,
                                         double                width,
                                         double                height,
                                         const SitRGBA        *colors,
                                         gsize                 n_colors,
                                         double                weight)
{
  SitIconPaintable *icon = SIT_ICON_PAINTABLE (paintable);
  SitRenderNode *node, *recolored;
  double render_width;
  double render_height;
  graphene_rect_t icon_rect;
  graphene_rect_t render_rect;
  gboolean colors_opaque;

  node = sit_icon_paintable_ensure_node (icon);
  sit_render_node_ref (node);

  if (icon->width >= icon->height)
    {
      render_width = width;
      render_height = height * (icon->height / icon->width);
    }
  else
    {
      render_width = width * (icon->width / icon->height);
      render_height = height;
    }

  graphene_rect_init (&icon_rect, 0, 0, icon->width, icon->height);
  graphene_rect_init (&render_rect,
                      (width - render_width) / 2,
                      (height - render_height) / 2,
                      render_width,
                      render_height);

  if (icon->only_fg)
    colors_opaque = sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_FOREGROUND]);
  else
    colors_opaque = sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_FOREGROUND]) &&
                    SIT_SYMBOLIC_COLOR_SUCCESS < n_colors && sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_SUCCESS]) &&
                    SIT_SYMBOLIC_COLOR_WARNING < n_colors && sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_WARNING]) &&
                    SIT_SYMBOLIC_COLOR_ERROR < n_colors && sit_rgba_is_opaque (&colors[SIT_SYMBOLIC_COLOR_ERROR]);

  if (icon->is_symbolic && icon->allow_recolor &&
      (icon->single_path || colors_opaque) &&
      sit_render_node_recolor (node, colors, n_colors, weight, &recolored))
    {
      g_debug ("snapshot symbolic icon as recolored node");

      sit_snapshot_append_node_scaled (snapshot, recolored, &icon_rect, &render_rect);
      sit_render_node_unref (recolored);
    }
  else if (icon->is_symbolic && icon->only_fg && icon->allow_mask)
    {
      g_debug ("snapshot symbolic icon %s using mask",
               sit_render_node_get_node_type (node) == SIT_TEXTURE_NODE
               ? "as texture" : "as node");

      if (!icon->has_strokes || !sit_render_node_restroke (node, weight, &recolored))
        recolored = sit_render_node_ref (node);

      sit_snapshot_push_mask (snapshot, SIT_MASK_MODE_ALPHA);
      sit_snapshot_append_node_scaled (snapshot, recolored, &icon_rect, &render_rect);
      sit_snapshot_pop (snapshot);
      sit_snapshot_append_color (snapshot, &colors[0], &render_rect);
      sit_snapshot_pop (snapshot);
      sit_render_node_unref (recolored);
    }
  else if (icon->is_symbolic)
    {
      graphene_matrix_t matrix;
      graphene_vec4_t offset;

      g_debug ("snapshot symbolic icon %s using color-matrix",
               sit_render_node_get_node_type (node) == SIT_TEXTURE_NODE
               ? "as texture" : "as node");

      if (!icon->has_strokes || !sit_render_node_restroke (node, weight, &recolored))
        recolored = sit_render_node_ref (node);

      init_color_matrix (&matrix, &offset,
                         &colors[SIT_SYMBOLIC_COLOR_FOREGROUND],
                         &colors[SIT_SYMBOLIC_COLOR_SUCCESS],
                         &colors[SIT_SYMBOLIC_COLOR_WARNING],
                         &colors[SIT_SYMBOLIC_COLOR_ERROR]);

      sit_snapshot_push_color_matrix (snapshot, &matrix, &offset);
      sit_snapshot_append_node_scaled (snapshot, recolored, &icon_rect, &render_rect);
      sit_snapshot_pop (snapshot);
      sit_render_node_unref (recolored);
    }
  else
    {
      sit_snapshot_append_node_scaled (snapshot, node, &icon_rect, &render_rect);
    }

  sit_render_node_unref (node);
}

static void
sit_icon_paintable_snapshot_symbolic (SitSymbolicPaintable *paintable,
                                      SitSnapshot          *snapshot,
                                      double                width,
                                      double                height,
                                      const SitRGBA        *colors,
                                      gsize                 n_colors)
{
  sit_icon_paintable_snapshot_with_weight (paintable, snapshot,
                                           width, height,
                                           colors, n_colors,
                                           400);
}

static void
icon_symbolic_paintable_init (SitSymbolicPaintableInterface *iface)
{
  iface->snapshot_with_weight = sit_icon_paintable_snapshot_with_weight;
  iface->snapshot_symbolic = sit_icon_paintable_snapshot_symbolic;
}

/* }}} */
/* {{{ SitPaintable implementation */

static void
icon_paintable_snapshot (SitPaintable *paintable,
                         SitSnapshot  *snapshot,
                         double        width,
                         double        height)
{
  sit_symbolic_paintable_snapshot_symbolic (SIT_SYMBOLIC_PAINTABLE (paintable), snapshot, width, height, NULL, 0);
}

static SitPaintableFlags
icon_paintable_get_flags (SitPaintable *paintable)
{
  return SIT_PAINTABLE_STATIC_SIZE | SIT_PAINTABLE_STATIC_CONTENTS;
}

static int
icon_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitIconPaintable *icon = SIT_ICON_PAINTABLE (paintable);

  return icon->desired_size;
}

static int
icon_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitIconPaintable *icon = SIT_ICON_PAINTABLE (paintable);

  return icon->desired_size;
}

static void
icon_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = icon_paintable_snapshot;
  iface->get_flags = icon_paintable_get_flags;
  iface->get_intrinsic_width = icon_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = icon_paintable_get_intrinsic_height;
}

/* }}} */
/* {{{ GObject boilerplate */

struct _SitIconPaintableClass
{
  GObjectClass parent_class;
};

enum
{
  PROP_0,
  PROP_FILE,
  PROP_ICON_NAME,
  PROP_IS_SYMBOLIC,
  PROP_SIZE,
  PROP_SCALE,
};

G_DEFINE_TYPE_WITH_CODE (SitIconPaintable, sit_icon_paintable, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                icon_paintable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SYMBOLIC_PAINTABLE,
                                                icon_symbolic_paintable_init))

static void
sit_icon_paintable_init (SitIconPaintable *icon)
{
  g_mutex_init (&icon->texture_lock);

  icon->allow_node = 1;
  icon->allow_recolor = 1;
  icon->allow_mask = 1;
  icon->accent = 0xffffffffu;

  icon->desired_size = 16;
  icon->desired_scale = 1;
}

static void
sit_icon_paintable_dispose (GObject *object)
{
  icon_cache_remove (SIT_ICON_PAINTABLE (object));

  G_OBJECT_CLASS (sit_icon_paintable_parent_class)->dispose (object);
}

static void
sit_icon_paintable_finalize (GObject *object)
{
  SitIconPaintable *icon = (SitIconPaintable *) object;

  g_strfreev (icon->key.icon_names);

  g_free (icon->filename);
  g_free (icon->icon_name);

  g_clear_object (&icon->loadable);
  g_clear_pointer (&icon->node, sit_render_node_unref);

  g_mutex_clear (&icon->texture_lock);

  G_OBJECT_CLASS (sit_icon_paintable_parent_class)->finalize (object);
}

static void
sit_icon_paintable_get_property (GObject    *object,
                                 guint       prop_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitIconPaintable *icon = SIT_ICON_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_FILE:
      g_value_take_object (value, sit_icon_paintable_get_file (icon));
      break;

    case PROP_ICON_NAME:
      g_value_set_string (value, icon->icon_name);
      break;

    case PROP_IS_SYMBOLIC:
      g_value_set_boolean (value, icon->is_symbolic);
      break;

    case PROP_SIZE:
      g_value_set_int (value, icon->desired_size);
      break;

    case PROP_SCALE:
      g_value_set_int (value, icon->desired_scale);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_icon_paintable_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitIconPaintable *icon = SIT_ICON_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_FILE:
      sit_icon_paintable_set_file (icon, g_value_get_object (value));
      break;

    case PROP_ICON_NAME:
      icon->icon_name = g_value_dup_string (value);
      break;

    case PROP_IS_SYMBOLIC:
      if (icon->is_symbolic != g_value_get_boolean (value))
        {
          icon->is_symbolic = g_value_get_boolean (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case PROP_SIZE:
      if (icon->desired_size != g_value_get_int (value))
        {
          icon->desired_size = g_value_get_int (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    case PROP_SCALE:
      if (icon->desired_scale != g_value_get_int (value))
        {
          icon->desired_scale = g_value_get_int (value);
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}


static void
sit_icon_paintable_class_init (SitIconPaintableClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->get_property = sit_icon_paintable_get_property;
  gobject_class->set_property = sit_icon_paintable_set_property;
  gobject_class->dispose = sit_icon_paintable_dispose;
  gobject_class->finalize = sit_icon_paintable_finalize;

  /**
   * SitIconPaintable:file:
   *
   * The file representing the icon, if any.
   */
  g_object_class_install_property (gobject_class, PROP_FILE,
                                   g_param_spec_object ("file", NULL, NULL,
                                                        G_TYPE_FILE,
                                                        G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE | G_PARAM_STATIC_NAME | G_PARAM_STATIC_BLURB | G_PARAM_STATIC_NICK));

  /**
   * SitIconPaintable:icon-name:
   *
   * The icon name that was chosen during lookup.
   *
   * Deprecated: 4.20
   */
  g_object_class_install_property (gobject_class, PROP_ICON_NAME,
                                   g_param_spec_string ("icon-name", NULL, NULL,
                                                        NULL,
                                                        G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE | G_PARAM_STATIC_NAME | G_PARAM_DEPRECATED));

  /**
   * SitIconPaintable:is-symbolic: (getter is_symbolic)
   *
   * Whether the icon is symbolic or not.
   *
   * Deprecated: 4.20
   */
  g_object_class_install_property (gobject_class, PROP_IS_SYMBOLIC,
                                   g_param_spec_boolean ("is-symbolic", NULL, NULL,
                                                        FALSE,
                                                        G_PARAM_READWRITE | G_PARAM_STATIC_NAME | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_DEPRECATED));

  g_object_class_install_property (gobject_class, PROP_SIZE,
                                   g_param_spec_int ("size", NULL, NULL,
                                                     0, G_MAXINT, 16,
                                                     G_PARAM_READWRITE | G_PARAM_STATIC_NAME | G_PARAM_EXPLICIT_NOTIFY));

  g_object_class_install_property (gobject_class, PROP_SCALE,
                                   g_param_spec_int ("scale", NULL, NULL,
                                                     0, G_MAXINT, 1,
                                                     G_PARAM_READWRITE | G_PARAM_STATIC_NAME | G_PARAM_EXPLICIT_NOTIFY));
}

/* }}} */
/* {{{ Private API */

void
sit_icon_paintable_load_in_thread (SitIconPaintable *self)
{
  g_mutex_lock (&self->texture_lock);
  icon_ensure_node__locked (self, TRUE);
  g_mutex_unlock (&self->texture_lock);
}

void
sit_icon_paintable_set_debug (SitIconPaintable *icon,
                              gboolean          allow_node,
                              gboolean          allow_recolor,
                              gboolean          allow_mask)
{
  icon->allow_node = allow_node;
  icon->allow_recolor = allow_recolor;
  icon->allow_mask = allow_mask;
}

void
sit_icon_paintable_set_icon_name (SitIconPaintable *icon,
                                  const char       *name)
{
  g_set_str (&icon->icon_name, name);
}

SitIconPaintable *
sit_icon_paintable_new_for_texture (SitTexture *texture,
                                    int         desired_size,
                                    int         desired_scale)
{
  SitIconPaintable *icon;

  icon = g_object_new (SIT_TYPE_ICON_PAINTABLE, NULL);
  icon->desired_size = desired_size;
  icon->desired_scale = desired_scale;
  icon->width = sit_texture_get_width (texture);
  icon->height = sit_texture_get_height (texture);
  icon->node = sit_texture_node_new (texture,
                                     &GRAPHENE_RECT_INIT (0, 0,
                                                          icon->width,
                                                          icon->height));

  return icon;
}

SitIconPaintable *
sit_icon_paintable_new_for_path (const char *path,
                                 gboolean    is_resource,
                                 int         desired_size,
                                 int         desired_scale)
{
  SitIconPaintable *icon;

  icon = g_object_new (SIT_TYPE_ICON_PAINTABLE, NULL);
  icon->desired_size = desired_size;
  icon->desired_scale = desired_scale;
  icon->filename = g_strdup (path);
  icon->is_resource = is_resource;
  icon->is_svg = g_str_has_suffix (icon->filename, ".svg");
  icon->is_symbolic = icon_uri_is_symbolic (icon->filename, -1);

  return icon;
}

SitIconPaintable *
sit_icon_paintable_new_for_loadable (GLoadableIcon *loadable,
                                     int            desired_size,
                                     int            desired_scale)
{
  SitIconPaintable *icon;

  icon = g_object_new (SIT_TYPE_ICON_PAINTABLE, NULL);
  icon->desired_size = desired_size;
  icon->desired_scale = desired_scale;
  icon->loadable = g_object_ref (loadable);

  return icon;
}

/* }}} */
/* {{{ Public API */

/**
 * sit_icon_paintable_new_for_file:
 * @file: a `GFile`
 * @size: desired icon size, in application pixels
 * @scale: the desired scale
 *
 * Creates a `SitIconPaintable` for a file with a given size and scale.
 *
 * The icon can then be rendered by using it as a `SitPaintable`.
 *
 * Returns: (transfer full): a `SitIconPaintable` containing
 *   for the icon. Unref with g_object_unref()
 */
SitIconPaintable *
sit_icon_paintable_new_for_file (GFile *file,
                                 int    size,
                                 int    scale)
{
  return g_object_new (SIT_TYPE_ICON_PAINTABLE,
                       "file", file,
                       "size", size,
                       "scale", scale,
                       NULL);
}

/**
 * sit_icon_paintable_is_symbolic: (get-property is-symbolic)
 * @self: an icon paintable
 *
 * Checks if the icon is symbolic or not.
 *
 * This currently uses only the file name and not the file contents
 * for determining this. This behaviour may change in the future.
 *
 * Returns: true if the icon is symbolic, false otherwise
 *
 * Deprecated: 4.20
 */
gboolean
sit_icon_paintable_is_symbolic (SitIconPaintable *icon)
{
  g_return_val_if_fail (SIT_IS_ICON_PAINTABLE (icon), FALSE);

  return icon->is_symbolic;
}

/**
 * sit_icon_paintable_get_icon_name:
 * @self: a `SitIconPaintable`
 *
 * Get the icon name being used for this icon.
 *
 * When an icon looked up in the icon theme was not available, the
 * icon theme may use fallback icons - either those specified to
 * sit_icon_theme_lookup_icon() or the always-available
 * "image-missing". The icon chosen is returned by this function.
 *
 * If the icon was created without an icon theme, this function
 * returns %NULL.
 *
 * Returns: (nullable) (type filename): the themed icon-name for the
 *   icon, or %NULL if its not a themed icon.
 *
 * Deprecated: 4.20
 */
const char *
sit_icon_paintable_get_icon_name (SitIconPaintable *icon)
{
  g_return_val_if_fail (icon != NULL, NULL);

  return icon->icon_name;
}

/**
 * sit_icon_paintable_get_file:
 * @self: a `SitIconPaintable`
 *
 * Gets the `GFile` that was used to load the icon.
 *
 * Returns %NULL if the icon was not loaded from a file.
 *
 * Returns: (nullable) (transfer full): the `GFile` for the icon
 */
GFile *
sit_icon_paintable_get_file (SitIconPaintable *icon)
{
  if (G_IS_FILE_ICON (icon->loadable))
    {
      return g_object_ref (g_file_icon_get_file (G_FILE_ICON (icon->loadable)));
    }
  else if (icon->filename)
    {
      if (icon->is_resource)
        return new_resource_file (icon->filename);
      else
        return g_file_new_for_path (icon->filename);
    }

  return NULL;
}

/* }}} */

/* vim:set foldmethod=marker: */

