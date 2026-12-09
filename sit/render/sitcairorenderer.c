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

#include "config.h"

#include "sitcairorenderer.h"

#include "sitrenderdebugprivate.h"
#include "sitrendererprivate.h"
#include "sitrendernodeprivate.h"
#include "sit/display/sitcolorstateprivate.h"
#include "sit/display/sitdrawcontextprivate.h"
#include "sit/display/sittextureprivate.h"

typedef struct {
  GQuark cpu_time;
  GQuark gpu_time;
} ProfileTimers;

struct _SitCairoRenderer
{
  SitRenderer parent_instance;

  SitCairoContext *cairo_context;

  ProfileTimers profile_timers;
};

struct _SitCairoRendererClass
{
  SitRendererClass parent_class;
};

G_DEFINE_TYPE (SitCairoRenderer, sit_cairo_renderer, SIT_TYPE_RENDERER)

static gboolean
sit_cairo_renderer_realize (SitRenderer  *renderer,
                            SitDisplay   *display,
                            SitSurface   *surface,
                            gboolean      attach,
                            GError      **error)
{
  SitCairoRenderer *self = SIT_CAIRO_RENDERER (renderer);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  if (surface)
    self->cairo_context = sit_surface_create_cairo_context (surface);
G_GNUC_END_IGNORE_DEPRECATIONS
  if (attach && !sit_draw_context_attach (SIT_DRAW_CONTEXT (self->cairo_context), error))
    {
      g_clear_object (&self->cairo_context);
      return FALSE;
    }

  return TRUE;
}

static void
sit_cairo_renderer_unrealize (SitRenderer *renderer)
{
  SitCairoRenderer *self = SIT_CAIRO_RENDERER (renderer);

  if (self->cairo_context)
    {
      sit_draw_context_detach (SIT_DRAW_CONTEXT (self->cairo_context));

      g_clear_object (&self->cairo_context);
    }
}

static SitTexture *
sit_cairo_renderer_render_texture (SitRenderer           *renderer,
                                   SitRenderNode         *root,
                                   const graphene_rect_t *viewport)
{
  SitTexture *texture;
  cairo_surface_t *surface;
  cairo_t *cr;
  int width, height;
  /* limit from cairo's source code */
#define MAX_IMAGE_SIZE 32767

  width = ceil (viewport->size.width);
  height = ceil (viewport->size.height);
  if (width > MAX_IMAGE_SIZE || height > MAX_IMAGE_SIZE)
    {
      gsize x, y, size, stride;
      GBytes *bytes;
      guchar *data;

      stride = width * 4;
      size = stride * height;
      data = g_malloc_n (stride, height);

      for (y = 0; y < height; y += MAX_IMAGE_SIZE)
        {
          for (x = 0; x < width; x += MAX_IMAGE_SIZE)
            {
              texture = sit_cairo_renderer_render_texture (renderer, root, 
                                                           &GRAPHENE_RECT_INIT (x, y,
                                                                                MIN (MAX_IMAGE_SIZE, viewport->size.width - x),
                                                                                MIN (MAX_IMAGE_SIZE, viewport->size.height - y)));
              sit_texture_download (texture,
                                    data + stride * y + x * 4,
                                    stride);
              g_object_unref (texture);
            }
        }

      bytes = g_bytes_new_take (data, size);
      texture = sit_memory_texture_new (width, height, SIT_MEMORY_DEFAULT, bytes, stride);
      g_bytes_unref (bytes);
      return texture;
    }

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);
  cr = cairo_create (surface);

  cairo_translate (cr, - viewport->origin.x, - viewport->origin.y);

  sit_render_node_draw_with_color_state (root, cr, SIT_COLOR_STATE_SRGB);

  cairo_destroy (cr);

  texture = sit_texture_new_for_surface (surface);
  cairo_surface_destroy (surface);

  return texture;
}

static void
sit_cairo_renderer_render (SitRenderer          *renderer,
                           SitRenderNode        *root,
                           const cairo_region_t *region)
{
  SitCairoRenderer *self = SIT_CAIRO_RENDERER (renderer);
  graphene_rect_t opaque_tmp;
  const graphene_rect_t *opaque;
  cairo_t *cr;

  if (sit_render_node_get_opaque_rect (root, &opaque_tmp))
    opaque = &opaque_tmp;
  else
    opaque = NULL;
  sit_draw_context_begin_frame_full (SIT_DRAW_CONTEXT (self->cairo_context),
                                     NULL,
                                     SIT_MEMORY_U8,
                                     region,
                                     opaque);
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  cr = sit_cairo_context_cairo_create (self->cairo_context);
G_GNUC_END_IGNORE_DEPRECATIONS

  g_return_if_fail (cr != NULL);

  if (SIT_RENDERER_DEBUG_CHECK (renderer, GEOMETRY))
    {
      SitSurface *surface = sit_renderer_get_surface (renderer);

      cairo_save (cr);
      cairo_set_operator (cr, CAIRO_OPERATOR_OVER);
      cairo_rectangle (cr,
                       0, 0,
                       sit_surface_get_width (surface), sit_surface_get_height (surface));
      cairo_set_source_rgba (cr, 0, 0, 0.85, 0.5);
      cairo_stroke (cr);
      cairo_restore (cr);
    }

  sit_render_node_draw_with_color_state (root, cr, sit_draw_context_get_color_state (SIT_DRAW_CONTEXT (self->cairo_context)));

  cairo_destroy (cr);

  sit_draw_context_end_frame_full (SIT_DRAW_CONTEXT (self->cairo_context), NULL);
}

static void
sit_cairo_renderer_class_init (SitCairoRendererClass *klass)
{
  SitRendererClass *renderer_class = SIT_RENDERER_CLASS (klass);

  renderer_class->realize = sit_cairo_renderer_realize;
  renderer_class->unrealize = sit_cairo_renderer_unrealize;
  renderer_class->render = sit_cairo_renderer_render;
  renderer_class->render_texture = sit_cairo_renderer_render_texture;
}

static void
sit_cairo_renderer_init (SitCairoRenderer *self)
{
}

/**
 * sit_cairo_renderer_new:
 *
 * Creates a new Cairo renderer.
 *
 * The Cairo renderer is the fallback renderer drawing in ways similar
 * to how SIT 3 drew its content. Its primary use is as comparison tool.
 *
 * The Cairo renderer is incomplete. It cannot render 3D transformed
 * content and will instead render an error marker. Its usage should be
 * avoided.
 *
 * Returns: a new Cairo renderer.
 **/
SitRenderer *
sit_cairo_renderer_new (void)
{
  return g_object_new (SIT_TYPE_CAIRO_RENDERER, NULL);
}
