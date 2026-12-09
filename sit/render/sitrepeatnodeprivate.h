#pragma once

#include "sitrepeatnode.h"

/* for SitRepeat */
#include "sitgradientprivate.h"

G_BEGIN_DECLS

SitRenderNode *         sit_repeat_node_new2                    (const graphene_rect_t  *bounds,
                                                                 SitRenderNode          *child,
                                                                 const graphene_rect_t  *child_bounds,
                                                                 SitRepeat               repeat);

SitRepeat               sit_repeat_node_get_repeat              (SitRenderNode          *node);

void                    sit_repeat_node_compute_rect_for_pad    (const graphene_rect_t  *draw_bounds,
                                                                 const graphene_rect_t  *child_bounds,
                                                                 graphene_rect_t        *result);
void                    sit_repeat_node_compute_rect_for_reflect(const graphene_rect_t  *draw_bounds,
                                                                 const graphene_rect_t  *child_bounds,
                                                                 graphene_rect_t        *child_rect,
                                                                 graphene_point_t       *pos);
G_END_DECLS
