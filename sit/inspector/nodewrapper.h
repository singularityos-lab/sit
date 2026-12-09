/*
 * Copyright (c) 2025 Benjamin Otte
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

#include <sit.h>

#include "sit/render/sitdebugnodeprivate.h"

G_BEGIN_DECLS

/* Keep in sync with dropdown in recorder.ui */
typedef enum  {
  NODE_WRAPPER_RENDER_DEFAULT,
  NODE_WRAPPER_RENDER_GPU_TIME,
  NODE_WRAPPER_RENDER_OFFSCREENS,
  NODE_WRAPPER_RENDER_UPLOADS,
} NodeWrapperRendering;

#define SIT_TYPE_INSPECTOR_NODE_WRAPPER sit_inspector_node_wrapper_get_type ()

G_DECLARE_FINAL_TYPE (SitInspectorNodeWrapper, sit_inspector_node_wrapper, SIT, INSPECTOR_NODE_WRAPPER, GObject)


SitInspectorNodeWrapper *
                        sit_inspector_node_wrapper_new                  (SitRenderNode                  *node,
                                                                         SitRenderNode                  *perf_node,
                                                                         SitRenderNode                  *draw_node,
                                                                         const char                     *role);

SitRenderNode *         sit_inspector_node_wrapper_get_node             (SitInspectorNodeWrapper        *self);
SitRenderNode *         sit_inspector_node_wrapper_get_draw_node        (SitInspectorNodeWrapper        *self);
SitRenderNode *         sit_inspector_node_wrapper_get_profile_node     (SitInspectorNodeWrapper        *self);
const SitDebugProfile * sit_inspector_node_wrapper_get_profile          (SitInspectorNodeWrapper        *self);
const char *            sit_inspector_node_wrapper_get_role             (SitInspectorNodeWrapper        *self);

SitRenderNode *         sit_inspector_node_wrapper_render               (SitInspectorNodeWrapper        *self,
                                                                         NodeWrapperRendering            rendering);
GListModel *            sit_inspector_node_wrapper_create_children_model(SitInspectorNodeWrapper        *self);

G_END_DECLS
