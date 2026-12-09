/* SIT - The GIMP Drawing Kit
 *
 * sitglcontext-wayland.c: Wayland specific OpenGL wrappers
 *
 * Copyright © 2014  Emmanuele Bassi
 * Copyright © 2014  Alexander Larsson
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

#include "sitglcontext-wayland.h"

#include "sitdisplay-wayland.h"
#include "sitsurface-wayland-private.h"

#include "sitwaylanddisplay.h"
#include "sitwaylandglcontext.h"
#include "sitdisplaywaylandsurface.h"

#include "sitdisplayprivate.h"
#include "sitsurfaceprivate.h"
#include "sitprofilerprivate.h"

#include <glib/gi18n-lib.h>

#include <epoxy/egl.h>

/**
 * SitWaylandGLContext:
 *
 * The Wayland implementation of `SitGLContext`.
 */

struct _SitWaylandGLContext
{
  SitGLContext parent_instance;

  struct wl_egl_window *egl_window;
};

struct _SitWaylandGLContextClass
{
  SitGLContextClass parent_class;
};

G_DEFINE_TYPE (SitWaylandGLContext, sit_wayland_gl_context, SIT_TYPE_GL_CONTEXT)

static void
sit_wayland_gl_context_end_frame (SitDrawContext *draw_context,
                                  gpointer        context_data,
                                  cairo_region_t *painted)
{
  SitSurface *surface = sit_draw_context_get_surface (draw_context);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  int dx = impl->pending_buffer_offset_x;
  int dy = impl->pending_buffer_offset_y;

  impl->pending_buffer_offset_x = 0;
  impl->pending_buffer_offset_y = 0;

  sit_wayland_surface_sync (surface);
  sit_wayland_surface_request_frame (surface);

  if (wl_surface_get_version (impl->display_server.wl_surface) >=
      WL_SURFACE_OFFSET_SINCE_VERSION)
    wl_surface_offset (impl->display_server.wl_surface, dx, dy);

  /* We should do this when setting up the EGLSurface, but we don't make_current then */
  eglSwapInterval (sit_display_get_egl_display (sit_draw_context_get_display (draw_context)), 0);

  SIT_DRAW_CONTEXT_CLASS (sit_wayland_gl_context_parent_class)->end_frame (draw_context, context_data, painted);

  sit_wayland_surface_notify_committed (surface);
}

static void
sit_wayland_gl_context_empty_frame (SitDrawContext *draw_context)
{
  SitSurface *surface = sit_draw_context_get_surface (draw_context);

  sit_wayland_surface_handle_empty_frame (surface);
}

static gboolean
sit_wayland_gl_context_surface_attach (SitDrawContext  *context,
                                       GError         **error)
{
  SitWaylandGLContext *self = SIT_WAYLAND_GL_CONTEXT (context);
  SitGLContext *gl_context = SIT_GL_CONTEXT (context);
  SitSurface *surface;
  guint width, height;

  g_assert (self->egl_window == NULL);

  surface = sit_draw_context_get_surface (context);

  sit_draw_context_get_buffer_size (context, &width, &height);
  self->egl_window = wl_egl_window_create (sit_wayland_surface_get_wl_surface (surface),
                                           width, height);
  sit_gl_context_set_egl_native_window (gl_context, self->egl_window);

  return TRUE;
}

static void
sit_wayland_gl_context_surface_detach (SitDrawContext *context)
{
  SitWaylandGLContext *self = SIT_WAYLAND_GL_CONTEXT (context);

  SIT_DRAW_CONTEXT_CLASS (sit_wayland_gl_context_parent_class)->surface_detach (context);

  g_clear_pointer (&self->egl_window, wl_egl_window_destroy);
}

static void
sit_wayland_gl_context_surface_resized (SitDrawContext *context)
{
  SitWaylandGLContext *self = SIT_WAYLAND_GL_CONTEXT (context);

  if (self->egl_window)
    {
      guint w, h;
      sit_draw_context_get_buffer_size (context, &w, &h);
      SIT_DISPLAY_NOTE_FOR (sit_draw_context_get_display (context), OPENGL,
                         "Resizing EGL window to %d %d",
                         w, h);
      wl_egl_window_resize (self->egl_window, w, h, 0, 0);
    }
}

static void
sit_wayland_gl_context_class_init (SitWaylandGLContextClass *klass)
{
  SitDrawContextClass *draw_context_class = SIT_DRAW_CONTEXT_CLASS (klass);
  SitGLContextClass *context_class = SIT_GL_CONTEXT_CLASS (klass);

  draw_context_class->end_frame = sit_wayland_gl_context_end_frame;
  draw_context_class->empty_frame = sit_wayland_gl_context_empty_frame;
  draw_context_class->surface_attach = sit_wayland_gl_context_surface_attach;
  draw_context_class->surface_detach = sit_wayland_gl_context_surface_detach;
  draw_context_class->surface_resized = sit_wayland_gl_context_surface_resized;

  context_class->backend_type = SIT_GL_EGL;
}

static void
sit_wayland_gl_context_init (SitWaylandGLContext *self)
{
}

/**
 * sit_wayland_display_get_egl_display:
 * @display: (type SitWaylandDisplay): a Wayland display
 *
 * Retrieves the EGL display connection object for the given SIT display.
 *
 * Returns: (nullable): the EGL display
 *
 * Since: 4.4
 */
gpointer
sit_wayland_display_get_egl_display (SitDisplay *display)
{
  g_return_val_if_fail (SIT_IS_WAYLAND_DISPLAY (display), NULL);

  return sit_display_get_egl_display (display);
}

SitGLContext *
sit_wayland_display_init_gl (SitDisplay  *display,
                             GError     **error)
{
  SitWaylandDisplay *self = SIT_WAYLAND_DISPLAY (display);

  if (!sit_display_init_egl (display,
                             EGL_PLATFORM_WAYLAND_EXT,
                             self->wl_display,
                             TRUE,
                             error))
    return NULL;

  return g_object_new (SIT_TYPE_WAYLAND_GL_CONTEXT,
                       "display", display,
                       NULL);
}

