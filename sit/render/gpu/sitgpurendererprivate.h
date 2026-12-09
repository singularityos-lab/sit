#pragma once

#include "sitgpurenderer.h"

#include "sitgputypesprivate.h"
#include "sitrendererprivate.h"

G_BEGIN_DECLS

#define SIT_GPU_RENDERER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GPU_RENDERER, SitGpuRendererClass))
#define SIT_IS_GPU_RENDERER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GPU_RENDERER))
#define SIT_GPU_RENDERER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GPU_RENDERER, SitGpuRendererClass))

typedef struct _SitGpuRendererClass           SitGpuRendererClass;

struct _SitGpuRenderer
{
  SitRenderer parent_instance;
};

struct _SitGpuRendererClass
{
  SitRendererClass parent_class;

  GType frame_type;
  GType profile_frame_type;
  SitGpuOptimizations optimizations; /* subclasses cannot override this */

  SitGpuDevice *        (* get_device)                                  (SitDisplay             *display,
                                                                         GError                **error);
  SitDrawContext *      (* create_context)                              (SitGpuRenderer         *self,
                                                                         SitDisplay             *display,
                                                                         SitSurface             *surface,
                                                                         SitGpuOptimizations    *supported,
                                                                         GError                **error);

  void                  (* make_current)                                (SitGpuRenderer         *self);
  gpointer              (* save_current)                                (SitGpuRenderer         *self);
  void                  (* restore_current)                             (SitGpuRenderer         *self,
                                                                         gpointer                current);
  SitGpuImage *         (* get_backbuffer)                              (SitGpuRenderer         *self);
};

SitDrawContext *        sit_gpu_renderer_get_context                    (SitGpuRenderer         *self);
SitGpuDevice *          sit_gpu_renderer_get_device                     (SitGpuRenderer         *self);

G_END_DECLS

