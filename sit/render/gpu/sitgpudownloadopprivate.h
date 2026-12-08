#pragma once

#include "sitgpuopprivate.h"

G_BEGIN_DECLS

void                    sit_gpu_download_op                             (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *image,
                                                                         SitColorState                  *color_state,
                                                                         SitTexture                    **out_texture);
void                    sit_gpu_download_into_op                        (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *image,
                                                                         SitColorState                  *image_color_state,
                                                                         guchar                         *data,
                                                                         const SitMemoryLayout          *layout,
                                                                         SitColorState                  *color_state);

G_END_DECLS

