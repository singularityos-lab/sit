#pragma once

#include "sitshadownode.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

typedef struct _SitShadowEntry SitShadowEntry;
struct _SitShadowEntry
{ 
  SitColor color;
  graphene_point_t offset;
  float radius;
};

SitRenderNode * sit_shadow_node_new2                    (SitRenderNode        *child,
                                                         const SitShadowEntry *shadows,
                                                         gsize                 n_shadows);

const SitShadowEntry *sit_shadow_node_get_shadow_entry  (const SitRenderNode  *node,
                                                         gsize                 i);

G_END_DECLS
