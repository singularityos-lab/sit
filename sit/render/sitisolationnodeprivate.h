#pragma once

#include "sitisolationnode.h"

#include "sitrendernodeprivate.h"

G_BEGIN_DECLS

SitIsolation            sit_isolation_features_simplify_for_node(SitIsolation            features,
                                                                 SitRenderNode          *node) G_GNUC_PURE;

G_END_DECLS
