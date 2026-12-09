#pragma once

#include "sitcontainernode.h"

#include "sitrendernodeprivate.h"

G_BEGIN_DECLS

void                    sit_container_node_diff_with            (SitRenderNode          *container,
                                                                 SitRenderNode          *other,
                                                                 SitDiffData            *data);

gboolean                sit_container_node_is_disjoint          (const SitRenderNode    *node) G_GNUC_PURE;

G_END_DECLS
