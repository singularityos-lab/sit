#pragma once

#include "sitoutsetshadownode.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

SitRenderNode *         sit_outset_shadow_node_new2             (const SitRoundedRect   *outline,
                                                                 const SitColor         *color,
                                                                 const graphene_point_t *offset,
                                                                 float                   spread,
                                                                 float                   blur_radius);

const SitColor *        sit_outset_shadow_node_get_sit_color    (const SitRenderNode    *node);
const graphene_point_t *sit_outset_shadow_node_get_offset       (const SitRenderNode    *node);

G_END_DECLS
