#pragma once

#include "sitgpucachedprivate.h"

#include "sit/render/sitpath.h"

#include <graphene.h>

G_BEGIN_DECLS

void                    sit_gpu_cached_fill_init_cache                  (SitGpuCache            *cache);
void                    sit_gpu_cached_fill_finish_cache                (SitGpuCache            *cache);

SitGpuImage *           sit_gpu_cached_fill_lookup                      (SitGpuCache            *self,
                                                                         SitGpuFrame            *frame,
                                                                         const graphene_vec2_t  *scale,
                                                                         const graphene_rect_t  *bounds,
                                                                         SitPath                *path,
                                                                         SitFillRule             fill_rule,
                                                                         graphene_rect_t        *rect);


G_END_DECLS
