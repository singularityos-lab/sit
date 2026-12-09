#pragma once

#include "sitgputypesprivate.h"

#include <graphene.h>

G_BEGIN_DECLS

#define SIT_TYPE_GPU_IMAGE         (sit_gpu_image_get_type ())
#define SIT_GPU_IMAGE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GPU_IMAGE, SitGpuImage))
#define SIT_GPU_IMAGE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GPU_IMAGE, SitGpuImageClass))
#define SIT_IS_GPU_IMAGE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GPU_IMAGE))
#define SIT_IS_GPU_IMAGE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GPU_IMAGE))
#define SIT_GPU_IMAGE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GPU_IMAGE, SitGpuImageClass))

typedef struct _SitGpuImageClass SitGpuImageClass;

struct _SitGpuImage
{
  GObject parent_instance;
};

struct _SitGpuImageClass
{
  GObjectClass parent_class;

  void                  (* get_projection_matrix)                       (SitGpuImage            *self,
                                                                         graphene_matrix_t      *out_projection);
};

GType                   sit_gpu_image_get_type                          (void) G_GNUC_CONST;

void                    sit_gpu_image_setup                             (SitGpuImage            *self,
                                                                         SitGpuImageFlags        flags,
                                                                         SitGpuConversion        conversion,
                                                                         SitShaderOp             shader_op,
                                                                         SitMemoryFormat         format,
                                                                         gsize                   width,
                                                                         gsize                   height);
void                    sit_gpu_image_toggle_ref_texture                (SitGpuImage            *self,
                                                                         SitTexture             *texture);

SitMemoryFormat         sit_gpu_image_get_format                        (SitGpuImage            *self);
gsize                   sit_gpu_image_get_width                         (SitGpuImage            *self);
gsize                   sit_gpu_image_get_height                        (SitGpuImage            *self);
SitGpuImageFlags        sit_gpu_image_get_flags                         (SitGpuImage            *self);
void                    sit_gpu_image_set_flags                         (SitGpuImage            *self,
                                                                         SitGpuImageFlags        flags);
SitGpuConversion        sit_gpu_image_get_conversion                    (SitGpuImage            *self);
SitShaderOp             sit_gpu_image_get_shader_op                     (SitGpuImage            *self);

void                    sit_gpu_image_get_projection_matrix             (SitGpuImage            *self,
                                                                         graphene_matrix_t      *out_projection);

gboolean                sit_gpu_image_supports_sampler                  (SitGpuImage            *self,
                                                                         SitGpuSampler           sampler);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuImage, g_object_unref)

G_END_DECLS
