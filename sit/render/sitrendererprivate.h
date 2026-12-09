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

#include "sitrenderer.h"
#include "sitrenderdebugprivate.h"
#include "sitoffloadprivate.h"

G_BEGIN_DECLS

#define SIT_RENDERER_CLASS(klass)	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_RENDERER, SitRendererClass))
#define SIT_IS_RENDERER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_RENDERER))
#define SIT_RENDERER_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_RENDERER, SitRendererClass))

struct _SitRenderer
{
  GObject parent_instance;
};

struct _SitRendererClass
{
  GObjectClass parent_class;

  gboolean supports_offload;

  gboolean             (* realize)                              (SitRenderer            *renderer,
                                                                 SitDisplay             *display,
                                                                 SitSurface             *surface,
                                                                 gboolean                attach,
                                                                 GError                **error);
  void                 (* unrealize)                            (SitRenderer            *renderer);

  SitTexture *         (* render_texture)                       (SitRenderer            *renderer,
                                                                 SitRenderNode          *root,
                                                                 const graphene_rect_t  *viewport);
  void                 (* render)                               (SitRenderer            *renderer,
                                                                 SitRenderNode          *root,
                                                                 const cairo_region_t   *invalid);
};

SitRenderer *           sit_renderer_new_for_surface_full       (SitSurface             *surface,
                                                                 gboolean                attach);

SitRenderDebugFlags           sit_renderer_get_debug_flags            (SitRenderer    *renderer);
void                    sit_renderer_set_debug_flags            (SitRenderer    *renderer,
                                                                 SitRenderDebugFlags   flags);

G_END_DECLS

