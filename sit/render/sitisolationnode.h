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

typedef struct _SitIsolationNode                SitIsolationNode;

#define SIT_TYPE_ISOLATION_NODE (sit_isolation_node_get_type())

SIT_AVAILABLE_IN_4_22
GType                   sit_isolation_node_get_type             (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_22
SitRenderNode *         sit_isolation_node_new                  (SitRenderNode            *child,
                                                                 SitIsolation              isolations);

SIT_AVAILABLE_IN_4_22
SitRenderNode *         sit_isolation_node_get_child            (const SitRenderNode      *node) G_GNUC_PURE;
SIT_AVAILABLE_IN_4_22
SitIsolation            sit_isolation_node_get_isolations       (const SitRenderNode      *node) G_GNUC_PURE;

G_END_DECLS

