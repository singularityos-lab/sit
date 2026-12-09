#pragma once

#include "sitgputypesprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_GPU_BUFFER         (sit_gpu_buffer_get_type ())
#define SIT_GPU_BUFFER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GPU_BUFFER, SitGpuBuffer))
#define SIT_GPU_BUFFER_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GPU_BUFFER, SitGpuBufferClass))
#define SIT_IS_GPU_BUFFER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GPU_BUFFER))
#define SIT_IS_GPU_BUFFER_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GPU_BUFFER))
#define SIT_GPU_BUFFER_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GPU_BUFFER, SitGpuBufferClass))

typedef struct _SitGpuBufferClass SitGpuBufferClass;

struct _SitGpuBuffer
{
  GObject parent_instance;
};

struct _SitGpuBufferClass
{
  GObjectClass parent_class;

  guchar *              (* map)                                         (SitGpuBuffer           *self);
  void                  (* unmap)                                       (SitGpuBuffer           *self,
                                                                         gsize                   used);
};

GType                   sit_gpu_buffer_get_type                         (void) G_GNUC_CONST;

void                    sit_gpu_buffer_setup                            (SitGpuBuffer           *self,
                                                                         gsize                   size);

gsize                   sit_gpu_buffer_get_size                         (SitGpuBuffer           *self);

guchar *                sit_gpu_buffer_map                              (SitGpuBuffer           *self);
void                    sit_gpu_buffer_unmap                            (SitGpuBuffer           *self,
                                                                         gsize                   used);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuBuffer, g_object_unref)

G_END_DECLS
