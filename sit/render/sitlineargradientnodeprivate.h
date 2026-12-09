#pragma once

#include "sitlineargradientnode.h"

#include "sitgradientprivate.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

SitRenderNode * sit_linear_gradient_node_new2           (const graphene_rect_t   *bounds,
                                                         const graphene_point_t  *start,
                                                         const graphene_point_t  *end,
                                                         const SitGradient       *gradient);

gboolean        sit_linear_gradient_node_is_zero_length (SitRenderNode           *node) G_GNUC_PURE;


G_END_DECLS
