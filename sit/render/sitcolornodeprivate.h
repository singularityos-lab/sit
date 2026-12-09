#pragma once

#include "sitcolornode.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

SitRenderNode *         sit_color_node_new2                     (const SitColor         *color,
                                                                 const graphene_rect_t  *bounds);
const SitColor *        sit_color_node_get_sit_color            (const SitRenderNode    *node);

G_END_DECLS
