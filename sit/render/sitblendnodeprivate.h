#pragma once

#include "sitblendnode.h"
#include "sitrendernodeprivate.h"

G_BEGIN_DECLS

SitRenderNode * sit_blend_node_new2 (SitRenderNode *bottom,
                                     SitRenderNode *top,
                                     SitColorState *color_state,
                                     SitBlendMode   blend_mode);

SitColorState * sit_blend_node_get_color_state (const SitRenderNode    *node) G_GNUC_PURE;

G_END_DECLS
