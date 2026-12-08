/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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

/**
 * SIT_ROUNDED_RECT_INIT:
 * @_x: the X coordinate of the origin
 * @_y: the Y coordinate of the origin
 * @_w: the width
 * @_h: the height
 *
 * Initializes a `SitRoundedRect` when declaring it.
 *
 * All corner sizes will be initialized to 0.
 */
#define SIT_ROUNDED_RECT_INIT(_x,_y,_w,_h)       (SitRoundedRect) { .bounds = GRAPHENE_RECT_INIT(_x,_y,_w,_h), \
                                                                    .corner = { \
                                                                       GRAPHENE_SIZE_INIT(0, 0),\
                                                                       GRAPHENE_SIZE_INIT(0, 0),\
                                                                       GRAPHENE_SIZE_INIT(0, 0),\
                                                                       GRAPHENE_SIZE_INIT(0, 0),\
                                                                    }}

struct _SitRoundedRect
{
  graphene_rect_t bounds;

  graphene_size_t corner[4];
};

SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_init                   (SitRoundedRect           *self,
                                                                 const graphene_rect_t    *bounds,
                                                                 const graphene_size_t    *top_left,
                                                                 const graphene_size_t    *top_right,
                                                                 const graphene_size_t    *bottom_right,
                                                                 const graphene_size_t    *bottom_left);
SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_init_copy              (SitRoundedRect           *self,
                                                                 const SitRoundedRect     *src);
SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_init_from_rect         (SitRoundedRect           *self,
                                                                 const graphene_rect_t    *bounds,
                                                                 float                     radius);

SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_normalize              (SitRoundedRect           *self);

SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_offset                 (SitRoundedRect           *self,
                                                                 float                     dx,
                                                                 float                     dy);
SIT_AVAILABLE_IN_ALL
SitRoundedRect *        sit_rounded_rect_shrink                 (SitRoundedRect           *self,
                                                                 float                     top,
                                                                 float                     right,
                                                                 float                     bottom,
                                                                 float                     left);

SIT_AVAILABLE_IN_ALL
gboolean                sit_rounded_rect_is_rectilinear         (const SitRoundedRect     *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean                sit_rounded_rect_contains_point         (const SitRoundedRect     *self,
                                                                 const graphene_point_t   *point) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean                sit_rounded_rect_contains_rect          (const SitRoundedRect     *self,
                                                                 const graphene_rect_t    *rect) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean                sit_rounded_rect_intersects_rect        (const SitRoundedRect     *self,
                                                                 const graphene_rect_t    *rect) G_GNUC_PURE;

G_END_DECLS

