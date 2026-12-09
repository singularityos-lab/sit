#pragma once

#include "sitvulkandeviceprivate.h"

#include "sit/display/sitvulkancontextprivate.h"

G_BEGIN_DECLS

typedef struct _SitVulkanYcbcrInfo SitVulkanYcbcrInfo;

struct _SitVulkanYcbcrInfo
{
  VkFormat vk_format;
  VkFormatFeatureFlags vk_features;
  VkComponentMapping vk_components;
  VkSamplerYcbcrModelConversion vk_ycbcr_model;
  VkSamplerYcbcrRange vk_ycbcr_range;
};


void                            sit_vulkan_ycbcr_init_cache                     (SitGpuCache                    *cache);
void                            sit_vulkan_ycbcr_finish_cache                   (SitGpuCache                    *cache);

gboolean                        sit_vulkan_ycbcr_is_supported                   (VkFormatFeatureFlags            vk_features);

SitVulkanYcbcr *                sit_vulkan_ycbcr_get                            (SitVulkanDevice                *self,
                                                                                 const SitVulkanYcbcrInfo       *info);
                                                                         
SitVulkanYcbcr *                sit_vulkan_ycbcr_ref                            (SitVulkanYcbcr                 *self);
void                            sit_vulkan_ycbcr_unref                          (SitVulkanYcbcr                 *self);

gboolean                        sit_vulkan_ycbcr_is_filterable                  (SitVulkanYcbcr                 *self);
VkSamplerYcbcrConversion        sit_vulkan_ycbcr_get_vk_conversion              (SitVulkanYcbcr                 *self);
VkSampler                       sit_vulkan_ycbcr_get_vk_sampler                 (SitVulkanYcbcr                 *self);
VkDescriptorSetLayout           sit_vulkan_ycbcr_get_vk_descriptor_set_layout   (SitVulkanYcbcr                 *self);
VkPipelineLayout                sit_vulkan_ycbcr_get_vk_pipeline_layout         (SitVulkanYcbcr                 *self,
                                                                                 gsize                           id);


G_END_DECLS
