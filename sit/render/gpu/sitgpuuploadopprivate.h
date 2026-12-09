#pragma once

#include "sitgpuopprivate.h"

#include "sitrendertypes.h"

G_BEGIN_DECLS

typedef void            (* SitGpuCairoFunc)                             (gpointer                        user_data,
                                                                         cairo_t                        *cr);
typedef void            (* SitGpuCairoPrintFunc)                        (gpointer                        user_data,
                                                                         GString                        *string);

SitGpuImage *           sit_gpu_upload_texture_op_try                   (SitGpuFrame                    *frame,
                                                                         gboolean                        with_mipmap,
                                                                         guint                           lod_level,
                                                                         SitScalingFilter                lod_filter,
                                                                         SitTexture                     *texture);

SitGpuImage *           sit_gpu_upload_cairo_op                         (SitGpuFrame                    *frame,
                                                                         const graphene_vec2_t          *scale,
                                                                         const graphene_rect_t          *viewport,
                                                                         SitGpuCairoFunc                 func,
                                                                         gpointer                        user_data,
                                                                         GDestroyNotify                  user_destroy);

void                    sit_gpu_upload_cairo_into_op                    (SitGpuFrame                    *frame,
                                                                         SitGpuImage                    *image,
                                                                         const cairo_rectangle_int_t    *area,
                                                                         const graphene_rect_t          *viewport,
                                                                         SitGpuCairoFunc                 func,
                                                                         SitGpuCairoPrintFunc            print_func,
                                                                         gpointer                        user_data,
                                                                         GDestroyNotify                  user_destroy);


G_END_DECLS

