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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gsk/gsk.h>

G_BEGIN_DECLS

typedef GdkSnapshot SitSnapshot;

typedef struct _SitSnapshotClass       SitSnapshotClass;

#define SIT_TYPE_SNAPSHOT               (sit_snapshot_get_type ())

#define SIT_SNAPSHOT(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SNAPSHOT, SitSnapshot))
#define SIT_IS_SNAPSHOT(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SNAPSHOT))

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSnapshot, g_object_unref)



GDK_AVAILABLE_IN_ALL
GType           sit_snapshot_get_type                   (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitSnapshot *   sit_snapshot_new                        (void);
GDK_AVAILABLE_IN_ALL
GskRenderNode * sit_snapshot_free_to_node               (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_ALL
GdkPaintable *  sit_snapshot_free_to_paintable          (SitSnapshot            *snapshot,
                                                         const graphene_size_t  *size);

GDK_AVAILABLE_IN_ALL
GskRenderNode * sit_snapshot_to_node                    (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_ALL
GdkPaintable *  sit_snapshot_to_paintable               (SitSnapshot            *snapshot,
                                                         const graphene_size_t  *size);

GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_debug                 (SitSnapshot            *snapshot,
                                                         const char             *message,
                                                         ...) G_GNUC_PRINTF (2, 3);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_opacity               (SitSnapshot            *snapshot,
                                                         double                  opacity);
GDK_AVAILABLE_IN_4_22
void            sit_snapshot_push_isolation             (SitSnapshot            *snapshot,
                                                         GskIsolation            features);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_blur                  (SitSnapshot            *snapshot,
                                                         double                  radius);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_color_matrix          (SitSnapshot            *snapshot,
                                                         const graphene_matrix_t*color_matrix,
                                                         const graphene_vec4_t  *color_offset);

GDK_AVAILABLE_IN_4_20
void            sit_snapshot_push_component_transfer   (SitSnapshot                *snapshot,
                                                        const GskComponentTransfer *red,
                                                        const GskComponentTransfer *green,
                                                        const GskComponentTransfer *blue,
                                                        const GskComponentTransfer *alpha);

GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_repeat                (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_rect_t  *child_bounds);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_clip                  (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_rounded_clip          (SitSnapshot            *snapshot,
                                                         const GskRoundedRect   *bounds);
GDK_AVAILABLE_IN_4_14
void            sit_snapshot_push_fill                  (SitSnapshot            *snapshot,
                                                         GskPath                *path,
                                                         GskFillRule             fill_rule);
GDK_AVAILABLE_IN_4_14
void            sit_snapshot_push_stroke                (SitSnapshot            *snapshot,
                                                         GskPath                *path,
                                                         const GskStroke        *stroke);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_shadow                (SitSnapshot            *snapshot,
                                                         const GskShadow        *shadow,
                                                         gsize                   n_shadows);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_blend                 (SitSnapshot            *snapshot,
                                                         GskBlendMode            blend_mode);
GDK_AVAILABLE_IN_4_10
void            sit_snapshot_push_mask                  (SitSnapshot            *snapshot,
                                                         GskMaskMode             mask_mode);
GDK_AVAILABLE_IN_4_22
void            sit_snapshot_push_copy                  (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_4_22
void            sit_snapshot_push_composite             (SitSnapshot            *snapshot,
                                                         GskPorterDuff           op);


GDK_AVAILABLE_IN_ALL
void            sit_snapshot_push_cross_fade            (SitSnapshot            *snapshot,
                                                         double                  progress);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
GDK_DEPRECATED_IN_4_16_FOR(SitGLArea)
void            sit_snapshot_push_gl_shader             (SitSnapshot            *snapshot,
                                                         GskGLShader            *shader,
                                                         const graphene_rect_t  *bounds,
                                                         GBytes                 *take_args);
GDK_DEPRECATED_IN_4_16_FOR(SitGLArea)
void           sit_snapshot_gl_shader_pop_texture       (SitSnapshot            *snapshot);
G_GNUC_END_IGNORE_DEPRECATIONS
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_pop                        (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_save                       (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_restore                    (SitSnapshot            *snapshot);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_transform                  (SitSnapshot            *snapshot,
                                                         GskTransform           *transform);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_transform_matrix           (SitSnapshot            *snapshot,
                                                         const graphene_matrix_t*matrix);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_translate                  (SitSnapshot            *snapshot,
                                                         const graphene_point_t *point);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_translate_3d               (SitSnapshot            *snapshot,
                                                         const graphene_point3d_t*point);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_rotate                     (SitSnapshot            *snapshot,
                                                         float                  angle);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_rotate_3d                  (SitSnapshot            *snapshot,
                                                         float                   angle,
                                                         const graphene_vec3_t  *axis);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_scale                      (SitSnapshot            *snapshot,
                                                         float                   factor_x,
                                                         float                   factor_y);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_scale_3d                   (SitSnapshot            *snapshot,
                                                         float                   factor_x,
                                                         float                   factor_y,
                                                         float                   factor_z);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_perspective                (SitSnapshot            *snapshot,
                                                         float                   depth);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_node                (SitSnapshot            *snapshot,
                                                         GskRenderNode          *node);
GDK_AVAILABLE_IN_ALL
cairo_t *       sit_snapshot_append_cairo               (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_texture             (SitSnapshot            *snapshot,
                                                         GdkTexture             *texture,
                                                         const graphene_rect_t  *bounds);
GDK_AVAILABLE_IN_4_10
void            sit_snapshot_append_scaled_texture      (SitSnapshot            *snapshot,
                                                         GdkTexture             *texture,
                                                         GskScalingFilter        filter,
                                                         const graphene_rect_t  *bounds);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_color               (SitSnapshot            *snapshot,
                                                         const GdkRGBA          *color,
                                                         const graphene_rect_t  *bounds);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_linear_gradient     (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *start_point,
                                                         const graphene_point_t *end_point,
                                                         const GskColorStop     *stops,
                                                         gsize                   n_stops);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_repeating_linear_gradient (SitSnapshot            *snapshot,
                                                               const graphene_rect_t  *bounds,
                                                               const graphene_point_t *start_point,
                                                               const graphene_point_t *end_point,
                                                               const GskColorStop     *stops,
                                                               gsize                   n_stops);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_radial_gradient     (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *center,
                                                         float                   hradius,
                                                         float                   vradius,
                                                         float                   start,
                                                         float                   end,
                                                         const GskColorStop     *stops,
                                                         gsize                   n_stops);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_repeating_radial_gradient (SitSnapshot            *snapshot,
                                                               const graphene_rect_t  *bounds,
                                                               const graphene_point_t *center,
                                                               float                   hradius,
                                                               float                   vradius,
                                                               float                   start,
                                                               float                   end,
                                                               const GskColorStop     *stops,
                                                               gsize                   n_stops);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_conic_gradient      (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         const graphene_point_t *center,
                                                         float                   rotation,
                                                         const GskColorStop     *stops,
                                                         gsize                   n_stops);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_border              (SitSnapshot            *snapshot,
                                                         const GskRoundedRect   *outline,
                                                         const float             border_width[4],
                                                         const GdkRGBA           border_color[4]);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_inset_shadow        (SitSnapshot            *snapshot,
                                                         const GskRoundedRect   *outline,
                                                         const GdkRGBA          *color,
                                                         float                   dx,
                                                         float                   dy,
                                                         float                   spread,
                                                         float                   blur_radius);
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_outset_shadow       (SitSnapshot            *snapshot,
                                                         const GskRoundedRect   *outline,
                                                         const GdkRGBA          *color,
                                                         float                   dx,
                                                         float                   dy,
                                                         float                   spread,
                                                         float                   blur_radius);
/* next function implemented in gskpango.c */
GDK_AVAILABLE_IN_ALL
void            sit_snapshot_append_layout              (SitSnapshot            *snapshot,
                                                         PangoLayout            *layout,
                                                         const GdkRGBA          *color);

GDK_AVAILABLE_IN_4_14
void            sit_snapshot_append_fill                (SitSnapshot            *snapshot,
                                                         GskPath                *path,
                                                         GskFillRule             fill_rule,
                                                         const GdkRGBA          *color);
GDK_AVAILABLE_IN_4_14
void            sit_snapshot_append_stroke              (SitSnapshot            *snapshot,
                                                         GskPath                *path,
                                                         const GskStroke        *stroke,
                                                         const GdkRGBA          *color);
GDK_AVAILABLE_IN_4_22
void            sit_snapshot_append_paste               (SitSnapshot            *snapshot,
                                                         const graphene_rect_t  *bounds,
                                                         gsize                   nth);

G_END_DECLS

