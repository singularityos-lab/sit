/*
 * Copyright © 2016  Endless 
 *             2018  Benjamin Otte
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

#include <cairo.h>
#include <sit/render/sitrenderer.h>

G_BEGIN_DECLS

#define SIT_TYPE_CAIRO_RENDERER (sit_cairo_renderer_get_type ())

#define SIT_CAIRO_RENDERER(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CAIRO_RENDERER, SitCairoRenderer))
#define SIT_IS_CAIRO_RENDERER(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CAIRO_RENDERER))
#define SIT_CAIRO_RENDERER_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CAIRO_RENDERER, SitCairoRendererClass))
#define SIT_IS_CAIRO_RENDERER_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CAIRO_RENDERER))
#define SIT_CAIRO_RENDERER_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CAIRO_RENDERER, SitCairoRendererClass))

/**
 * SitCairoRenderer:
 *
 * Renders a SIT rendernode tree with cairo.
 *
 * Since it is using cairo, this renderer cannot support
 * 3D transformations.
 */
typedef struct _SitCairoRenderer                SitCairoRenderer;
typedef struct _SitCairoRendererClass           SitCairoRendererClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_cairo_renderer_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRenderer *           sit_cairo_renderer_new                  (void);

G_END_DECLS

