#include "config.h"

#include "sitgpucachedglyphprivate.h"

#include "sitgpucacheprivate.h"
#include "sitgpucachedprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpuuploadopprivate.h"

#include "sit/render/sitrenderprivate.h"

typedef struct _SitGpuCachedGlyph SitGpuCachedGlyph;

struct _SitGpuCachedGlyph
{
  SitGpuCached parent;

  PangoFont *font;
  PangoGlyph glyph;
  SitGpuGlyphLookupFlags flags;
  float scale;

  SitGpuImage *image;
  graphene_rect_t bounds;
  graphene_point_t origin;
};

static void
sit_gpu_cached_glyph_free (SitGpuCached *cached)
{
  SitGpuCachedGlyph *self = (SitGpuCachedGlyph *) cached;
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cached->cache);

  g_hash_table_remove (priv->glyph_cache, self);

  g_object_unref (self->font);
  g_object_unref (self->image);

  g_free (self);
}

static gboolean
sit_gpu_cached_glyph_should_collect (SitGpuCached *cached,
                                     gint64        cache_timeout,
                                     gint64        timestamp)
{
  if (sit_gpu_cached_is_old (cached, cache_timeout, timestamp))
    {
      if (cached->atlas)
        sit_gpu_cached_set_stale (cached, TRUE);
      else
        return TRUE;
    }

  /* Glyphs are only collected when their atlas is freed */
  return FALSE;
}

static guint
sit_gpu_cached_glyph_hash (gconstpointer data)
{
  const SitGpuCachedGlyph *glyph = data;

  return GPOINTER_TO_UINT (glyph->font) ^
         glyph->glyph ^
         (glyph->flags << 24) ^
         ((guint) glyph->scale * PANGO_SCALE);
}

static gboolean
sit_gpu_cached_glyph_equal (gconstpointer v1,
                            gconstpointer v2)
{
  const SitGpuCachedGlyph *glyph1 = v1;
  const SitGpuCachedGlyph *glyph2 = v2;

  return glyph1->font == glyph2->font
      && glyph1->glyph == glyph2->glyph
      && glyph1->flags == glyph2->flags
      && glyph1->scale == glyph2->scale;
}

static const SitGpuCachedClass SIT_GPU_CACHED_GLYPH_CLASS =
{
  sizeof (SitGpuCachedGlyph),
  "Glyph",
  sit_gpu_cached_glyph_free,
  sit_gpu_cached_glyph_should_collect
};

typedef struct
{
  PangoFont *font;
  PangoGlyph glyph;
} DrawGlyph;

static void
draw_glyph_free (gpointer data)
{
  DrawGlyph *dg = (DrawGlyph *) data;

  g_object_unref (dg->font);
  g_free (dg);
}

static void
draw_glyph (gpointer  data,
            cairo_t  *cr)
{
  DrawGlyph *dg = (DrawGlyph *) data;
  PangoRectangle ink_rect = { 0, };

  /* Draw glyph */
  cairo_set_source_rgba (cr, 1, 1, 1, 1);

  /* The pango code for drawing hex boxes uses the glyph width */
  if (dg->glyph & PANGO_GLYPH_UNKNOWN_FLAG)
    pango_font_get_glyph_extents (dg->font, dg->glyph, &ink_rect, NULL);

  pango_cairo_show_glyph_string (cr,
                                 dg->font,
                                 &(PangoGlyphString) {
                                     .num_glyphs = 1,
                                     .glyphs = (PangoGlyphInfo[1]) { {
                                         .glyph = dg->glyph,
                                         .geometry = {
                                           .width = ink_rect.width,
                                         }
                                     } }
                                 });
}

static void
draw_glyph_print (gpointer  data,
                  GString  *string)
{
  DrawGlyph *dg = (DrawGlyph *) data;
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_describe_with_absolute_size (dg->font);
  str = pango_font_description_to_string (desc);

  g_string_append_printf (string, "glyph %u font %s", dg->glyph, str);

  g_free (str);
  pango_font_description_free (desc);
}

SitGpuImage *
sit_gpu_cached_glyph_lookup (SitGpuCache            *self,
                             SitGpuFrame            *frame,
                             PangoFont              *font,
                             PangoGlyph              glyph,
                             SitGpuGlyphLookupFlags  flags,
                             float                   scale,
                             graphene_rect_t        *out_bounds,
                             graphene_point_t       *out_origin)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (self);
  SitGpuCachedGlyph lookup = {
    .font = font,
    .glyph = glyph,
    .flags = flags,
    .scale = scale
  };
  SitGpuCachedGlyph *cache;
  PangoRectangle ink_rect;
  graphene_rect_t rect;
  graphene_point_t origin;
  SitGpuImage *image;
  gsize atlas_x, atlas_y, padding;
  float subpixel_x, subpixel_y;
  PangoFont *scaled_font;

  cache = g_hash_table_lookup (priv->glyph_cache, &lookup);
  if (cache)
    {
      sit_gpu_cached_use ((SitGpuCached *) cache);

      *out_bounds = cache->bounds;
      *out_origin = cache->origin;
      return cache->image;
    }

  scaled_font = sit_reload_font (font, scale, CAIRO_HINT_METRICS_DEFAULT, CAIRO_HINT_STYLE_DEFAULT, CAIRO_ANTIALIAS_DEFAULT);

  subpixel_x = (flags & 3) / 4.f;
  subpixel_y = ((flags >> 2) & 3) / 4.f;
  pango_font_get_glyph_extents (scaled_font, glyph, &ink_rect, NULL);
  origin.x = floor (ink_rect.x * 1.0 / PANGO_SCALE + subpixel_x);
  origin.y = floor (ink_rect.y * 1.0 / PANGO_SCALE + subpixel_y);
  rect.size.width = ceil ((ink_rect.x + ink_rect.width) * 1.0 / PANGO_SCALE + subpixel_x) - origin.x;
  rect.size.height = ceil ((ink_rect.y + ink_rect.height) * 1.0 / PANGO_SCALE + subpixel_y) - origin.y;
  padding = 1;

  image = sit_gpu_cache_add_atlas_image (self,
                                         rect.size.width + 2 * padding, rect.size.height + 2 * padding,
                                         &atlas_x, &atlas_y);
  if (image)
    {
      g_object_ref (image);
      rect.origin.x = atlas_x + padding;
      rect.origin.y = atlas_y + padding;
      cache = sit_gpu_cached_new_from_current_atlas (self, &SIT_GPU_CACHED_GLYPH_CLASS);
    }
  else
    {
      image = sit_gpu_device_create_upload_image (sit_gpu_cache_get_device (self), FALSE, SIT_MEMORY_DEFAULT, FALSE, rect.size.width, rect.size.height),
      rect.origin.x = 0;
      rect.origin.y = 0;
      padding = 0;
      cache = sit_gpu_cached_new (self, &SIT_GPU_CACHED_GLYPH_CLASS);
    }

  cache->font = g_object_ref (font);
  cache->glyph = glyph;
  cache->flags = flags;
  cache->scale = scale;
  cache->bounds = rect;
  cache->image = image;
  cache->origin = GRAPHENE_POINT_INIT (- origin.x + subpixel_x,
                                       - origin.y + subpixel_y);
  ((SitGpuCached *) cache)->pixels = (rect.size.width + 2 * padding) * (rect.size.height + 2 * padding);

  sit_gpu_upload_cairo_into_op (frame,
                                cache->image,
                                &(cairo_rectangle_int_t) {
                                  .x = rect.origin.x - padding,
                                  .y = rect.origin.y - padding,
                                  .width = rect.size.width + 2 * padding,
                                  .height = rect.size.height + 2 * padding,
                                },
                                &GRAPHENE_RECT_INIT (- cache->origin.x - padding,
                                                     - cache->origin.y - padding,
                                                     rect.size.width + 2 * padding,
                                                     rect.size.height + 2 * padding),
                                draw_glyph,
                                draw_glyph_print,
                                g_memdup2 (&(DrawGlyph) {
                                  .font = g_object_ref (scaled_font),
                                  .glyph = glyph
                                }, sizeof (DrawGlyph)),
                                draw_glyph_free);

  g_hash_table_insert (priv->glyph_cache, cache, cache);
  sit_gpu_cached_use ((SitGpuCached *) cache);

  *out_bounds = cache->bounds;
  *out_origin = cache->origin;

  g_object_unref (scaled_font);

  return cache->image;
}

void
sit_gpu_cached_glyph_init_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  priv->glyph_cache = g_hash_table_new (sit_gpu_cached_glyph_hash,
                                        sit_gpu_cached_glyph_equal);
}

void
sit_gpu_cached_glyph_finish_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  g_hash_table_unref (priv->glyph_cache);
}
