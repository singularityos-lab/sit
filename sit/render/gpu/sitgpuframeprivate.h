#pragma once

#include "sitgpurenderer.h"
#include "sitgputypesprivate.h"

#include "sitdebugnodeprivate.h" /* SitDebugProfile */

G_BEGIN_DECLS

#define SIT_TYPE_GPU_FRAME         (sit_gpu_frame_get_type ())
#define SIT_GPU_FRAME(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GPU_FRAME, SitGpuFrame))
#define SIT_GPU_FRAME_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GPU_FRAME, SitGpuFrameClass))
#define SIT_IS_GPU_FRAME(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GPU_FRAME))
#define SIT_IS_GPU_FRAME_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GPU_FRAME))
#define SIT_GPU_FRAME_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GPU_FRAME, SitGpuFrameClass))

typedef struct _SitGpuFrameClass SitGpuFrameClass;

struct _SitGpuFrame
{
  GObject parent_instance;
};

struct _SitGpuFrameClass
{
  GObjectClass parent_class;

  gboolean              (* is_busy)                                     (SitGpuFrame            *self);
  void                  (* wait)                                        (SitGpuFrame            *self);
  void                  (* setup)                                       (SitGpuFrame            *self);
  void                  (* cleanup)                                     (SitGpuFrame            *self);
  void                  (* begin)                                       (SitGpuFrame            *self,
                                                                         SitDrawContext         *context,
                                                                         SitMemoryDepth          depth,
                                                                         const cairo_region_t   *region,
                                                                         const graphene_rect_t  *opaque);
  void                  (* end)                                         (SitGpuFrame            *self,
                                                                         SitDrawContext         *context);
  void                  (* sync)                                        (SitGpuFrame            *self);
  SitGpuImage *         (* upload_texture)                              (SitGpuFrame            *self,
                                                                         gboolean                with_mipmap,
                                                                         SitTexture             *texture);
  SitGpuBuffer *        (* create_vertex_buffer)                        (SitGpuFrame            *self,
                                                                         gsize                   size);
  SitGpuBuffer *        (* create_globals_buffer)                       (SitGpuFrame            *self,
                                                                         gsize                   size);
  SitGpuBuffer *        (* create_storage_buffer)                       (SitGpuFrame            *self,
                                                                         gsize                   size);
  void                  (* write_texture_vertex_data)                   (SitGpuFrame            *self,
                                                                         guchar                 *data,
                                                                         SitGpuImage           **images,
                                                                         SitGpuSampler          *samplers,
                                                                         gsize                   n_images);
  void                  (* submit)                                      (SitGpuFrame            *self,
                                                                         SitRenderPassType       pass_type,
                                                                         SitGpuBuffer           *vertex_buffer,
                                                                         SitGpuBuffer           *globals_buffer,
                                                                         SitGpuOp               *op);
  gpointer              (* alloc_op)                                    (SitGpuFrame            *self,
                                                                         const SitGpuOpClass    *op_class);
  void                  (* start_node)                                  (SitGpuFrame            *self,
                                                                         SitRenderNode          *node,
                                                                         gsize                   pos);
  void                  (* end_node)                                    (SitGpuFrame            *self);
  SitDebugProfile *     (* get_profile)                                 (SitGpuFrame            *self);
};

GType                   sit_gpu_frame_get_type                          (void) G_GNUC_CONST;


void                    sit_gpu_frame_setup                             (SitGpuFrame            *self,
                                                                         SitGpuRenderer         *renderer,
                                                                         SitGpuDevice           *device,
                                                                         SitGpuOptimizations     optimizations);
void                    sit_gpu_frame_set_texture_vertex_size           (SitGpuFrame            *self,
                                                                         gsize                   texture_vertex_size);
gsize                   sit_gpu_frame_get_texture_vertex_size           (SitGpuFrame            *self,
                                                                         gsize                   n_textures);

void                    sit_gpu_frame_begin                             (SitGpuFrame            *self,
                                                                         SitDrawContext         *context,
                                                                         SitMemoryDepth          depth,
                                                                         const cairo_region_t   *region,
                                                                         const graphene_rect_t  *opaque);
void                    sit_gpu_frame_end                               (SitGpuFrame            *self,
                                                                         SitDrawContext         *context);
void                    sit_gpu_frame_sync                              (SitGpuFrame            *self);

SitDrawContext *        sit_gpu_frame_get_context                       (SitGpuFrame            *self) G_GNUC_PURE;
SitGpuDevice *          sit_gpu_frame_get_device                        (SitGpuFrame            *self) G_GNUC_PURE;
gint64                  sit_gpu_frame_get_timestamp                     (SitGpuFrame            *self) G_GNUC_PURE;
gboolean                sit_gpu_frame_should_optimize                   (SitGpuFrame            *self,
                                                                         SitGpuOptimizations     optimization) G_GNUC_PURE;

gpointer                sit_gpu_frame_alloc_op                          (SitGpuFrame            *self,
                                                                         const SitGpuOpClass    *op_class);
SitGpuImage *           sit_gpu_frame_upload_texture                    (SitGpuFrame            *self,
                                                                         gboolean                with_mipmap,
                                                                         SitTexture             *texture);
gsize                   sit_gpu_frame_reserve_vertex_data               (SitGpuFrame            *self,
                                                                         gsize                   size);
guchar *                sit_gpu_frame_get_vertex_data                   (SitGpuFrame            *self,
                                                                         gsize                   offset);
void                    sit_gpu_frame_write_texture_vertex_data         (SitGpuFrame            *self,
                                                                         guchar                 *data,
                                                                         SitGpuImage           **images,
                                                                         SitGpuSampler          *samplers,
                                                                         gsize                   n_images);
gsize                   sit_gpu_frame_add_globals                       (SitGpuFrame            *self,
                                                                         const SitGpuGlobalsInstance *globals);
SitGpuBuffer *          sit_gpu_frame_write_storage_buffer              (SitGpuFrame            *self,
                                                                         const guchar           *data,
                                                                         gsize                   size,
                                                                         gsize                  *out_offset);

gboolean                sit_gpu_frame_is_busy                           (SitGpuFrame            *self);
void                    sit_gpu_frame_wait                              (SitGpuFrame            *self);

void                    sit_gpu_frame_render                            (SitGpuFrame            *self,
                                                                         gint64                  timestamp,
                                                                         SitGpuImage            *target,
                                                                         SitColorState          *target_color_state,
                                                                         cairo_region_t         *clip,
                                                                         SitRenderNode          *node,
                                                                         const graphene_rect_t  *viewport,
                                                                         SitTexture            **texture);
gboolean                sit_gpu_frame_download_texture                  (SitGpuFrame            *self,
                                                                         gint64                  timestamp,
                                                                         SitTexture             *texture,
                                                                         guchar                 *data,
                                                                         const SitMemoryLayout  *layout,
                                                                         SitColorState          *color_state);
SitGpuOp               *sit_gpu_frame_get_last_op                       (SitGpuFrame            *self);

void                    sit_gpu_frame_start_node                        (SitGpuFrame            *self,
                                                                         SitRenderNode          *node,
                                                                         gsize                   pos);
void                    sit_gpu_frame_end_node                          (SitGpuFrame            *self);
SitDebugProfile *       sit_gpu_frame_get_profile                       (SitGpuFrame            *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGpuFrame, g_object_unref)

G_END_DECLS
