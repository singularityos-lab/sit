/*
 * Copyright © 2019 Benjamin Otte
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

#include <sit/render/sitrenderenums.h>
#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_TRANSFORM (sit_transform_get_type ())

SIT_AVAILABLE_IN_ALL
GType                   sit_transform_get_type                  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_ref                       (SitTransform                   *self);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_unref                     (SitTransform                   *self);

SIT_AVAILABLE_IN_ALL
void                    sit_transform_print                     (SitTransform                   *self,
                                                                 GString                        *string);
SIT_AVAILABLE_IN_ALL
char *                  sit_transform_to_string                 (SitTransform                   *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_transform_parse                     (const char                     *string,
                                                                 SitTransform                  **out_transform);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_to_matrix                 (SitTransform                   *self,
                                                                 graphene_matrix_t              *out_matrix);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_to_2d                     (SitTransform                   *self,
                                                                 float                          *out_xx,
                                                                 float                          *out_yx,
                                                                 float                          *out_xy,
                                                                 float                          *out_yy,
                                                                 float                          *out_dx,
                                                                 float                          *out_dy);
SIT_AVAILABLE_IN_4_6
void                    sit_transform_to_2d_components          (SitTransform                   *self,
                                                                 float                          *out_skew_x,
                                                                 float                          *out_skew_y,
                                                                 float                          *out_scale_x,
                                                                 float                          *out_scale_y,
                                                                 float                          *out_angle,
                                                                 float                          *out_dx,
                                                                 float                          *out_dy);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_to_affine                 (SitTransform                   *self,
                                                                 float                          *out_scale_x,
                                                                 float                          *out_scale_y,
                                                                 float                          *out_dx,
                                                                 float                          *out_dy);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_to_translate              (SitTransform                   *self,
                                                                 float                          *out_dx,
                                                                 float                          *out_dy);

SIT_AVAILABLE_IN_ALL
SitTransformCategory    sit_transform_get_category              (SitTransform                   *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean                sit_transform_equal                     (SitTransform                   *first,
                                                                 SitTransform                   *second) G_GNUC_PURE;

SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_new                       (void);
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_transform                 (SitTransform                   *next,
                                                                 SitTransform                   *other) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_invert                    (SitTransform                   *self) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_matrix                    (SitTransform                   *next,
                                                                 const graphene_matrix_t        *matrix) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_4_20
SitTransform *          sit_transform_matrix_2d                 (SitTransform *next,
                                                                 float         xx,
                                                                 float         yx,
                                                                 float         xy,
                                                                 float         yy,
                                                                 float         dx,
                                                                 float         dy) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_translate                 (SitTransform                   *next,
                                                                 const graphene_point_t         *point) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_translate_3d              (SitTransform                   *next,
                                                                 const graphene_point3d_t       *point) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_4_6
SitTransform *          sit_transform_skew                      (SitTransform                   *next,
                                                                 float                           skew_x,
                                                                 float                           skew_y) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_rotate                    (SitTransform                   *next,
                                                                 float                           angle) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_rotate_3d                 (SitTransform                   *next,
                                                                 float                           angle,
                                                                 const graphene_vec3_t          *axis) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_scale                     (SitTransform                   *next,
                                                                 float                           factor_x,
                                                                 float                           factor_y) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_scale_3d                  (SitTransform                   *next,
                                                                 float                           factor_x,
                                                                 float                           factor_y,
                                                                 float                           factor_z) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitTransform *          sit_transform_perspective               (SitTransform                   *next,
                                                                 float                           depth) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_ALL
void                    sit_transform_transform_bounds          (SitTransform                   *self,
                                                                 const graphene_rect_t          *rect,
                                                                 graphene_rect_t                *out_rect);
SIT_AVAILABLE_IN_ALL
void                    sit_transform_transform_point           (SitTransform                   *self,
                                                                 const graphene_point_t          *point,
                                                                 graphene_point_t                *out_point);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTransform, sit_transform_unref)

G_END_DECLS

