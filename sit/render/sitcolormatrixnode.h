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

#include <cairo.h>

G_BEGIN_DECLS

typedef struct _SitColorMatrixNode              SitColorMatrixNode;

#define SIT_TYPE_COLOR_MATRIX_NODE              (sit_color_matrix_node_get_type())

SIT_AVAILABLE_IN_ALL
GType                   sit_color_matrix_node_get_type          (void) G_GNUC_CONST;SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_color_matrix_node_new               (SitRenderNode            *child,
                                                                 const graphene_matrix_t  *color_matrix,
                                                                 const graphene_vec4_t    *color_offset);
SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_color_matrix_node_get_child         (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
const graphene_matrix_t *
                        sit_color_matrix_node_get_color_matrix  (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
const graphene_vec4_t * sit_color_matrix_node_get_color_offset  (const SitRenderNode      *node) G_GNUC_PURE;

G_END_DECLS
