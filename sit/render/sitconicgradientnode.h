/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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
#include <sit/render/sitrendernode.h>

G_BEGIN_DECLS

typedef struct _SitConicGradientNode                    SitConicGradientNode;

#define SIT_TYPE_CONIC_GRADIENT_NODE (sit_conic_gradient_node_get_type())

SIT_AVAILABLE_IN_ALL
GType                   sit_conic_gradient_node_get_type            (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_conic_gradient_node_new                 (const graphene_rect_t    *bounds,
                                                                     const graphene_point_t   *center,
                                                                     float                     rotation,
                                                                     const SitColorStop       *color_stops,
                                                                     gsize                     n_color_stops);
SIT_AVAILABLE_IN_ALL
const graphene_point_t * sit_conic_gradient_node_get_center         (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
float                    sit_conic_gradient_node_get_rotation       (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_2
float                    sit_conic_gradient_node_get_angle          (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gsize                    sit_conic_gradient_node_get_n_color_stops  (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
const SitColorStop *     sit_conic_gradient_node_get_color_stops    (const SitRenderNode      *node,
                                                                     gsize                    *n_stops);

G_END_DECLS

