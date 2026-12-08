/* Copyright (C) 2016 Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/render.h>

G_BEGIN_DECLS

SitRenderNode *sit_render_node_new_from_resource_symbolic (const char *path,
                                                           gboolean   *only_fg,
                                                           gboolean   *single_path,
                                                           gboolean   *has_strokes,
                                                           double     *width,
                                                           double     *height);
SitRenderNode *sit_render_node_new_from_filename_symbolic (const char *filename,
                                                           gboolean   *only_fg,
                                                           gboolean   *single_path,
                                                           gboolean   *has_strokes,
                                                           double     *width,
                                                           double     *height);

gboolean sit_render_node_recolor (SitRenderNode  *node,
                                  const SitRGBA  *colors,
                                  gsize           n_colors,
                                  float           weight,
                                  SitRenderNode **recolored);
gboolean sit_render_node_restroke (SitRenderNode  *node,
                                   float           weight,
                                   SitRenderNode **restroked);

G_END_DECLS
