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

#include <sit/render.h>

G_BEGIN_DECLS

#define SIT_TYPE_RENDERER_PAINTABLE (sit_renderer_paintable_get_type ())

G_DECLARE_FINAL_TYPE (SitRendererPaintable, sit_renderer_paintable, SIT, RENDERER_PAINTABLE, GObject)

SitPaintable *  sit_renderer_paintable_new                (SitRenderer          *renderer,
                                                           SitPaintable         *paintable);

void            sit_renderer_paintable_set_renderer       (SitRendererPaintable *self,
                                                           SitRenderer          *renderer);
SitRenderer *   sit_renderer_paintable_get_renderer       (SitRendererPaintable *self) G_GNUC_PURE;
void            sit_renderer_paintable_set_paintable      (SitRendererPaintable *self,
                                                           SitPaintable         *paintable);
SitPaintable *  sit_renderer_paintable_get_paintable      (SitRendererPaintable *self) G_GNUC_PURE;

G_END_DECLS
