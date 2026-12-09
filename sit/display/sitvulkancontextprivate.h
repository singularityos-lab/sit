/* SIT - The GIMP Drawing Kit
 *
 * sitvulkancontextprivate.h: specific Vulkan wrappers
 *
 * Copyright © 2016  Benjamin Otte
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

#pragma once

#include "sitvulkancontext.h"

#include "sitdisplaydebugprivate.h"
#include "sitdmabufprivate.h"
#include "sitdmabufdownloaderprivate.h"
#include "sitdrawcontextprivate.h"
#include "sitdisplayenums.h"

#ifdef SIT_RENDERING_VULKAN
#include <vulkan/vulkan.h>
#endif

G_BEGIN_DECLS

#define SIT_VULKAN_CONTEXT_CLASS(klass) 	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_VULKAN_CONTEXT, SitVulkanContextClass))
#define SIT_IS_VULKAN_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_VULKAN_CONTEXT))
#define SIT_VULKAN_CONTEXT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_VULKAN_CONTEXT, SitVulkanContextClass))

typedef struct _SitVulkanContextClass SitVulkanContextClass;

struct _SitVulkanContext
{
  SitDrawContext parent_instance;
};

struct _SitVulkanContextClass
{
  SitDrawContextClass parent_class;

#ifdef SIT_RENDERING_VULKAN
  VkResult              (* create_surface)                              (SitVulkanContext      *context,
                                                                         VkSurfaceKHR          *surface);
#endif
};

#ifdef SIT_RENDERING_VULKAN

const char *            sit_vulkan_strerror                             (VkResult               result);

static inline VkResult
sit_display_vulkan_handle_result (VkResult    res,
                          const char *called_function)
{
  if (res != VK_SUCCESS)
    {
      g_warning ("%s(): %s (%d)", called_function, sit_vulkan_strerror (res), res);
    }

  return res;
}

#define SIT_DISPLAY_VK_CHECK(func, ...) sit_display_vulkan_handle_result (func (__VA_ARGS__), G_STRINGIFY (func))

gboolean                sit_display_create_vulkan_instance              (SitDisplay            *display,
                                                                         GError               **error);
void                    sit_display_destroy_vulkan_instance             (SitDisplay            *display);

void                    sit_vulkan_init_dmabuf                          (SitDisplay            *display);

VkShaderModule          sit_display_get_vk_shader_module                (SitDisplay            *display,
                                                                         const char            *resource_name);

void                    sit_display_vulkan_pipeline_cache_updated       (SitDisplay            *display);

VkInstance              sit_vulkan_context_get_instance                 (SitVulkanContext      *context);
VkPhysicalDevice        sit_vulkan_context_get_physical_device          (SitVulkanContext      *context);
VkDevice                sit_vulkan_context_get_device                   (SitVulkanContext      *context);
VkQueue                 sit_vulkan_context_get_queue                    (SitVulkanContext      *context);
uint32_t                sit_vulkan_context_get_queue_family_index       (SitVulkanContext      *context);
VkFormat                sit_vulkan_context_get_image_format             (SitVulkanContext      *context);
G_GNUC_INTERNAL void    sit_vulkan_context_set_image_usage              (SitVulkanContext      *context,
                                                                         VkImageUsageFlags      usage);
G_GNUC_INTERNAL void    sit_vulkan_context_abort_frame                  (SitVulkanContext      *context);
SitMemoryFormat         sit_vulkan_context_get_memory_format            (SitVulkanContext      *context);
uint32_t                sit_vulkan_context_get_n_images                 (SitVulkanContext      *context);
VkImage                 sit_vulkan_context_get_image                    (SitVulkanContext      *context,
                                                                         guint                  id);
uint32_t                sit_vulkan_context_get_draw_index               (SitVulkanContext      *context);
VkSemaphore             sit_vulkan_context_get_present_semaphore        (SitVulkanContext      *context);

#else /* !SIT_RENDERING_VULKAN */


static inline gboolean
sit_display_ref_vulkan (SitDisplay  *display,
                        GError     **error)
{
  SIT_DISPLAY_NOTE_FOR (display, VULKAN, "Support for Vulkan disabled at compile-time");
  g_set_error_literal (error, SIT_VULKAN_ERROR, SIT_VULKAN_ERROR_UNSUPPORTED,
                       "Vulkan support was not enabled at compile time.");

  return FALSE;
}

#endif /* !SIT_RENDERING_VULKAN */

G_END_DECLS
