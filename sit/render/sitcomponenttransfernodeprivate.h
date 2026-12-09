#pragma once

#include "sitcomponenttransfernode.h"

G_BEGIN_DECLS

SitRenderNode * sit_component_transfer_node_new2            (SitRenderNode              *child,
                                                             SitColorState              *color_state,
                                                             const SitComponentTransfer *r,
                                                             const SitComponentTransfer *g,
                                                             const SitComponentTransfer *b,
                                                             const SitComponentTransfer *a);

SitColorState * sit_component_transfer_node_get_color_state (const SitRenderNode *node);

G_END_DECLS
