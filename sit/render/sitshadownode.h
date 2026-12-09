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

G_BEGIN_DECLS

typedef struct _SitShadowNode                    SitShadowNode;

#define SIT_TYPE_SHADOW_NODE (sit_shadow_node_get_type())

typedef struct _SitShadow               SitShadow;

/**
 * SitShadow:
 * @color: the color of the shadow
 * @dx: the horizontal offset of the shadow
 * @dy: the vertical offset of the shadow
 * @radius: the radius of the shadow
 *
 * The shadow parameters in a shadow node.
 */
struct _SitShadow
{
  SitRGBA color;
  float dx;
  float dy;
  float radius;
};

SIT_AVAILABLE_IN_ALL
GType                   sit_shadow_node_get_type                (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_shadow_node_new                     (SitRenderNode            *child,
                                                                 const SitShadow          *shadows,
                                                                 gsize                     n_shadows);
SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_shadow_node_get_child               (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
const SitShadow *       sit_shadow_node_get_shadow              (const SitRenderNode      *node,
                                                                 gsize                     i) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gsize                   sit_shadow_node_get_n_shadows           (const SitRenderNode      *node) G_GNUC_PURE;

G_END_DECLS

