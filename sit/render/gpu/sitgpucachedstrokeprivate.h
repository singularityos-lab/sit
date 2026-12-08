#pragma once

#include "sitgpucachedprivate.h"

#include "sit/render/sitpath.h"
#include "sit/render/sitstroke.h"

#include <graphene.h>

G_BEGIN_DECLS

void                    sit_gpu_cached_stroke_init_cache                (SitGpuCache            *cache);
void                    sit_gpu_cached_stroke_finish_cache              (SitGpuCache            *cache);

SitGpuImage *           sit_gpu_cached_stroke_lookup                    (SitGpuCache            *self,
                                                                         SitGpuFrame            *frame,
                                                                         const graphene_vec2_t  *scale,
                                                                         const graphene_rect_t  *bounds,
                                                                         SitPath                *path,
                                                                         const SitStroke        *stroke,
                                                                         graphene_rect_t        *rect);


G_END_DECLS
