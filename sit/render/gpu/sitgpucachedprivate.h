#pragma once

#include "sitgputypesprivate.h"

G_BEGIN_DECLS

typedef struct _SitGpuCached SitGpuCached;
typedef struct _SitGpuCachedClass SitGpuCachedClass;
typedef struct _SitGpuCachedAtlas SitGpuCachedAtlas;

struct _SitGpuCachedClass
{
  gsize size;
  const char *name;

  void                  (* free)                        (SitGpuCached           *cached);
  gboolean              (* should_collect)              (SitGpuCached           *cached,
                                                         gint64                  cache_timeout,
                                                         gint64                  timestamp);
};

struct _SitGpuCached
{
  const SitGpuCachedClass *class;

  SitGpuCache *cache;
  SitGpuCachedAtlas *atlas;
  SitGpuCached *next;
  SitGpuCached *prev;

  gint64 timestamp;
  gboolean stale;
  guint pixels;   /* For glyphs and textures, pixels. For atlases, alive pixels */
};

struct _SitGpuCachePrivate
{
  GHashTable *glyph_cache;
  GHashTable *fill_cache;
  GHashTable *stroke_cache;

  /* Vulkan-specific */
  GHashTable *ycbcr_cache;
};

gpointer                sit_gpu_cached_new                              (SitGpuCache                    *cache,
                                                                         const SitGpuCachedClass        *class);
gpointer                sit_gpu_cached_new_from_current_atlas           (SitGpuCache                    *cache,
                                                                         const SitGpuCachedClass        *class);

void                    sit_gpu_cached_use                              (SitGpuCached                   *cached);

static inline gboolean
sit_gpu_cached_is_old (SitGpuCached *cached,
                       gint64        cache_timeout,
                       gint64        timestamp)
{
  if (cache_timeout < 0)
    return -1;
  else
    return timestamp - cached->timestamp > cache_timeout;
}

static inline void
sit_gpu_cached_set_stale (SitGpuCached *cached,
                          gboolean      stale)
{
  if (cached->stale == stale)
    return;

  cached->stale = stale;

  if (cached->atlas)
    {
      if (stale)
        ((SitGpuCached *) cached->atlas)->pixels -= cached->pixels;
      else
        ((SitGpuCached *) cached->atlas)->pixels += cached->pixels;
    }
}


G_END_DECLS
