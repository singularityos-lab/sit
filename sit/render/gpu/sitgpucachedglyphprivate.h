#pragma once

#include "sitgpucachedprivate.h"

#include <graphene.h>

G_BEGIN_DECLS

typedef enum
{
  SIT_GPU_GLYPH_X_OFFSET_1 = 0x1,
  SIT_GPU_GLYPH_X_OFFSET_2 = 0x2,
  SIT_GPU_GLYPH_X_OFFSET_3 = 0x3,
  SIT_GPU_GLYPH_Y_OFFSET_1 = 0x4,
  SIT_GPU_GLYPH_Y_OFFSET_2 = 0x8,
  SIT_GPU_GLYPH_Y_OFFSET_3 = 0xC
} SitGpuGlyphLookupFlags;

void                    sit_gpu_cached_glyph_init_cache                 (SitGpuCache            *cache);
void                    sit_gpu_cached_glyph_finish_cache               (SitGpuCache            *cache);

SitGpuImage *           sit_gpu_cached_glyph_lookup                     (SitGpuCache            *self,
                                                                         SitGpuFrame            *frame,
                                                                         PangoFont              *font,
                                                                         PangoGlyph              glyph,
                                                                         SitGpuGlyphLookupFlags  flags,
                                                                         float                   scale,
                                                                         graphene_rect_t        *out_bounds,
                                                                         graphene_point_t       *out_origin);


G_END_DECLS
