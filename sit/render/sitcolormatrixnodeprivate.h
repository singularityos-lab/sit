#pragma once

#include "sitcolormatrixnode.h"
#include "sitrendernodeprivate.h"

G_BEGIN_DECLS

SitRenderNode * sit_color_matrix_node_new2 (SitRenderNode           *child,
                                            SitColorState           *color_state,
                                            const graphene_matrix_t *color_matrix,
                                            const graphene_vec4_t   *color_offset);

SitColorState * sit_color_matrix_node_get_color_state (const SitRenderNode    *node) G_GNUC_PURE;

void apply_color_matrix_to_pattern (cairo_pattern_t         *pattern,
                                    const graphene_matrix_t *color_matrix,
                                    const graphene_vec4_t   *color_offset,
                                    SitColorState           *color_state,
                                    SitCairoData            *data);

G_END_DECLS
