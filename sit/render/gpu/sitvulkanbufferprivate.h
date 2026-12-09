#pragma once

#include "sitgpubufferprivate.h"

#include "sitvulkandeviceprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_VULKAN_BUFFER (sit_vulkan_buffer_get_type ())

G_DECLARE_FINAL_TYPE (SitVulkanBuffer, sit_vulkan_buffer, SIT, VULKAN_BUFFER, SitGpuBuffer)

SitGpuBuffer *          sit_vulkan_buffer_new_vertex                    (SitVulkanDevice        *device,
                                                                         gsize                   size);
SitGpuBuffer *          sit_vulkan_buffer_new_storage                   (SitVulkanDevice        *device,
                                                                         gsize                   size);
SitGpuBuffer *          sit_vulkan_buffer_new_write                     (SitVulkanDevice        *device,
                                                                         gsize                   size);
SitGpuBuffer *          sit_vulkan_buffer_new_read                      (SitVulkanDevice        *device,
                                                                         gsize                   size);

VkBuffer                sit_vulkan_buffer_get_vk_buffer                 (SitVulkanBuffer        *self);

G_END_DECLS

