#pragma once

#include "sitgputypesprivate.h"
#include "sitrendertypes.h"

G_BEGIN_DECLS

void                    sit_gpu_node_processor_process                  (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *target,
                                                                         SitColorState                  *target_color_state,
                                                                         cairo_region_t                 *clip,
                                                                         SitRenderNode                  *node,
                                                                         const graphene_rect_t          *viewport,
                                                                         SitRenderPassType               pass_type);
SitGpuImage *           sit_gpu_node_processor_convert_image            (SitGpuFrame                    *frame,
                                                                         SitMemoryFormat                 target_format,
                                                                         SitColorState                  *target_color_state,
                                                                         SitGpuImage                    *image,
                                                                         SitColorState                  *image_color_state);

G_END_DECLS
