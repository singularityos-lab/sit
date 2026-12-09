/* SIT - The SIT Scene Kit
 *
 * Copyright 2025 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

typedef struct _SitArithmeticNode                    SitArithmeticNode;

#define SIT_TYPE_ARITHMETIC_NODE (sit_arithmetic_node_get_type())

GType                   sit_arithmetic_node_get_type            (void) G_GNUC_CONST;
SitRenderNode *         sit_arithmetic_node_new                 (const graphene_rect_t  *bounds,
                                                                 SitRenderNode          *first,
                                                                 SitRenderNode          *second,
                                                                 SitColorState          *color_state,
                                                                 float                   k1,
                                                                 float                   k2,
                                                                 float                   k3,
                                                                 float                   k4);

SitRenderNode *         sit_arithmetic_node_get_first_child     (const SitRenderNode    *node) G_GNUC_PURE;
SitRenderNode *         sit_arithmetic_node_get_second_child    (const SitRenderNode    *node) G_GNUC_PURE;
void                    sit_arithmetic_node_get_factors         (const SitRenderNode    *node,
                                                                 float                  *k1,
                                                                 float                  *k2,
                                                                 float                  *k3,
                                                                 float                  *k4);
SitColorState *         sit_arithmetic_node_get_color_state     (const SitRenderNode    *node) G_GNUC_PURE;

G_END_DECLS

