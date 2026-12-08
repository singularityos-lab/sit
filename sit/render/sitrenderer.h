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
#include <sit/render/sitrendernode.h>

G_BEGIN_DECLS

#define SIT_TYPE_RENDERER (sit_renderer_get_type ())

#define SIT_RENDERER(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_RENDERER, SitRenderer))
#define SIT_IS_RENDERER(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_RENDERER))

typedef struct _SitRendererClass        SitRendererClass;

SIT_AVAILABLE_IN_ALL
GType sit_renderer_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRenderer *           sit_renderer_new_for_surface            (SitSurface               *surface);

SIT_AVAILABLE_IN_ALL
SitSurface *            sit_renderer_get_surface                (SitRenderer             *renderer);

SIT_AVAILABLE_IN_ALL
gboolean                sit_renderer_realize                    (SitRenderer             *renderer,
                                                                 SitSurface              *surface,
                                                                 GError                 **error);
SIT_AVAILABLE_IN_4_14
gboolean                sit_renderer_realize_for_display        (SitRenderer             *renderer,
                                                                 SitDisplay              *display,
                                                                 GError                 **error);
SIT_AVAILABLE_IN_ALL
void                    sit_renderer_unrealize                  (SitRenderer             *renderer);
SIT_AVAILABLE_IN_ALL
gboolean                sit_renderer_is_realized                (SitRenderer             *renderer);

SIT_AVAILABLE_IN_ALL
SitTexture *            sit_renderer_render_texture             (SitRenderer             *renderer,
                                                                 SitRenderNode           *root,
                                                                 const graphene_rect_t   *viewport);

SIT_AVAILABLE_IN_ALL
void                    sit_renderer_render                     (SitRenderer             *renderer,
                                                                 SitRenderNode           *root,
                                                                 const cairo_region_t    *region);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRenderer, g_object_unref)

G_END_DECLS

