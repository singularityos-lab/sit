/*
 * Copyright © 2023 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitsubsurface-wayland-private.h"

#include "sitmemoryformatprivate.h"
#include "sitdisplay-wayland.h"
#include "sitdmabuftextureprivate.h"
#include "sitsurface-wayland-private.h"
#include "sitsubsurfaceprivate.h"
#include "sitdisplaydebugprivate.h"
#include "sitglcontextprivate.h"
#include "sitgltextureprivate.h"
#include "sit/render/sitrectprivate.h"
#include "sitshm-private.h"

#include "sitdmabuffourccprivate.h"

#include "linux-dmabuf-unstable-v1-client-protocol.h"

/* {{{ Utilities */

/* Note: The SitDihedral transforms are *inverses* of the corresponding
 * wl_output_transform transforms.
 *
 * This is intentional: The SitDihedral is the transform we want the
 * compositor to apply. set_buffer_transform is about *already transformed*
 * content. By telling the compositor that the content is already transformed
 * by the inverse of the SitDihedral, we get it to apply the transform we want.
 */
static inline enum wl_output_transform
sit_texture_transform_to_wl (SitDihedral transform)
{
  enum wl_output_transform tf;

  if (transform == SIT_DIHEDRAL_FLIPPED_90)
    tf = WL_OUTPUT_TRANSFORM_FLIPPED_270;
  else if (transform == SIT_DIHEDRAL_FLIPPED_270)
    tf = WL_OUTPUT_TRANSFORM_FLIPPED_90;
  else
    tf = (enum wl_output_transform) transform;
  return tf;
}

static inline SitDihedral
wl_output_transform_to_sit (enum wl_output_transform transform)
{
  SitDihedral tf;

  if (transform == WL_OUTPUT_TRANSFORM_FLIPPED_90)
    tf = SIT_DIHEDRAL_FLIPPED_270;
  else if (transform == WL_OUTPUT_TRANSFORM_FLIPPED_270)
    tf = SIT_DIHEDRAL_FLIPPED_90;
  else
    tf = (SitDihedral) transform;
  return tf;
}

G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_NORMAL == (int) SIT_DIHEDRAL_NORMAL);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_90 == (int) SIT_DIHEDRAL_90);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_180 == (int) SIT_DIHEDRAL_180);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_270 == (int) SIT_DIHEDRAL_270);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_FLIPPED == (int) SIT_DIHEDRAL_FLIPPED);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_FLIPPED_90 == (int) SIT_DIHEDRAL_FLIPPED_90);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_FLIPPED_180 == (int) SIT_DIHEDRAL_FLIPPED_180);
G_STATIC_ASSERT ((int) WL_OUTPUT_TRANSFORM_FLIPPED_270 == (int) SIT_DIHEDRAL_FLIPPED_270);

/* }}} */
/* {{{ Dmabuf buffer handling */

static void
dmabuf_buffer_release (void             *data,
                       struct wl_buffer *buffer)
{
  SitTexture *texture = data;

  g_object_unref (texture);
  g_clear_pointer (&buffer, wl_buffer_destroy);
}

static const struct wl_buffer_listener dmabuf_buffer_listener = {
  dmabuf_buffer_release,
};

typedef struct {
  struct wl_buffer *buffer;
  gboolean done;
} CreateBufferData;

static void
params_buffer_created (void                              *data,
                       struct zwp_linux_buffer_params_v1 *params,
                       struct wl_buffer                  *buffer)
{
  CreateBufferData *cd = data;

  cd->buffer = buffer;
  cd->done = TRUE;
}

static void
params_buffer_failed (void                              *data,
                      struct zwp_linux_buffer_params_v1 *params)
{
  CreateBufferData *cd = data;

  cd->buffer = NULL;
  cd->done = TRUE;
}

static const struct zwp_linux_buffer_params_v1_listener params_listener = {
  params_buffer_created,
  params_buffer_failed,
};

static struct wl_buffer *
get_dmabuf_wl_buffer (SitWaylandSubsurface            *self,
                      const SitDmabuf                 *dmabuf,
                      int                              width,
                      int                              height,
                      const struct wl_buffer_listener *listener,
                      void *                           data)
{
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SUBSURFACE (self)->parent));
  struct zwp_linux_buffer_params_v1 *params;
  struct wl_buffer *buffer;
  CreateBufferData cd = { NULL, FALSE };
  struct wl_event_queue *event_queue;

  if (display->linux_dmabuf == NULL)
    return NULL;

  params = zwp_linux_dmabuf_v1_create_params (display->linux_dmabuf);

  for (gsize i = 0; i < dmabuf->n_planes; i++)
    zwp_linux_buffer_params_v1_add (params,
                                    dmabuf->planes[i].fd,
                                    i,
                                    dmabuf->planes[i].offset,
                                    dmabuf->planes[i].stride,
                                    dmabuf->modifier >> 32,
                                    dmabuf->modifier & 0xffffffff);

  event_queue = wl_display_create_queue (display->wl_display);

  wl_proxy_set_queue ((struct wl_proxy *) params, event_queue);

  zwp_linux_buffer_params_v1_add_listener (params, &params_listener, &cd);

  zwp_linux_buffer_params_v1_create (params,
                                     width,
                                     height,
                                     dmabuf->fourcc,
                                     0);

  while (!cd.done)
    sit_wayland_display_dispatch_queue (SIT_DISPLAY (display), event_queue);

  zwp_linux_buffer_params_v1_destroy (params);

  buffer = cd.buffer;

  if (buffer)
    {
      wl_proxy_set_queue ((struct wl_proxy *) buffer, NULL);
      wl_buffer_add_listener (buffer, listener, data);
    }
  else
    {
      listener->release (data, NULL);
    }

  wl_event_queue_destroy (event_queue);

  return buffer;
}

static struct wl_buffer *
get_dmabuf_texture_wl_buffer (SitWaylandSubsurface *self,
                              SitTexture           *texture)
{
  return get_dmabuf_wl_buffer (self,
                               sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture)),
                               sit_texture_get_width (texture),
                               sit_texture_get_height (texture),
                               &dmabuf_buffer_listener,
                               g_object_ref (texture));
}

/* }}} */
/* {{{ GL texture buffer handling */

typedef struct {
  SitTexture *texture;
  SitDmabuf dmabuf;
} GLBufferData;

static void
gl_buffer_release (void             *data,
                   struct wl_buffer *buffer)
{
  GLBufferData *gldata = data;

  g_object_unref (gldata->texture);
  sit_dmabuf_close_fds (&gldata->dmabuf);
  g_free (gldata);

  if (buffer)
    wl_buffer_destroy (buffer);
}

static const struct wl_buffer_listener gl_buffer_listener = {
  gl_buffer_release,
};

static struct wl_buffer *
get_gl_texture_wl_buffer (SitWaylandSubsurface *self,
                          SitTexture           *texture,
                          SitDmabuf            *dmabuf)
{
  GLBufferData gldata;

  gldata.dmabuf = *dmabuf;
  gldata.texture = g_object_ref (texture);

  return get_dmabuf_wl_buffer (self,
                               &gldata.dmabuf,
                               sit_texture_get_width (texture),
                               sit_texture_get_height (texture),
                               &gl_buffer_listener,
                               g_memdup2 (&gldata, sizeof (gldata)));
}

static gboolean
export_gl_texture_as_dmabuf (SitDisplay *display,
                             SitTexture *texture,
                             SitDmabuf  *dmabuf)
{
  SitGLTexture *gltexture = SIT_GL_TEXTURE (texture);
  SitGLContext *glcontext;

  dmabuf->n_planes = 0;

  glcontext = sit_display_get_gl_context (display);
  if (glcontext == NULL ||
      !sit_gl_context_is_shared (glcontext, sit_gl_texture_get_context (gltexture)))
    return FALSE;

  /* Can we avoid this when a right context is current already? */
  sit_gl_context_make_current (glcontext);

  return sit_gl_context_export_dmabuf (glcontext,
                                       sit_gl_texture_get_id (gltexture),
                                       dmabuf);
}

/* }}} */
/* {{{ General texture buffer handling */

static gboolean
get_texture_info (SitWaylandSubsurface *self,
                  SitTexture           *texture,
                  uint32_t             *out_fourcc,
                  gboolean             *out_premultiplied,
                  SitDmabuf            *out_dmabuf)
{
  SitDisplay *display = sit_surface_get_display (SIT_SUBSURFACE (self)->parent);
  gboolean done = FALSE;

  /* We only return dmabuf information for GL textures.
   * In other cases, we set n_planes to 0.
   */
  out_dmabuf->n_planes = 0;

  if (SIT_IS_DMABUF_TEXTURE (texture))
    {
      const SitDmabuf *dmabuf;

      dmabuf = sit_dmabuf_texture_get_dmabuf (SIT_DMABUF_TEXTURE (texture));
      *out_fourcc = dmabuf->fourcc;
      *out_premultiplied = sit_memory_format_alpha (sit_texture_get_format (texture)) == SIT_MEMORY_ALPHA_PREMULTIPLIED;
      done = TRUE;
    }
  else if (SIT_IS_GL_TEXTURE (texture))
    {
      done = export_gl_texture_as_dmabuf (display, texture, out_dmabuf);
      *out_fourcc = out_dmabuf->fourcc;
      *out_premultiplied = sit_memory_format_alpha (sit_texture_get_format (texture)) == SIT_MEMORY_ALPHA_PREMULTIPLIED;
    }

  if (!done && SIT_DISPLAY_NOTE_ENABLED_FOR (display, FORCE_OFFLOAD))
    {
      SitMemoryFormat format = sit_texture_get_format (texture);

      done = TRUE;
      if (format == SIT_MEMORY_G8_B8R8_420)
        *out_fourcc = DRM_FORMAT_NV12;
      else if (sit_memory_format_alpha (format) == SIT_MEMORY_ALPHA_OPAQUE)
        *out_fourcc = DRM_FORMAT_RGBX8888;
      else
        *out_fourcc = DRM_FORMAT_RGBA8888;
      *out_premultiplied = sit_memory_format_alpha (format) == SIT_MEMORY_ALPHA_PREMULTIPLIED;
    }

  return done;
}

static struct wl_buffer *
get_wl_buffer_from_info (SitWaylandSubsurface *self,
                         SitTexture           *texture,
                         SitDmabuf            *dmabuf)
{
  SitDisplay *display = sit_surface_get_display (SIT_SUBSURFACE (self)->parent);
  struct wl_buffer *buffer = NULL;

  if (SIT_IS_DMABUF_TEXTURE (texture))
    buffer = get_dmabuf_texture_wl_buffer (self, texture);
  else if (SIT_IS_GL_TEXTURE (texture) && dmabuf->n_planes > 0)
    buffer = get_gl_texture_wl_buffer (self, texture, dmabuf);

  if (!buffer && SIT_DISPLAY_NOTE_ENABLED_FOR (display, FORCE_OFFLOAD))
    buffer = _sit_wayland_shm_texture_get_wl_buffer (SIT_WAYLAND_DISPLAY (display), texture);

  return buffer;
}

/* }}} */
/* {{{ Single-pixel buffer handling */

static void
sp_buffer_release (void             *data,
                   struct wl_buffer *buffer)
{
  wl_buffer_destroy (buffer);
}

static const struct wl_buffer_listener sp_buffer_listener = {
  sp_buffer_release,
};

static struct wl_buffer *
get_sp_buffer (SitWaylandSubsurface *self)
{
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (SIT_SUBSURFACE (self)->parent));
  struct wl_buffer *buffer = NULL;

  if (display->single_pixel_buffer)
    buffer = wp_single_pixel_buffer_manager_v1_create_u32_rgba_buffer (display->single_pixel_buffer,
                                                                       0, 0, 0, 0xffffffffU);

  if (buffer)
    wl_buffer_add_listener (buffer, &sp_buffer_listener, self);

  return buffer;
}

/* }}} */
/* {{{ Attach vfunc helpers */

static void
ensure_bg_surface (SitWaylandSubsurface *self)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (SIT_SUBSURFACE (self)->parent);
  SitDisplay *display = sit_surface_get_display (SIT_SUBSURFACE (self)->parent);
  SitWaylandDisplay *disp = SIT_WAYLAND_DISPLAY (display);
  struct wl_region *region;

  if (self->bg_surface)
    return;

  self->bg_surface = wl_compositor_create_surface (disp->compositor);
  self->bg_subsurface = wl_subcompositor_get_subsurface (disp->subcompositor,
                                                         self->bg_surface,
                                                         impl->display_server.wl_surface);
  self->bg_viewport = wp_viewporter_get_viewport (disp->viewporter, self->bg_surface);

  /* We are opaque */
  wl_surface_set_opaque_region (self->bg_surface, self->opaque_region);

  /* No input, please */
  region = wl_compositor_create_region (disp->compositor);
  wl_surface_set_input_region (self->bg_surface, region);
  wl_region_destroy (region);
}

static inline gboolean
scaled_rect_is_integral (const graphene_rect_t *rect,
                         float                  scale,
                         graphene_rect_t       *device_rect)
{
  cairo_rectangle_int_t device_int;

  sit_rect_scale (rect, scale, scale, device_rect);

  device_int.x = device_rect->origin.x;
  device_int.y = device_rect->origin.y;
  device_int.width = device_rect->size.width;
  device_int.height = device_rect->size.height;

  return device_int.x == device_rect->origin.x &&
         device_int.y == device_rect->origin.y &&
         device_int.width == device_rect->size.width &&
         device_int.height == device_rect->size.height;
}

static gboolean
update_dest (SitWaylandSubsurface  *self,
             const graphene_rect_t *dest)
{
  if (self->dest.x != dest->origin.x ||
      self->dest.y != dest->origin.y ||
      self->dest.width != dest->size.width ||
      self->dest.height != dest->size.height)
    {
      self->dest.x = dest->origin.x;
      self->dest.y = dest->origin.y;
      self->dest.width = dest->size.width;
      self->dest.height = dest->size.height;
      return TRUE;
    }
  return FALSE;
}

static gboolean
update_source (SitWaylandSubsurface  *self,
               const graphene_rect_t *source)
{
  if (!sit_rect_equal (&self->source, source))
    {
      self->source.origin.x = source->origin.x;
      self->source.origin.y = source->origin.y;
      self->source.size.width = source->size.width;
      self->source.size.height = source->size.height;
      return TRUE;
    }
  return FALSE;
}

static gboolean
update_transform (SitWaylandSubsurface *self,
                  SitDihedral           transform)
{
  enum wl_output_transform tf;

  tf = sit_texture_transform_to_wl (transform);
  if (self->transform != tf)
    {
      self->transform = tf;
      return TRUE;
    }
  return FALSE;
}

static gboolean
update_background (SitWaylandSubsurface  *self,
                   const graphene_rect_t *background)
{
  gboolean background_changed;

  if (background)
    {
      background_changed =
          !self->bg_attached ||
          self->bg_rect.x != background->origin.x ||
          self->bg_rect.y != background->origin.y ||
          self->bg_rect.width != background->size.width ||
          self->bg_rect.height != background->size.height;
      self->bg_rect.x = background->origin.x;
      self->bg_rect.y = background->origin.y;
      self->bg_rect.width = background->size.width;
      self->bg_rect.height = background->size.height;
    }
  else
    {
      background_changed = self->bg_attached;
      self->bg_rect.x = 0;
      self->bg_rect.y = 0;
      self->bg_rect.width = 0;
      self->bg_rect.height = 0;
    }

  return background_changed;
}

/* }}} */
/* {{{ The big, beautiful attach vfunc */

static gboolean
sit_wayland_subsurface_attach (SitSubsurface         *sub,
                               SitTexture            *texture,
                               const graphene_rect_t *source,
                               const graphene_rect_t *dest,
                               SitDihedral            transform,
                               const graphene_rect_t *background,
                               gboolean               above,
                               SitSubsurface         *sibling)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);
  SitWaylandSurface *parent = SIT_WAYLAND_SURFACE (sub->parent);
  SitWaylandDisplay *display = SIT_WAYLAND_DISPLAY (sit_surface_get_display (sub->parent));
  SitDmabuf dmabuf = { .n_planes = 0, };
  struct wl_buffer *buffer = NULL;
  gboolean result = FALSE;
  SitWaylandSubsurface *sib = sibling ? SIT_WAYLAND_SUBSURFACE (sibling) : NULL;
  gboolean will_be_above;
  double scale;
  graphene_rect_t device_rect;
  gboolean has_background;
  gboolean dest_changed = FALSE;
  gboolean source_changed = FALSE;
  gboolean transform_changed = FALSE;
  gboolean stacking_changed = FALSE;
  gboolean needs_commit = FALSE;
  gboolean background_changed = FALSE;
  gboolean needs_bg_commit = FALSE;
  gboolean color_changed = FALSE;
  gboolean transparent_changed = FALSE;
  uint32_t fourcc = 0;
  gboolean premultiplied = TRUE;
  gboolean was_transparent;
  gboolean is_transparent;
  GError *error = NULL;

  if (sub->parent == NULL)
    {
      g_warning ("Can't attach to destroyed subsurface %p", self);
      return FALSE;
    }

  if (sibling)
    will_be_above = sibling->above_parent;
  else
    will_be_above = above;

  if (sibling != sit_subsurface_get_sibling (sub, above) ||
      will_be_above != sit_subsurface_is_above_parent (sub))
    stacking_changed = TRUE;

  dest_changed = update_dest (self, dest);
  source_changed = update_source (self, source);
  transform_changed = update_transform (self, transform);
  if (self->texture)
    {
      was_transparent = sit_memory_format_alpha (sit_texture_get_format (self->texture)) != SIT_MEMORY_ALPHA_OPAQUE;
    }
  else
    {
      dest_changed = TRUE;
      source_changed = TRUE;
      transform_changed = TRUE;
      stacking_changed = TRUE;
      was_transparent = FALSE;
    }

  if (texture)
    is_transparent = sit_memory_format_alpha (sit_texture_get_format (texture)) != SIT_MEMORY_ALPHA_OPAQUE;
  else
    is_transparent = TRUE;

  transparent_changed = is_transparent != was_transparent;
  background_changed = update_background (self, background);

  has_background = self->bg_rect.width > 0 && self->bg_rect.height > 0;

  scale = sit_fractional_scale_to_double (&parent->scale);

  if (!scaled_rect_is_integral (dest, 1, &device_rect))
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Non-integral coordinates %g %g %g %g",
                         self,
                         dest->origin.x, dest->origin.y,
                         dest->size.width, dest->size.height);
    }
  else if (!scaled_rect_is_integral (dest, scale, &device_rect))
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Non-integral device coordinates %g %g %g %g (scale %.2f)",
                         self,
                         device_rect.origin.x, device_rect.origin.y,
                         device_rect.size.width, device_rect.size.height,
                         scale);
    }
  else if (background && !scaled_rect_is_integral (background, 1, &device_rect))
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Non-integral background coordinates %g %g %g %g",
                         self,
                         background->origin.x, background->origin.y,
                         background->size.width, background->size.height);
    }
  else if (background && !scaled_rect_is_integral (background, scale, &device_rect))
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Non-integral background device coordinates %g %g %g %g (scale %.2f)",
                         self,
                         device_rect.origin.x, device_rect.origin.y,
                         device_rect.size.width, device_rect.size.height,
                         scale);
    }
  else if (!will_be_above && is_transparent && !has_background)
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Non-opaque texture (%dx%d) below",
                         self,
                         sit_texture_get_width (texture),
                         sit_texture_get_height (texture));
    }
  else if (has_background && !display->single_pixel_buffer)
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Texture has background, but no single-pixel buffer support",
                         self);
    }
  else if (texture && texture != self->texture &&
           !get_texture_info (self, texture, &fourcc, &premultiplied, &dmabuf))
    {
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Texture type not supported or export failed",
                         self);
    }
  else if (texture && texture != self->texture &&
           !sit_wayland_color_surface_can_set_color_state (self->color,
                                                           sit_texture_get_color_state (texture),
                                                           fourcc, premultiplied,
                                                           &error))
    {
      sit_dmabuf_close_fds (&dmabuf);
      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                         "[%p] 🗙 Texture colorstate %s (%.4s, %s): %s",
                         self,
                         sit_color_state_get_name (sit_texture_get_color_state (texture)),
                         (char *) &fourcc, premultiplied ? "premultiplied" : "straight",
                         error->message);
      g_error_free (error);
    }
  else
    {
      if (self->texture && texture)
        {
          color_changed = !sit_color_state_equal (sit_texture_get_color_state (self->texture),
                                                  sit_texture_get_color_state (texture)) ||
                          self->fourcc != fourcc ||
                          self->premultiplied != premultiplied;
        }
      else
        {
          color_changed = TRUE;
        }

      if (g_set_object (&self->texture, texture))
        {
          self->fourcc = fourcc;
          self->premultiplied = premultiplied;
          buffer = get_wl_buffer_from_info (self, texture, &dmabuf);
          result = buffer != NULL;
          if (result)
            SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                               "[%p] %s Attaching %s (%dx%d, %s) at %d %d %d %d%s%s%s",
                               self,
                               G_OBJECT_TYPE_NAME (texture),
                               will_be_above
                                 ? (has_background ? "▲" : "△")
                                 : (has_background ? "▼" : "▽"),
                               sit_texture_get_width (texture),
                               sit_texture_get_height (texture),
                               sit_color_state_get_name (sit_texture_get_color_state (texture)),
                               self->dest.x, self->dest.y,
                               self->dest.width, self->dest.height,
                               transform != SIT_DIHEDRAL_NORMAL ? " (" : "",
                               transform != SIT_DIHEDRAL_NORMAL ? sit_dihedral_get_name (transform) : "",
                               transform != SIT_DIHEDRAL_NORMAL ? ")" : "");
        }
      else
        {
          if (dest_changed)
            SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                               "[%p] %s Moving texture (%dx%d) to %d %d %d %d",
                               self,
                               will_be_above
                                 ? (has_background ? "▲" : "△")
                                 : (has_background ? "▼" : "▽"),
                               sit_texture_get_width (texture),
                               sit_texture_get_height (texture),
                               self->dest.x, self->dest.y,
                               self->dest.width, self->dest.height);
          sit_dmabuf_close_fds (&dmabuf);
          result = TRUE;
        }
    }

  if (result)
    {
      if (transparent_changed)
        {
          wl_surface_set_opaque_region (self->surface, is_transparent ? NULL : self->opaque_region);
          needs_commit = TRUE;
        }

      if (transform_changed)
        {
          wl_surface_set_buffer_transform (self->surface, self->transform);
          needs_commit = TRUE;
        }

      if (dest_changed)
        {
          wl_subsurface_set_position (self->subsurface, self->dest.x, self->dest.y);
          wp_viewport_set_destination (self->viewport, self->dest.width, self->dest.height);
          needs_commit = TRUE;
        }

      if (source_changed)
        {
          wp_viewport_set_source (self->viewport,
                                  wl_fixed_from_double (self->source.origin.x),
                                  wl_fixed_from_double (self->source.origin.y),
                                  wl_fixed_from_double (self->source.size.width),
                                  wl_fixed_from_double (self->source.size.height));
          needs_commit = TRUE;
        }

      if (buffer)
        {
          wl_surface_attach (self->surface, buffer, 0, 0);

          if (color_changed)
            {
              SitColorState *cs = sit_texture_get_color_state (texture);
              SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (sub->parent), OFFLOAD,
                                 "[%p] Setting color state %s",
                                 self, sit_color_state_get_name (cs));
              sit_wayland_color_surface_set_color_state (self->color, cs, fourcc, premultiplied);
            }

          needs_commit = TRUE;
        }

      if (buffer || transform_changed)
        {
          wl_surface_damage_buffer (self->surface,
                                    0, 0,
                                    sit_texture_get_width (texture),
                                    sit_texture_get_height (texture));
        }

      if (has_background)
        {
          ensure_bg_surface (self);

          if (background_changed)
            {
              wl_subsurface_set_position (self->bg_subsurface, self->bg_rect.x, self->bg_rect.y);
              wp_viewport_set_destination (self->bg_viewport, self->bg_rect.width, self->bg_rect.height);
              needs_bg_commit = TRUE;
            }

          if (!self->bg_attached)
            {
              self->bg_attached = TRUE;

              wp_viewport_set_source (self->bg_viewport,
                                      wl_fixed_from_int (0),
                                      wl_fixed_from_int (0),
                                      wl_fixed_from_int (1),
                                      wl_fixed_from_int (1));
              wl_surface_attach (self->bg_surface, get_sp_buffer (self), 0, 0);
              wl_surface_damage_buffer (self->bg_surface, 0, 0, 1, 1);
              needs_bg_commit = TRUE;
            }
        }
      else
        {
          if (self->bg_attached)
            {
              self->bg_attached = FALSE;
              wl_surface_attach (self->bg_surface, NULL, 0, 0);
              needs_bg_commit = TRUE;
            }
        }
    }
  else /* !result */
    {
      g_assert (buffer == NULL);

      if (g_set_object (&self->texture, NULL))
        {
          wl_surface_attach (self->surface, NULL, 0, 0);
          needs_commit = TRUE;
        }

      if (self->bg_attached)
        {
          self->bg_attached = FALSE;
          wl_surface_attach (self->bg_surface, NULL, 0, 0);
          needs_bg_commit = TRUE;
        }
    }

  if (stacking_changed)
    {
      if (above)
        wl_subsurface_place_above (self->subsurface,
                                   sib ? sib->surface : SIT_WAYLAND_SURFACE (sub->parent)->display_server.wl_surface);
      else
        wl_subsurface_place_below (self->subsurface,
                                   sib ? sib->surface : SIT_WAYLAND_SURFACE (sub->parent)->display_server.wl_surface);
      needs_commit = TRUE;
    }

  if (self->bg_attached)
    {
      wl_subsurface_place_below (self->bg_subsurface, self->surface);
      needs_bg_commit = TRUE;
    }

  if (needs_commit)
    wl_surface_commit (self->surface);

  if (needs_bg_commit)
    wl_surface_commit (self->bg_surface);

  ((SitWaylandSurface *)sub->parent)->has_pending_subsurface_commits = needs_commit || needs_bg_commit;
  SIT_WAYLAND_SURFACE (sub->parent)->opaque_region_dirty = stacking_changed || dest_changed || background_changed;

  return result;
}

/* }}} */
/* {{{ Other vfuncs */

static void
sit_wayland_subsurface_detach (SitSubsurface *sub)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  if (sub->parent == NULL)
    {
      g_warning ("Can't detach from destroyed subsurface %p", self);
      return;
    }

  g_set_object (&self->texture, NULL);
  wl_surface_attach (self->surface, NULL, 0, 0);
  wl_surface_set_opaque_region (self->surface, self->opaque_region);
  wl_surface_commit (self->surface);

  if (self->bg_attached)
    {
      wl_surface_attach (self->bg_surface, NULL, 0, 0);
      wl_surface_commit (self->bg_surface);
      self->bg_attached = FALSE;
    }

  ((SitWaylandSurface *)sub->parent)->has_pending_subsurface_commits = TRUE;
  SIT_WAYLAND_SURFACE (sub->parent)->opaque_region_dirty = TRUE;
}

static SitTexture *
sit_wayland_subsurface_get_texture (SitSubsurface *sub)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  return self->texture;
}

static void
sit_wayland_subsurface_get_texture_rect (SitSubsurface   *sub,
                                         graphene_rect_t *rect)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  rect->origin.x = self->dest.x;
  rect->origin.y = self->dest.y;
  rect->size.width = self->dest.width;
  rect->size.height = self->dest.height;
}

static void
sit_wayland_subsurface_get_source_rect (SitSubsurface   *sub,
                                        graphene_rect_t *rect)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  rect->origin.x = self->source.origin.x;
  rect->origin.y = self->source.origin.y;
  rect->size.width = self->source.size.width;
  rect->size.height = self->source.size.height;
}

static SitDihedral
sit_wayland_subsurface_get_transform (SitSubsurface *sub)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  return wl_output_transform_to_sit (self->transform);
}

static gboolean
sit_wayland_subsurface_get_background_rect (SitSubsurface   *sub,
                                            graphene_rect_t *rect)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (sub);

  rect->origin.x = self->bg_rect.x;
  rect->origin.y = self->bg_rect.y;
  rect->size.width = self->bg_rect.width;
  rect->size.height = self->bg_rect.height;

  return rect->size.width > 0 && rect->size.height > 0;
}

/* }}} */
/* {{{ GObject boilerplate */

G_DEFINE_TYPE (SitWaylandSubsurface, sit_wayland_subsurface, SIT_TYPE_SUBSURFACE)

static void
sit_wayland_subsurface_init (SitWaylandSubsurface *self)
{
}

static void
sit_wayland_subsurface_finalize (GObject *object)
{
  SitWaylandSubsurface *self = SIT_WAYLAND_SUBSURFACE (object);

  g_clear_object (&self->texture);
  g_clear_pointer (&self->frame_callback, wl_callback_destroy);
  g_clear_pointer (&self->opaque_region, wl_region_destroy);
  g_clear_pointer (&self->viewport, wp_viewport_destroy);
  g_clear_pointer (&self->color, sit_wayland_color_surface_free);
  g_clear_pointer (&self->subsurface, wl_subsurface_destroy);
  g_clear_pointer (&self->surface, wl_surface_destroy);
  g_clear_pointer (&self->bg_viewport, wp_viewport_destroy);
  g_clear_pointer (&self->bg_subsurface, wl_subsurface_destroy);
  g_clear_pointer (&self->bg_surface, wl_surface_destroy);
  g_clear_pointer (&self->idle_inhibitor, zwp_idle_inhibitor_v1_destroy);

  G_OBJECT_CLASS (sit_wayland_subsurface_parent_class)->finalize (object);
}

static void
sit_wayland_subsurface_class_init (SitWaylandSubsurfaceClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitSubsurfaceClass *subsurface_class = SIT_SUBSURFACE_CLASS (class);

  object_class->finalize = sit_wayland_subsurface_finalize;

  subsurface_class->attach = sit_wayland_subsurface_attach;
  subsurface_class->detach = sit_wayland_subsurface_detach;
  subsurface_class->get_texture = sit_wayland_subsurface_get_texture;
  subsurface_class->get_source_rect = sit_wayland_subsurface_get_source_rect;
  subsurface_class->get_texture_rect = sit_wayland_subsurface_get_texture_rect;
  subsurface_class->get_transform = sit_wayland_subsurface_get_transform;
  subsurface_class->get_background_rect = sit_wayland_subsurface_get_background_rect;
};

/* }}} */
/* {{{ API */

static void
frame_callback (void               *data,
                struct wl_callback *callback,
                uint32_t            time)
{
  SitSubsurface *sub = data;

  g_assert (((SitWaylandSubsurface *)sub)->frame_callback == callback);
  g_assert (!SIT_SURFACE_DESTROYED (sub->parent));

  sit_wayland_surface_frame_callback (sub->parent, time);
}

static const struct wl_callback_listener frame_listener = {
  frame_callback
};

void
sit_wayland_subsurface_request_frame (SitSubsurface *sub)
{
  SitWaylandSubsurface *self = (SitWaylandSubsurface *)sub;

  self->frame_callback = wl_surface_frame (self->surface);
  wl_proxy_set_queue ((struct wl_proxy *) self->frame_callback, NULL);
  wl_callback_add_listener (self->frame_callback, &frame_listener, self);
  wl_surface_commit (self->surface);
}

void
sit_wayland_subsurface_clear_frame_callback (SitSubsurface *sub)
{
  SitWaylandSubsurface *self = (SitWaylandSubsurface *)sub;

  g_clear_pointer (&self->frame_callback, wl_callback_destroy);
}

SitSubsurface *
sit_wayland_surface_create_subsurface (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  SitDisplay *display = sit_surface_get_display (surface);
  SitWaylandDisplay *disp = SIT_WAYLAND_DISPLAY (display);
  SitWaylandSubsurface *sub;
  struct wl_region *region;

  if (disp->subcompositor == NULL || disp->viewporter == NULL)
    {
      SIT_DISPLAY_NOTE_FOR (display, OFFLOAD, "Can't use subsurfaces without subcompositor and viewporter");
      return NULL;
    }

  sub = g_object_new (SIT_TYPE_WAYLAND_SUBSURFACE, NULL);

  sub->surface = wl_compositor_create_surface (disp->compositor);
  sub->subsurface = wl_subcompositor_get_subsurface (disp->subcompositor,
                                                     sub->surface,
                                                     impl->display_server.wl_surface);
  sub->color = sit_wayland_color_surface_new (disp->color, sub->surface, NULL, NULL);

  sub->viewport = wp_viewporter_get_viewport (disp->viewporter, sub->surface);

  /* No input, please */
  region = wl_compositor_create_region (disp->compositor);
  wl_surface_set_input_region (sub->surface, region);
  wl_region_destroy (region);

  /* Keep a max-sized opaque region so we don't have to update it
   * when the size of the texture changes.
   */
  sub->opaque_region = wl_compositor_create_region (disp->compositor);
  wl_region_add (sub->opaque_region, 0, 0, G_MAXINT, G_MAXINT);
  wl_surface_set_opaque_region (sub->surface, sub->opaque_region);

  SIT_DISPLAY_NOTE_FOR (display, OFFLOAD, "Subsurface %p of surface %p created", sub, impl);

  return SIT_SUBSURFACE (sub);
}

gboolean
sit_wayland_subsurface_inhibit_idle (SitSubsurface *subsurface)
{
  SitWaylandSubsurface *sub = SIT_WAYLAND_SUBSURFACE (subsurface);
  SitWaylandDisplay *display_wayland = SIT_WAYLAND_DISPLAY (sit_surface_get_display (subsurface->parent));

  if (!display_wayland->idle_inhibit_manager)
    return FALSE;

  if (!sub->idle_inhibitor)
    sub->idle_inhibitor =
      zwp_idle_inhibit_manager_v1_create_inhibitor (display_wayland->idle_inhibit_manager,
                                                    sub->surface);

  return TRUE;
}

void
sit_wayland_subsurface_uninhibit_idle (SitSubsurface *subsurface)
{
  SitWaylandSubsurface *sub = SIT_WAYLAND_SUBSURFACE (subsurface);

  g_clear_pointer (&sub->idle_inhibitor, zwp_idle_inhibitor_v1_destroy);
}

/* }}} */

/* vim:set foldmethod=marker: */
