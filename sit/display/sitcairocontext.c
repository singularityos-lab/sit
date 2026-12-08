/* SIT - The GIMP Drawing Kit
 *
 * sitcairocontext.c: Cairo wrappers
 *
 * Copyright © 2018  Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcairocontext.h"

#include "sitcairocontextprivate.h"

#include "sitcairo.h"
#include "sitsurface.h"

/**
 * SitCairoContext:
 *
 * Represents the platform-specific draw context.
 *
 * `SitCairoContext`s are created for a surface using
 * [method@Sit.Surface.create_cairo_context], and the context
 * can then be used to draw on that surface.
 */

typedef struct _SitCairoContextPrivate SitCairoContextPrivate;

struct _SitCairoContextPrivate {
  gpointer unused;
};

G_DEFINE_ABSTRACT_TYPE_WITH_CODE (SitCairoContext, sit_cairo_context, SIT_TYPE_DRAW_CONTEXT,
                                  G_ADD_PRIVATE (SitCairoContext))

static void
sit_cairo_context_class_init (SitCairoContextClass *klass)
{
}

static void
sit_cairo_context_init (SitCairoContext *self)
{
}

/**
 * sit_cairo_context_cairo_create:
 * @self: a `SitCairoContext` that is currently drawing
 *
 * Retrieves a Cairo context to be used to draw on the `SitSurface`
 * of @context.
 *
 * A call to [method@Sit.DrawContext.begin_frame] with this
 * @context must have been done or this function will return %NULL.
 *
 * The returned context is guaranteed to be valid until
 * [method@Sit.DrawContext.end_frame] is called.
 *
 * Returns: (transfer full) (nullable): a Cairo context
 *   to draw on `SitSurface
 *
 * Deprecated: 4.18: Drawing content with Cairo should be done via
 *   Cairo rendernodes, not by using renderers.
 */
cairo_t *
sit_cairo_context_cairo_create (SitCairoContext *self)
{
  SitDrawContext *draw_context;
  cairo_t *cr;
  double scale;

  g_return_val_if_fail (SIT_IS_CAIRO_CONTEXT (self), NULL);

  draw_context = SIT_DRAW_CONTEXT (self);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  if (!sit_draw_context_is_in_frame (draw_context))
    return NULL;
G_GNUC_END_IGNORE_DEPRECATIONS

  cr = SIT_CAIRO_CONTEXT_GET_CLASS (self)->cairo_create (self);

  sit_cairo_region (cr, sit_draw_context_get_render_region (draw_context));
  cairo_clip (cr);

  scale = sit_surface_get_scale (sit_draw_context_get_surface (draw_context));
  cairo_scale (cr, scale, scale);

  return cr;
}

