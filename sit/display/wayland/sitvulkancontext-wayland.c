/* sitvulkancontext-wayland.c
 *
 * sitvulkancontext-wayland.c: Wayland specific Vulkan wrappers
 *
 * Copyright (C) 2017 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This file is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitdisplayconfig.h"

#ifdef SIT_RENDERING_VULKAN

#include "sitvulkancontext-wayland.h"

#include "sitwaylanddisplay.h"
#include "sitdisplaywaylandsurface.h"
#include "sitsurface-wayland-private.h"

G_DEFINE_TYPE (SitWaylandVulkanContext, sit_wayland_vulkan_context, SIT_TYPE_VULKAN_CONTEXT)

static VkResult
sit_wayland_vulkan_context_create_surface (SitVulkanContext *context,
                                           VkSurfaceKHR     *vr_surface)
{
  SitSurface *surface = sit_draw_context_get_surface (SIT_DRAW_CONTEXT (context));
  SitDisplay *display = sit_draw_context_get_display (SIT_DRAW_CONTEXT (context));

  return SIT_DISPLAY_VK_CHECK (vkCreateWaylandSurfaceKHR, sit_vulkan_context_get_instance (context),
                                                   &(VkWaylandSurfaceCreateInfoKHR) {
                                                       VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
                                                       NULL,
                                                       0,
                                                       sit_wayland_display_get_wl_display (display),
                                                       sit_wayland_surface_get_wl_surface (surface)
                                                   },
                                                   NULL,
                                                   vr_surface);
}

static void
sit_vulkan_context_wayland_end_frame (SitDrawContext *context,
                                      gpointer        context_data,
                                      cairo_region_t *painted)
{
  SitSurface *surface = sit_draw_context_get_surface (SIT_DRAW_CONTEXT (context));
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);
  int dx = impl->pending_buffer_offset_x;
  int dy = impl->pending_buffer_offset_y;

  impl->pending_buffer_offset_x = 0;
  impl->pending_buffer_offset_y = 0;

  sit_wayland_surface_sync (surface);
  sit_wayland_surface_request_frame (surface);

  if (wl_surface_get_version (impl->display_server.wl_surface) >= WL_SURFACE_OFFSET_SINCE_VERSION)
    wl_surface_offset (impl->display_server.wl_surface, dx, dy);

  SIT_DRAW_CONTEXT_CLASS (sit_wayland_vulkan_context_parent_class)->end_frame (context, context_data, painted);

  sit_wayland_surface_notify_committed (surface);
}

static void
sit_vulkan_context_wayland_empty_frame (SitDrawContext *context)
{
  SitSurface *surface = sit_draw_context_get_surface (SIT_DRAW_CONTEXT (context));

  sit_wayland_surface_handle_empty_frame (surface);
}

static void
sit_wayland_vulkan_context_class_init (SitWaylandVulkanContextClass *klass)
{
  SitVulkanContextClass *vulkan_context_class = SIT_VULKAN_CONTEXT_CLASS (klass);
  SitDrawContextClass *draw_context_class = SIT_DRAW_CONTEXT_CLASS (klass);

  vulkan_context_class->create_surface = sit_wayland_vulkan_context_create_surface;

  draw_context_class->end_frame = sit_vulkan_context_wayland_end_frame;
  draw_context_class->empty_frame = sit_vulkan_context_wayland_empty_frame;
}

static void
sit_wayland_vulkan_context_init (SitWaylandVulkanContext *self)
{
}

#endif /* SIT_RENDERING_VULKAN */

