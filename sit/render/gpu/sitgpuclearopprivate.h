#pragma once

#include "sitgputypesprivate.h"
#include "sitgpucolorstatesprivate.h"

G_BEGIN_DECLS

void                    sit_gpu_clear_op                                (SitGpuFrame                    *frame,
                                                                         const cairo_rectangle_int_t    *rect,
                                                                         const float                     color[4]);


G_END_DECLS

