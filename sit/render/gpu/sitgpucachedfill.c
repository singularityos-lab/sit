#include "config.h"

#include "sitgpucachedfillprivate.h"

#include "sitgpucacheprivate.h"
#include "sitgpucachedprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpuuploadopprivate.h"
#include "sitgpuutilsprivate.h"
#include "sitgpuimageprivate.h"
#include "sitpathprivate.h"
#include "sitrectprivate.h"

#include "sit/display/sitcolorstateprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sit/display/sitcairoprivate.h"

#include "sit/render/sitrenderprivate.h"

#define SUBPIXEL_SCALE_X 32
#define SUBPIXEL_SCALE_Y 32

typedef struct _SitGpuCachedFill SitGpuCachedFill;

struct _SitGpuCachedFill
{
  SitGpuCached parent;

  SitPath *path;
  SitFillRule fill_rule;
  float sx, sy;

  /* Subpixel position of the path bounds wrt to device grid */
  guint fx, fy;

  SitGpuImage *image;
  graphene_point_t image_offset;
};

static void
sit_gpu_cached_fill_free (SitGpuCached *cached)
{
  SitGpuCachedFill *self = (SitGpuCachedFill *) cached;
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cached->cache);

  g_hash_table_remove (priv->fill_cache, self);

  sit_path_unref (self->path);
  g_object_unref (self->image);

  g_free (self);
}

static gboolean
sit_gpu_cached_fill_should_collect (SitGpuCached *cached,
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

  /* Fills are only collected when their atlas is freed */
  return FALSE;
}

static guint
sit_gpu_cached_fill_hash (gconstpointer data)
{
  const SitGpuCachedFill *self = data;

  return GPOINTER_TO_UINT (self->path) ^
         (self->fill_rule) << 28 ^
         (((guint) (self->sx * 16)) << 16) ^
         ((guint) (self->sy * 16) << 8) ^
         (self->fx << 4) ^
         self->fy;
}

static gboolean
sit_gpu_cached_fill_equal (gconstpointer v1,
                           gconstpointer v2)
{
  const SitGpuCachedFill *fill1 = v1;
  const SitGpuCachedFill *fill2 = v2;

  return fill1->fx == fill2->fx &&
         fill1->fy == fill2->fy &&
         fill1->path == fill2->path &&
         fill1->fill_rule == fill2->fill_rule &&
         fill1->sx == fill2->sx &&
         fill1->sy == fill2->sy;
}

static const SitGpuCachedClass SIT_GPU_CACHED_FILL_CLASS =
{
  sizeof (SitGpuCachedFill),
  "Fill",
  sit_gpu_cached_fill_free,
  sit_gpu_cached_fill_should_collect
};

typedef struct _FillData FillData;
struct _FillData
{
  SitPath *path;
  SitFillRule fill_rule;
};

static void
fill_data_free (gpointer data)
{
  FillData *fill = data;

  sit_path_unref (fill->path);
  g_free (fill);
}

static void
fill_path (gpointer  data,
           cairo_t  *cr)
{
  FillData *fill = data;

  cairo_set_source_rgba (cr, 1, 1, 1, 1);

  sit_cairo_set_fill_rule (cr, fill->fill_rule);
  sit_path_to_cairo (fill->path, cr);
  cairo_fill (cr);
}

static void
fill_path_print (gpointer  data,
                 GString  *string)
{
  FillData *fill = data;
  char *str;

  str = sit_path_to_string (fill->path);
  g_string_append_printf (string, "fill %s %.*s%s",
                          fill->fill_rule == SIT_FILL_RULE_WINDING ? "★" : "✫",
                          20, str, strlen (str) > 20 ? "…" : "");
  g_free (str);
}

static gsize
mod_subpixel (float  pos,
              float  scale,
              gsize  subpixel_scale,
              float *delta)
{
  scale *= subpixel_scale;
  pos = fmod (scale * pos, subpixel_scale);
  *delta = (ceil (pos) - pos) / scale;
  if (pos > 0.0)
    return subpixel_scale - (gsize) ceil (pos);
  else
    return (gsize) - ceil (pos);
}

SitGpuImage *
sit_gpu_cached_fill_lookup (SitGpuCache           *self,
                            SitGpuFrame           *frame,
                            const graphene_vec2_t *scale,
                            const graphene_rect_t *bounds,
                            SitPath               *path,
                            SitFillRule            fill_rule,
                            graphene_rect_t       *out_rect)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (self);
  float sx = graphene_vec2_get_x (scale);
  float sy = graphene_vec2_get_y (scale);
  float dx, dy;
  SitGpuCachedFill *cache;
  gsize fx, fy, atlas_x, atlas_y, padding, image_width, image_height;
  SitGpuImage *image = NULL;
  graphene_rect_t viewport;

  fx = mod_subpixel (bounds->origin.x, sx, SUBPIXEL_SCALE_X, &dx);
  fy = mod_subpixel (bounds->origin.y, sy, SUBPIXEL_SCALE_Y, &dy);

  cache = g_hash_table_lookup (priv->fill_cache,
                               &(SitGpuCachedFill) {
                                 .path = path,
                                 .fill_rule = fill_rule,
                                 .sx = sx,
                                 .sy = sy,
                                 .fx = fx,
                                 .fy = fy,
                               });
  if (cache)
    {
      sit_gpu_cached_use ((SitGpuCached *) cache);

      graphene_rect_init (out_rect,
                          cache->image_offset.x - dx,
                          cache->image_offset.y - dy,
                          sit_gpu_image_get_width (cache->image) / sx,
                          sit_gpu_image_get_height (cache->image) / sy);

      return g_object_ref (cache->image);
    }

  if (!sit_path_get_bounds (path, &viewport) ||
      !sit_rect_snap_to_grid (&viewport,
                              scale,
                              &GRAPHENE_POINT_INIT ((float) fx / (sx * SUBPIXEL_SCALE_X), 
                                                    (float) fy / (sy * SUBPIXEL_SCALE_Y)),
                              &viewport))
    return NULL;

  padding = 1;
  /* Should already be integers because of snap_to_grid() above, but round just to be sure */
  image_width = round (sx * viewport.size.width);
  image_height = round (sy * viewport.size.height);

  image = sit_gpu_cache_add_atlas_image (self,
                                         image_width + 2 * padding,
                                         image_height + 2 * padding,
                                         &atlas_x,
                                         &atlas_y);

  if (image)
    {
      g_object_ref (image);
      cache = sit_gpu_cached_new_from_current_atlas (self, &SIT_GPU_CACHED_FILL_CLASS);
      cache->path = sit_path_ref (path);
      cache->fill_rule = fill_rule;
      cache->sx = sx;
      cache->sy = sy;
      cache->fx = fx;
      cache->fy = fy;
      cache->image = g_object_ref (image);
      graphene_rect_inset (&viewport, padding / -sx, padding / -sy);
      cache->image_offset = GRAPHENE_POINT_INIT (viewport.origin.x - atlas_x / sx,
                                                 viewport.origin.y - atlas_y / sy);
      ((SitGpuCached *) cache)->pixels = (image_width + 2 * padding) * (image_height + 2 * padding);

      g_hash_table_insert (priv->fill_cache, cache, cache);
      sit_gpu_cached_use ((SitGpuCached *) cache);
    }
  else
    {
      /* If the unclipped path is too large to fit in the atlas,
       * we give up on caching. We still need to return a mask,
       * but we'll use the clipped bounds that we were given.
       * We'll also assume those are grid aligned.
       */
      viewport = *bounds;
      padding = 0;
      atlas_x = 0;
      atlas_y = 0;
      image_width = ceil (sx * viewport.size.width);
      image_height = ceil (sy * viewport.size.height);

      image = sit_gpu_device_create_upload_image (sit_gpu_cache_get_device (self),
                                                  FALSE,
                                                  SIT_MEMORY_DEFAULT,
                                                  sit_gpu_color_state_get_conversion (SIT_COLOR_STATE_SRGB),
                                                  image_width,
                                                  image_height);
      if (image == NULL)
        return NULL;
    }

  sit_gpu_upload_cairo_into_op (frame,
                                image,
                                &(cairo_rectangle_int_t) {
                                  .x = atlas_x,
                                  .y = atlas_y,
                                  .width = image_width + 2 * padding,
                                  .height = image_height + 2 * padding
                                },
                                &viewport,
                                fill_path,
                                fill_path_print,
                                g_memdup2 (&(FillData) {
                                  .path = sit_path_ref (path),
                                  .fill_rule = fill_rule,
                                }, sizeof (FillData)),
                                (GDestroyNotify) fill_data_free);

  graphene_rect_init (out_rect,
                      viewport.origin.x - atlas_x / sx - dx,
                      viewport.origin.y - atlas_y / sy - dy,
                      sit_gpu_image_get_width (image) / sx,
                      sit_gpu_image_get_height (image) / sy);

  return image;
}

void
sit_gpu_cached_fill_init_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  priv->fill_cache = g_hash_table_new (sit_gpu_cached_fill_hash,
                                       sit_gpu_cached_fill_equal);
}

void
sit_gpu_cached_fill_finish_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  g_hash_table_unref (priv->fill_cache);
}
