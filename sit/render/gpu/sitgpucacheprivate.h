#pragma once

#include "sitgputypesprivate.h"

#include <graphene.h>

G_BEGIN_DECLS

#define SIT_TYPE_GPU_CACHE         (sit_gpu_cache_get_type ())
#define SIT_GPU_CACHE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GPU_CACHE, SitGpuCache))
#define SIT_GPU_CACHE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GPU_CACHE, SitGpuCacheClass))
#define SIT_IS_GPU_CACHE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GPU_CACHE))
#define SIT_IS_GPU_CACHE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GPU_CACHE))
#define SIT_GPU_CACHE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GPU_CACHE, SitGpuCacheClass))

typedef struct _SitGpuCacheClass SitGpuCacheClass;

struct _SitGpuCacheClass
{
  GObjectClass parent_class;
};

GType                   sit_gpu_cache_get_type                          (void) G_GNUC_CONST;

SitGpuCache *           sit_gpu_cache_new                               (SitGpuDevice           *device);

SitGpuDevice *          sit_gpu_cache_get_device                        (SitGpuCache            *self);
void                    sit_gpu_cache_set_time                          (SitGpuCache            *self,
                                                                         gint64                  timestamp);

gboolean                sit_gpu_cache_gc                                (SitGpuCache            *self,
                                                                         gint64                  cache_timeout,
                                                                         gint64                  timestamp);
gsize                   sit_gpu_cache_get_dead_textures                 (SitGpuCache            *self);
gsize                   sit_gpu_cache_get_dead_texture_pixels           (SitGpuCache            *self);
SitGpuImage *           sit_gpu_cache_get_atlas_image                   (SitGpuCache            *self);
SitGpuImage *           sit_gpu_cache_add_atlas_image                   (SitGpuCache            *self,
                                                                         gsize                   width,
                                                                         gsize                   height,
                                                                         gsize                  *out_x,
                                                                         gsize                  *out_y);
SitGpuCachePrivate *    sit_gpu_cache_get_private                       (SitGpuCache            *self);

SitGpuImage *           sit_gpu_cache_lookup_texture_image              (SitGpuCache            *self,
                                                                         SitTexture             *texture,
                                                                         SitColorState          *color_state);
void                    sit_gpu_cache_cache_texture_image               (SitGpuCache            *self,
                                                                         SitTexture             *texture,
                                                                         SitGpuImage            *image,
                                                                         SitColorState          *color_state);
SitGpuImage *           sit_gpu_cache_lookup_tile                       (SitGpuCache            *self,
                                                                         SitTexture             *texture,
                                                                         guint                   lod_level,
                                                                         SitScalingFilter        lod_filter,
                                                                         gsize                   tile_id,
                                                                         SitColorState         **out_color_state);
void                    sit_gpu_cache_cache_tile                        (SitGpuCache            *self,
                                                                         SitTexture             *texture,
                                                                         guint                   lod_level,
                                                                         SitScalingFilter        lod_filter,
                                                                         gsize                   tile_id,
                                                                         SitGpuImage            *image,
                                                                         SitColorState          *color_state);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuCache, g_object_unref)

G_END_DECLS
