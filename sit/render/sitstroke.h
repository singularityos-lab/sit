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


#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_STROKE (sit_stroke_get_type ())

SIT_AVAILABLE_IN_4_14
GType                   sit_stroke_get_type                     (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_14
SitStroke *             sit_stroke_new                          (float                   line_width);
SIT_AVAILABLE_IN_4_14
SitStroke *             sit_stroke_copy                         (const SitStroke        *other);
SIT_AVAILABLE_IN_4_14
void                    sit_stroke_free                         (SitStroke              *self);

SIT_AVAILABLE_IN_4_14
gboolean                sit_stroke_equal                        (gconstpointer           stroke1,
                                                                 gconstpointer           stroke2);

SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_line_width               (SitStroke              *self,
                                                                 float                   line_width);
SIT_AVAILABLE_IN_4_14
float                   sit_stroke_get_line_width               (const SitStroke        *self);
SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_line_cap                 (SitStroke              *self,
                                                                 SitLineCap              line_cap);
SIT_AVAILABLE_IN_4_14
SitLineCap              sit_stroke_get_line_cap                 (const SitStroke        *self);
SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_line_join                (SitStroke              *self,
                                                                 SitLineJoin             line_join);
SIT_AVAILABLE_IN_4_14
SitLineJoin             sit_stroke_get_line_join                (const SitStroke        *self);

SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_miter_limit              (SitStroke              *self,
                                                                 float                   limit);
SIT_AVAILABLE_IN_4_14
float                   sit_stroke_get_miter_limit              (const SitStroke        *self);

SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_dash                     (SitStroke              *self,
                                                                 const float            *dash,
                                                                 gsize                   n_dash);
SIT_AVAILABLE_IN_4_14
const float *           sit_stroke_get_dash                     (const SitStroke        *self,
                                                                 gsize                  *n_dash);

SIT_AVAILABLE_IN_4_14
void                    sit_stroke_set_dash_offset              (SitStroke              *self,
                                                                 float                   offset);
SIT_AVAILABLE_IN_4_14
float                   sit_stroke_get_dash_offset              (const SitStroke        *self);

SIT_AVAILABLE_IN_4_14
void                    sit_stroke_to_cairo                     (const SitStroke        *self,
                                                                 cairo_t                *cr);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStroke, sit_stroke_free)

G_END_DECLS
