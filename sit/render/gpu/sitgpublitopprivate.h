#pragma once

#include "sitgpuopprivate.h"

G_BEGIN_DECLS

typedef enum {
  SIT_GPU_BLIT_NEAREST,
  SIT_GPU_BLIT_LINEAR
} SitGpuBlitFilter;

void                    sit_gpu_blit_op                                 (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *src_image,
                                                                         SitGpuImage                    *dest_image,
                                                                         const cairo_rectangle_int_t    *src_rect,
                                                                         const cairo_rectangle_int_t    *dest_rect,
                                                                         SitGpuBlitFilter                filter);

G_END_DECLS

