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

#pragma once

#include "sit/render/sitrendersnapshot.h"

#include "sit/display/sitsubsurfaceprivate.h"
#include "sit/render/sitrendernodeprivate.h"
/* for SitRepeat */
#include "sit/render/sitgradientprivate.h"
#include "sit/render/sitshadownodeprivate.h"

G_BEGIN_DECLS

void                    sit_snapshot_append_text                (SitSnapshot            *snapshot,
                                                                 PangoFont              *font,
                                                                 PangoGlyphString       *glyphs,
                                                                 const SitRGBA          *color,
                                                                 float                   x,
                                                                 float                   y);
void                    sit_snapshot_add_text                   (SitSnapshot            *snapshot,
                                                                 PangoFont              *font,
                                                                 PangoGlyphString       *glyphs,
                                                                 const SitColor         *color,
                                                                 float                   x,
                                                                 float                   y);

void                    sit_snapshot_add_layout                 (SitSnapshot            *snapshot,
                                                                 PangoLayout            *layout,
                                                                 const SitColor         *color);

void                    sit_snapshot_push_collect               (SitSnapshot            *snapshot);
SitRenderNode *         sit_snapshot_pop_collect                (SitSnapshot            *snapshot);

void                    sit_snapshot_push_subsurface            (SitSnapshot            *snapshot,
                                                                 SitSubsurface          *subsurface);
void                    sit_snapshot_push_repeat2               (SitSnapshot            *snapshot,
                                                                 const graphene_rect_t  *bounds,
                                                                 const graphene_rect_t  *child_bounds,
                                                                 SitRepeat               repeat);

void                    sit_snapshot_add_color                  (SitSnapshot            *snapshot,
                                                                 const SitColor         *color,
                                                                 const graphene_rect_t  *bounds);
void                    sit_snapshot_add_border                 (SitSnapshot            *snapshot,
                                                                 const SitRoundedRect   *outline,
                                                                 const float             border_width[4],
                                                                 const SitColor          border_color[4]);

void                    sit_snapshot_add_inset_shadow           (SitSnapshot            *snapshot,
                                                                 const SitRoundedRect   *outline,
                                                                 const SitColor         *color,
                                                                 const graphene_point_t *offset,
                                                                 float                   spread,
                                                                 float                   blur_radius);

void                    sit_snapshot_add_outset_shadow          (SitSnapshot            *snapshot,
                                                                 const SitRoundedRect   *outline,
                                                                 const SitColor         *color,
                                                                 const graphene_point_t *offset,
                                                                 float                   spread,
                                                                 float                   blur_radius);

void                    sit_snapshot_push_shadows               (SitSnapshot          *snapshot,
                                                                 const SitShadowEntry *shadow,
                                                                 gsize                 n_shadows);

void                    sit_snapshot_add_linear_gradient        (SitSnapshot             *snapshot,
                                                                 const graphene_rect_t   *bounds,
                                                                 const graphene_point_t  *start_point,
                                                                 const graphene_point_t  *end_point,
                                                                 const SitGradient       *gradient);
void                    sit_snapshot_add_radial_gradient        (SitSnapshot             *snapshot,
                                                                 const graphene_rect_t   *bounds,
                                                                 const graphene_point_t  *start_center,
                                                                 float                    start_radius,
                                                                 const graphene_point_t  *end_center,
                                                                 float                    end_radius,
                                                                 float                    aspect_ratio,
                                                                 const SitGradient       *gradient);

void                    sit_snapshot_add_conic_gradient         (SitSnapshot             *snapshot,
                                                                 const graphene_rect_t   *bounds,
                                                                 const graphene_point_t  *center,
                                                                 float                    rotation,
                                                                 const SitGradient       *gradient);
void                    sit_snapshot_append_node_scaled         (SitSnapshot             *snapshot,
                                                                 SitRenderNode           *node,
                                                                 graphene_rect_t         *from,
                                                                 graphene_rect_t         *to);


G_END_DECLS
