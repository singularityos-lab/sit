#pragma once

#include "sitgputypesprivate.h"

#include "sitrendertypes.h"

#include <graphene.h>

G_BEGIN_DECLS

void                    sit_gpu_render_pass_begin_op                    (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *image,
                                                                         const cairo_rectangle_int_t    *area,
                                                                         SitGpuLoadOp                    load_op,
                                                                         float                           clear_color[4],
                                                                         SitRenderPassType               pass_type);
void                    sit_gpu_render_pass_end_op                      (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *image,
                                                                         SitRenderPassType               pass_type);

G_END_DECLS

