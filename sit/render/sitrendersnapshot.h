/* GTK - The GIMP Toolkit
 * Copyright (C) 2016 Benjamin Otte <otte@gnome.org>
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/render.h>

G_BEGIN_DECLS

typedef SitSnapshotBase SitSnapshot;

typedef struct _SitSnapshotClass       SitSnapshotClass;

#define SIT_TYPE_SNAPSHOT               (sit_snapshot_get_type ())

#define SIT_SNAPSHOT(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SNAPSHOT, SitSnapshot))
#define SIT_IS_SNAPSHOT(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SNAPSHOT))

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSnapshot, g_object_unref)



SIT_AVAILABLE_IN_ALL
GType           sit_snapshot_get_type                   (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitSnapshot *   sit_snapshot_new                        (void);
SIT_AVAILABLE_IN_ALL
SitRenderNode * sit_snapshot_free_to_node               (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_ALL
SitPaintable *  sit_snapshot_free_to_paintable          (SitSnapshot            *snapshot,
                                                         const graphene_size_t  *size);

SIT_AVAILABLE_IN_ALL
SitRenderNode * sit_snapshot_to_node                    (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_ALL
SitPaintable *  sit_snapshot_to_paintable               (SitSnapshot            *snapshot,
                                                         const graphene_size_t  *size);

SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_debug                 (SitSnapshot            *snapshot,
                                                         const char             *message,
                                                         ...) G_GNUC_PRINTF (2, 3);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_opacity               (SitSnapshot            *snapshot,
                                                         double                  opacity);
SIT_AVAILABLE_IN_4_22
void            sit_snapshot_push_isolation             (SitSnapshot            *snapshot,
                                                         SitIsolation            features);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_blur                  (SitSnapshot            *snapshot,
                                                         double                  radius);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_color_matrix          (SitSnapshot            *snapshot,
                                                         const graphene_matrix_t*color_matrix,
                                                         const graphene_vec4_t  *color_offset);

SIT_AVAILABLE_IN_4_20
void            sit_snapshot_push_component_transfer   (SitSnapshot                *snapshot,
                                                        const SitComponentTransfer *red,
                                                        const SitComponentTransfer *green,
                                                        const SitComponentTransfer *blue,
                                                        const SitComponentTransfer *alpha);

SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_repeat                (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_rect_t  *child_bounds);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_clip                  (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_rounded_clip          (SitSnapshot            *snapshot,
                                                         const SitRoundedRect   *bounds);
SIT_AVAILABLE_IN_4_14
void            sit_snapshot_push_fill                  (SitSnapshot            *snapshot,
                                                         SitPath                *path,
                                                         SitFillRule             fill_rule);
SIT_AVAILABLE_IN_4_14
void            sit_snapshot_push_stroke                (SitSnapshot            *snapshot,
                                                         SitPath                *path,
                                                         const SitStroke        *stroke);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_shadow                (SitSnapshot            *snapshot,
                                                         const SitShadow        *shadow,
                                                         gsize                   n_shadows);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_blend                 (SitSnapshot            *snapshot,
                                                         SitBlendMode            blend_mode);
SIT_AVAILABLE_IN_4_10
void            sit_snapshot_push_mask                  (SitSnapshot            *snapshot,
                                                         SitMaskMode             mask_mode);
SIT_AVAILABLE_IN_4_22
void            sit_snapshot_push_copy                  (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_4_22
void            sit_snapshot_push_composite             (SitSnapshot            *snapshot,
                                                         SitPorterDuff           op);


SIT_AVAILABLE_IN_ALL
void            sit_snapshot_push_cross_fade            (SitSnapshot            *snapshot,
                                                         double                  progress);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void            sit_snapshot_push_gl_shader             (SitSnapshot            *snapshot,
                                                         SitGLShader            *shader,
                                                         const graphene_rect_t  *bounds,
                                                         GBytes                 *take_args);
SIT_DEPRECATED_IN_4_16_FOR(SitGLArea)
void           sit_snapshot_gl_shader_pop_texture       (SitSnapshot            *snapshot);
G_GNUC_END_IGNORE_DEPRECATIONS
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_pop                        (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_save                       (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_restore                    (SitSnapshot            *snapshot);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_transform                  (SitSnapshot            *snapshot,
                                                         SitTransform           *transform);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_transform_matrix           (SitSnapshot            *snapshot,
                                                         const graphene_matrix_t*matrix);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_translate                  (SitSnapshot            *snapshot,
                                                         const graphene_point_t *point);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_translate_3d               (SitSnapshot            *snapshot,
                                                         const graphene_point3d_t*point);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_rotate                     (SitSnapshot            *snapshot,
                                                         float                  angle);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_rotate_3d                  (SitSnapshot            *snapshot,
                                                         float                   angle,
                                                         const graphene_vec3_t  *axis);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_scale                      (SitSnapshot            *snapshot,
                                                         float                   factor_x,
                                                         float                   factor_y);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_scale_3d                   (SitSnapshot            *snapshot,
                                                         float                   factor_x,
                                                         float                   factor_y,
                                                         float                   factor_z);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_perspective                (SitSnapshot            *snapshot,
                                                         float                   depth);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_node                (SitSnapshot            *snapshot,
                                                         SitRenderNode          *node);
SIT_AVAILABLE_IN_ALL
cairo_t *       sit_snapshot_append_cairo               (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_texture             (SitSnapshot            *snapshot,
                                                         SitTexture             *texture,
                                                         const graphene_rect_t  *bounds);
SIT_AVAILABLE_IN_4_10
void            sit_snapshot_append_scaled_texture      (SitSnapshot            *snapshot,
                                                         SitTexture             *texture,
                                                         SitScalingFilter        filter,
                                                         const graphene_rect_t  *bounds);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_color               (SitSnapshot            *snapshot,
                                                         const SitRGBA          *color,
                                                         const graphene_rect_t  *bounds);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_linear_gradient     (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *start_point,
                                                         const graphene_point_t *end_point,
                                                         const SitColorStop     *stops,
                                                         gsize                   n_stops);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_repeating_linear_gradient (SitSnapshot            *snapshot,
                                                               const graphene_rect_t  *bounds,
                                                               const graphene_point_t *start_point,
                                                               const graphene_point_t *end_point,
                                                               const SitColorStop     *stops,
                                                               gsize                   n_stops);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_radial_gradient     (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *center,
                                                         float                   hradius,
                                                         float                   vradius,
                                                         float                   start,
                                                         float                   end,
                                                         const SitColorStop     *stops,
                                                         gsize                   n_stops);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_repeating_radial_gradient (SitSnapshot            *snapshot,
                                                               const graphene_rect_t  *bounds,
                                                               const graphene_point_t *center,
                                                               float                   hradius,
                                                               float                   vradius,
                                                               float                   start,
                                                               float                   end,
                                                               const SitColorStop     *stops,
                                                               gsize                   n_stops);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_conic_gradient      (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *center,
                                                         float                   rotation,
                                                         const SitColorStop     *stops,
                                                         gsize                   n_stops);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_border              (SitSnapshot            *snapshot,
                                                         const SitRoundedRect   *outline,
                                                         const float             border_width[4],
                                                         const SitRGBA           border_color[4]);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_inset_shadow        (SitSnapshot            *snapshot,
                                                         const SitRoundedRect   *outline,
                                                         const SitRGBA          *color,
                                                         float                   dx,
                                                         float                   dy,
                                                         float                   spread,
                                                         float                   blur_radius);
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_outset_shadow       (SitSnapshot            *snapshot,
                                                         const SitRoundedRect   *outline,
                                                         const SitRGBA          *color,
                                                         float                   dx,
                                                         float                   dy,
                                                         float                   spread,
                                                         float                   blur_radius);
/* next function implemented in sitrenderpango.c */
SIT_AVAILABLE_IN_ALL
void            sit_snapshot_append_layout              (SitSnapshot            *snapshot,
                                                         PangoLayout            *layout,
                                                         const SitRGBA          *color);

SIT_AVAILABLE_IN_4_14
void            sit_snapshot_append_fill                (SitSnapshot            *snapshot,
                                                         SitPath                *path,
                                                         SitFillRule             fill_rule,
                                                         const SitRGBA          *color);
SIT_AVAILABLE_IN_4_14
void            sit_snapshot_append_stroke              (SitSnapshot            *snapshot,
                                                         SitPath                *path,
                                                         const SitStroke        *stroke,
                                                         const SitRGBA          *color);
SIT_AVAILABLE_IN_4_22
void            sit_snapshot_append_paste               (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         gsize                   nth);

G_END_DECLS

