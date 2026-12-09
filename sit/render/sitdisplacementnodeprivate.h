/* SIT - The SIT Scene Kit
 *
 * Copyright 2025  Benjamin Otte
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

typedef struct _SitDisplacementNode                SitDisplacementNode;

#define SIT_TYPE_DISPLACEMENT_NODE (sit_displacement_node_get_type())

GType                   sit_displacement_node_get_type          (void) G_GNUC_CONST;
SitRenderNode *         sit_displacement_node_new               (const graphene_rect_t    *bounds,
                                                                 SitRenderNode            *child,
                                                                 SitRenderNode            *displacement,
                                                                 const SitColorChannel     channels[2],
                                                                 const graphene_size_t    *max,
                                                                 const graphene_size_t    *scale,
                                                                 const graphene_point_t   *offset);
SitRenderNode *         sit_displacement_node_get_child         (const SitRenderNode      *node) G_GNUC_PURE;
SitRenderNode *         sit_displacement_node_get_displacement  (const SitRenderNode      *node) G_GNUC_PURE;
const SitColorChannel * sit_displacement_node_get_channels      (const SitRenderNode      *node) G_GNUC_PURE;
const graphene_size_t * sit_displacement_node_get_max           (const SitRenderNode      *node) G_GNUC_PURE;
const graphene_size_t * sit_displacement_node_get_scale         (const SitRenderNode      *node) G_GNUC_PURE;
const graphene_point_t *sit_displacement_node_get_offset        (const SitRenderNode      *node) G_GNUC_PURE;

G_END_DECLS

