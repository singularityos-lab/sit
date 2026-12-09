#pragma once

#include "sitbordernode.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

bool            sit_border_node_get_uniform             (const SitRenderNode         *self) G_GNUC_PURE;
bool            sit_border_node_get_uniform_color       (const SitRenderNode         *self) G_GNUC_PURE;

SitRenderNode *         sit_border_node_new2                    (const SitRoundedRect   *outline,
                                                                 const float             border_width[4],
                                                                 const SitColor          border_color[4]);
const SitColor *        sit_border_node_get_sit_colors          (const SitRenderNode    *node);

G_END_DECLS
