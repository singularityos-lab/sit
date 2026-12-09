#pragma once

#include "sitgpuopprivate.h"

#include <sit/render/sitroundedrect.h>
#include <graphene.h>

G_BEGIN_DECLS

struct _SitGpuGlobalsInstance
{
  float mvp[16];
  float clip[12];
  float scale[2];
  float padding[2];
};

/* GPUs often want 32bit alignment */
G_STATIC_ASSERT (sizeof (SitGpuGlobalsInstance) % 32 == 0);

void                    sit_gpu_globals_op                              (SitGpuFrame                    *frame,
                                                                         const graphene_vec2_t          *scale,
                                                                         const graphene_matrix_t        *mvp,
                                                                         const SitRoundedRect           *clip);


G_END_DECLS

