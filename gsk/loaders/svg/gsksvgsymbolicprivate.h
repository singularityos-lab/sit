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

#include <gdk/gdk.h>
#include <gsk/gsk.h>

G_BEGIN_DECLS

GskRenderNode *gsk_render_node_new_from_resource_symbolic (const char *path,
                                                           gboolean   *only_fg,
                                                           gboolean   *single_path,
                                                           gboolean   *has_strokes,
                                                           double     *width,
                                                           double     *height);
GskRenderNode *gsk_render_node_new_from_filename_symbolic (const char *filename,
                                                           gboolean   *only_fg,
                                                           gboolean   *single_path,
                                                           gboolean   *has_strokes,
                                                           double     *width,
                                                           double     *height);

gboolean gsk_render_node_recolor (GskRenderNode  *node,
                                  const GdkRGBA  *colors,
                                  gsize           n_colors,
                                  float           weight,
                                  GskRenderNode **recolored);
gboolean gsk_render_node_restroke (GskRenderNode  *node,
                                   float           weight,
                                   GskRenderNode **restroked);

G_END_DECLS
