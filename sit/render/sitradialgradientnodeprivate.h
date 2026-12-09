#pragma once

#include "sitradialgradientnode.h"

#include "sitgradientprivate.h"

#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

SitRenderNode * sit_radial_gradient_node_new2           (const graphene_rect_t   *bounds,
                                                         const graphene_point_t  *start_center,
                                                         float                    start_radius,
                                                         const graphene_point_t  *end_center,
                                                         float                    end_radius,
                                                         float                    aspect_ratio,
                                                         const SitGradient       *gradient);

const graphene_point_t *sit_radial_gradient_node_get_start_center     (const SitRenderNode *node) G_GNUC_PURE;
const graphene_point_t *sit_radial_gradient_node_get_end_center       (const SitRenderNode *node) G_GNUC_PURE;
float                   sit_radial_gradient_node_get_start_radius     (const SitRenderNode *node) G_GNUC_PURE;
float                   sit_radial_gradient_node_get_end_radius       (const SitRenderNode *node) G_GNUC_PURE;
float                   sit_radial_gradient_node_get_aspect_ratio     (const SitRenderNode *node) G_GNUC_PURE;
gboolean                sit_radial_gradient_fills_plane               (const graphene_point_t *c1,
                                                                       float                   r1,
                                                                       const graphene_point_t *c2,
                                                                       float                   r2);

gboolean                sit_radial_gradient_node_is_zero_length       (SitRenderNode          *node) G_GNUC_PURE;

G_END_DECLS
