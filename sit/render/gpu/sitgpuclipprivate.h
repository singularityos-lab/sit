#pragma once

#include "sitgputypesprivate.h"

#include <sit/display.h>
#include <graphene.h>
#include <sit/render/sitroundedrect.h>

#include "sit/display/sitdihedralprivate.h"

G_BEGIN_DECLS

typedef enum {
  /* The whole area is clipped, no drawing is necessary.
   * This can't be handled by return values because for return
   * values we return if clips could even be computed.
   */
  SIT_GPU_CLIP_ALL_CLIPPED,
  /* No clipping is necessary, but the clip rect is set
   * to the actual bounds of the underlying framebuffer
   * or handled via the scissor.
   */
  SIT_GPU_CLIP_NONE,
  /* The clip exists outside the rect, so clipping must
   * happen if rendering can't be proven to stay in the rect */
  SIT_GPU_CLIP_CONTAINED,
  /* The clip is a rectangular area */
  SIT_GPU_CLIP_RECT,
  /* The clip is a rounded rectangle */
  SIT_GPU_CLIP_ROUNDED
} SitGpuClipComplexity;

struct _SitGpuClip
{
  SitGpuClipComplexity type;
  SitRoundedRect       rect;
};

void                    sit_gpu_clip_init_empty                         (SitGpuClip          *clip,
                                                                         const graphene_rect_t  *rect);
void                    sit_gpu_clip_init_contained                     (SitGpuClip          *clip,
                                                                         const graphene_rect_t  *rect);
void                    sit_gpu_clip_init_copy                          (SitGpuClip          *self,
                                                                         const SitGpuClip    *src);
void                    sit_gpu_clip_init_rect                          (SitGpuClip          *clip,
                                                                         const graphene_rect_t  *rect);

gboolean                sit_gpu_clip_intersect_rect                     (SitGpuClip          *dest,
                                                                         const SitGpuClip    *src,
                                                                         const graphene_rect_t  *rect) G_GNUC_WARN_UNUSED_RESULT;
gboolean                sit_gpu_clip_intersect_rounded_rect             (SitGpuClip          *dest,
                                                                         const SitGpuClip    *src,
                                                                         const SitRoundedRect   *rounded) G_GNUC_WARN_UNUSED_RESULT;
void                    sit_gpu_clip_scale                              (SitGpuClip             *dest,
                                                                         const SitGpuClip       *src,
                                                                         SitDihedral             dihedral,
                                                                         float                   scale_x,
                                                                         float                   scale_y);
gboolean                sit_gpu_clip_transform                          (SitGpuClip             *dest,
                                                                         const SitGpuClip       *src,
                                                                         SitTransform           *transform,
                                                                         const graphene_rect_t  *viewport) G_GNUC_WARN_UNUSED_RESULT;

gboolean                sit_gpu_clip_contains_rect                      (const SitGpuClip    *self,
                                                                         const graphene_point_t *offset,
                                                                         const graphene_rect_t  *rect) G_GNUC_WARN_UNUSED_RESULT;
gboolean                sit_gpu_clip_may_intersect_rect                 (const SitGpuClip    *self,
                                                                         const graphene_point_t *offset,
                                                                         const graphene_rect_t  *rect) G_GNUC_WARN_UNUSED_RESULT;
SitGpuShaderClip        sit_gpu_clip_get_shader_clip                    (const SitGpuClip    *self,
                                                                         const graphene_point_t *offset,
                                                                         const graphene_rect_t  *rect);

G_END_DECLS

