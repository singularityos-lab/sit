#pragma once

#include "sitgputypesprivate.h"

G_BEGIN_DECLS

#define SIT_GPU_DEVICE_DEFAULT_TILE_SIZE 1024

#define SIT_TYPE_GPU_DEVICE         (sit_gpu_device_get_type ())
#define SIT_GPU_DEVICE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GPU_DEVICE, SitGpuDevice))
#define SIT_GPU_DEVICE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GPU_DEVICE, SitGpuDeviceClass))
#define SIT_IS_GPU_DEVICE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GPU_DEVICE))
#define SIT_IS_GPU_DEVICE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GPU_DEVICE))
#define SIT_GPU_DEVICE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GPU_DEVICE, SitGpuDeviceClass))

typedef struct _SitGpuDeviceClass SitGpuDeviceClass;

struct _SitGpuDevice
{
  GObject parent_instance;
};

struct _SitGpuDeviceClass
{
  GObjectClass parent_class;

  SitGpuImage *         (* create_offscreen_image)                      (SitGpuDevice           *self,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         format,
                                                                         gboolean                is_srgb,
                                                                         gsize                   width,
                                                                         gsize                   height);
  SitGpuImage *         (* create_atlas_image)                          (SitGpuDevice           *self,
                                                                         gsize                   width,
                                                                         gsize                   height);
  SitGpuImage *         (* create_upload_image)                         (SitGpuDevice           *self,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         format,
                                                                         SitGpuConversion        conv,
                                                                         gsize                   width,
                                                                         gsize                   height);
  SitGpuImage *         (* create_download_image)                       (SitGpuDevice           *self,
                                                                         SitMemoryDepth          depth,
                                                                         gsize                   width,
                                                                         gsize                   height);
  void                  (* make_current)                                (SitGpuDevice           *self);

};

GType                   sit_gpu_device_get_type                         (void) G_GNUC_CONST;

void                    sit_gpu_device_setup                            (SitGpuDevice           *self,
                                                                         SitDisplay             *display,
                                                                         gsize                   max_image_size,
                                                                         gsize                   tile_size,
                                                                         gsize                   globals_alignment);
void                    sit_gpu_device_maybe_gc                         (SitGpuDevice           *self);
void                    sit_gpu_device_queue_gc                         (SitGpuDevice           *self);
SitDisplay *            sit_gpu_device_get_display                      (SitGpuDevice           *self);
SitGpuCache *           sit_gpu_device_get_cache                        (SitGpuDevice           *self);
gsize                   sit_gpu_device_get_max_image_size               (SitGpuDevice           *self);
gsize                   sit_gpu_device_get_tile_size                    (SitGpuDevice           *self);
gsize                   sit_gpu_device_get_globals_aligned_size         (SitGpuDevice           *self);

SitGpuImage *           sit_gpu_device_create_offscreen_image           (SitGpuDevice           *self,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         format,
                                                                         gboolean                is_srgb,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_gpu_device_create_atlas_image               (SitGpuDevice           *self,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_gpu_device_create_upload_image              (SitGpuDevice           *self,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         format,
                                                                         SitGpuConversion        conv,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_gpu_device_create_download_image            (SitGpuDevice           *self,
                                                                         SitMemoryDepth          depth,
                                                                         gsize                   width,
                                                                         gsize                   height);
void                    sit_gpu_device_make_current                     (SitGpuDevice           *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuDevice, g_object_unref)

G_END_DECLS
