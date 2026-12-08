/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif


#include <sit/render/sitroundedrect.h>
#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_PATH_BUILDER (sit_path_builder_get_type ())

SIT_AVAILABLE_IN_4_14
GType                   sit_path_builder_get_type               (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_14
SitPathBuilder *        sit_path_builder_new                    (void);
SIT_AVAILABLE_IN_4_14
SitPathBuilder *        sit_path_builder_ref                    (SitPathBuilder         *self);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_unref                  (SitPathBuilder         *self);
SIT_AVAILABLE_IN_4_14
SitPath *               sit_path_builder_free_to_path           (SitPathBuilder         *self) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_4_14
SitPath *               sit_path_builder_to_path                (SitPathBuilder         *self) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_4_14
const graphene_point_t *sit_path_builder_get_current_point      (SitPathBuilder         *self);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_path               (SitPathBuilder         *self,
                                                                 SitPath                *path);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_reverse_path       (SitPathBuilder         *self,
                                                                 SitPath                *path);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_cairo_path         (SitPathBuilder         *self,
                                                                 const cairo_path_t     *path);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_layout             (SitPathBuilder         *self,
                                                                 PangoLayout            *layout);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_rect               (SitPathBuilder         *self,
                                                                 const graphene_rect_t  *rect);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_rounded_rect       (SitPathBuilder         *self,
                                                                 const SitRoundedRect   *rect);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_circle             (SitPathBuilder         *self,
                                                                 const graphene_point_t *center,
                                                                 float                   radius);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_add_segment            (SitPathBuilder         *self,
                                                                 SitPath                *path,
                                                                 const SitPathPoint     *start,
                                                                 const SitPathPoint     *end);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_move_to                (SitPathBuilder         *self,
                                                                 float                   x,
                                                                 float                   y);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_move_to            (SitPathBuilder         *self,
                                                                 float                   x,
                                                                 float                   y);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_line_to                (SitPathBuilder         *self,
                                                                 float                   x,
                                                                 float                   y);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_line_to            (SitPathBuilder         *self,
                                                                 float                   x,
                                                                 float                   y);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_quad_to                (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_quad_to            (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_cubic_to               (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   x3,
                                                                 float                   y3);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_cubic_to           (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   x3,
                                                                 float                   y3);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_conic_to               (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   weight);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_conic_to           (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   weight);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_arc_to                 (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_arc_to             (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_svg_arc_to             (SitPathBuilder         *self,
                                                                 float                   rx,
                                                                 float                   ry,
                                                                 float                   x_axis_rotation,
                                                                 gboolean                large_arc,
                                                                 gboolean                positive_sweep,
                                                                 float                   x,
                                                                 float                   y);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_svg_arc_to         (SitPathBuilder         *self,
                                                                 float                   rx,
                                                                 float                   ry,
                                                                 float                   x_axis_rotation,
                                                                 gboolean                large_arc,
                                                                 gboolean                positive_sweep,
                                                                 float                   x,
                                                                 float                   y);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_html_arc_to            (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   radius);
SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_rel_html_arc_to        (SitPathBuilder         *self,
                                                                 float                   x1,
                                                                 float                   y1,
                                                                 float                   x2,
                                                                 float                   y2,
                                                                 float                   radius);

SIT_AVAILABLE_IN_4_14
void                    sit_path_builder_close                  (SitPathBuilder         *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPathBuilder, sit_path_builder_unref)

G_END_DECLS
