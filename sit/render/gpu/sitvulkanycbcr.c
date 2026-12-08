#include "config.h"

#include "sitvulkanycbcrprivate.h"

#include "sitgpucacheprivate.h"
#include "sitgpucachedprivate.h"

struct _SitVulkanYcbcr
{
  SitGpuCached parent;

  int ref_count;

  SitVulkanYcbcrInfo info;

  VkSamplerYcbcrConversion vk_conversion;
  VkSampler vk_sampler;
  VkDescriptorSetLayout vk_descriptor_set_layout;
  VkPipelineLayout vk_pipeline_layouts[2];
};

static guint
sit_vulkan_ycbcr_info_hash (gconstpointer info_)
{
  const SitVulkanYcbcrInfo *info = info_;

  return ((info->vk_components.r << 29) |
          (info->vk_components.g << 26) |
          (info->vk_components.b << 23) |
          (info->vk_components.a << 20) |
          (info->vk_ycbcr_model << 17) |
          (info->vk_ycbcr_range << 16)) ^
         info->vk_features ^
         info->vk_format;
}

static gboolean
sit_vulkan_ycbcr_info_equal (gconstpointer info1_,
                             gconstpointer info2_)
{
  const SitVulkanYcbcrInfo *info1 = info1_;
  const SitVulkanYcbcrInfo *info2 = info2_;

  return info1->vk_format == info2->vk_format &&
         info1->vk_features == info2->vk_features &&
         info1->vk_components.r == info2->vk_components.r && 
         info1->vk_components.g == info2->vk_components.g && 
         info1->vk_components.b == info2->vk_components.b && 
         info1->vk_components.a == info2->vk_components.a && 
         info1->vk_ycbcr_model == info2->vk_ycbcr_model &&
         info1->vk_ycbcr_range == info2->vk_ycbcr_range;
}

static void
sit_vulkan_ycbcr_free (SitGpuCached *cached)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cached->cache);
  SitVulkanYcbcr *self = (SitVulkanYcbcr *) cached;
  SitGpuCache *cache = cached->cache;
  SitVulkanDevice *device;
  VkDevice vk_device;

  device = SIT_VULKAN_DEVICE (sit_gpu_cache_get_device (cache));
  vk_device = sit_vulkan_device_get_vk_device (device);

  g_assert (self->ref_count == 0);

  g_hash_table_remove (priv->ycbcr_cache, &self->info);

  vkDestroySampler (vk_device, self->vk_sampler, NULL);
  vkDestroySamplerYcbcrConversion (vk_device, self->vk_conversion, NULL);
  vkDestroyDescriptorSetLayout (vk_device, self->vk_descriptor_set_layout, NULL);
  vkDestroyPipelineLayout (vk_device, self->vk_pipeline_layouts[0], NULL);
  vkDestroyPipelineLayout (vk_device, self->vk_pipeline_layouts[1], NULL);

  g_free (self);
}

static gboolean
sit_vulkan_ycbcr_should_collect (SitGpuCached *cached,
                                 gint64        cache_timeout,
                                 gint64        timestamp)
{
  SitVulkanYcbcr *self = (SitVulkanYcbcr *) cached;

  if (self->ref_count > 0)
    return FALSE;

  return sit_gpu_cached_is_old (cached, cache_timeout, timestamp);
}

static const SitGpuCachedClass SIT_VULKAN_YCBCR_CLASS =
{
  sizeof (SitVulkanYcbcr),
  "Vulkan Ycbcr",
  sit_vulkan_ycbcr_free,
  sit_vulkan_ycbcr_should_collect
};

void
sit_vulkan_ycbcr_init_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  priv->ycbcr_cache = g_hash_table_new (sit_vulkan_ycbcr_info_hash, sit_vulkan_ycbcr_info_equal);
}

void
sit_vulkan_ycbcr_finish_cache (SitGpuCache *cache)
{
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);

  g_assert (g_hash_table_size (priv->ycbcr_cache) == 0);
  g_hash_table_unref (priv->ycbcr_cache);
}

gboolean
sit_vulkan_ycbcr_is_supported (VkFormatFeatureFlags vk_features)
{
  /* If neither VK_FORMAT_FEATURE_COSITED_CHROMA_SAMPLES_BIT nor VK_FORMAT_FEATURE_MIDPOINT_CHROMA_SAMPLES_BIT is set,
   * the application must not define a sampler Y′CBCR conversion using this format as a source.
   */
  if (!(vk_features & (VK_FORMAT_FEATURE_COSITED_CHROMA_SAMPLES_BIT | VK_FORMAT_FEATURE_MIDPOINT_CHROMA_SAMPLES_BIT)))
    return FALSE;

  return TRUE;
}

static VkChromaLocation
sit_vulkan_ycbcr_get_best_vk_chroma (VkFormatFeatureFlags vk_features)
{
  if (vk_features & VK_FORMAT_FEATURE_COSITED_CHROMA_SAMPLES_BIT)
    {
      return VK_CHROMA_LOCATION_COSITED_EVEN;
    }
  else if (vk_features & VK_FORMAT_FEATURE_MIDPOINT_CHROMA_SAMPLES_BIT)
    {
      return VK_CHROMA_LOCATION_MIDPOINT;
    }
  else
    {
      /* Checked via sit_vulkan_ycbcr_is_supported () */
      g_return_val_if_reached (VK_CHROMA_LOCATION_COSITED_EVEN);
    }
}

SitVulkanYcbcr *
sit_vulkan_ycbcr_get (SitVulkanDevice          *device,
                      const SitVulkanYcbcrInfo *info)
{
  SitGpuCache *cache = sit_gpu_device_get_cache (SIT_GPU_DEVICE (device));
  SitGpuCachePrivate *priv = sit_gpu_cache_get_private (cache);
  VkDevice vk_device = sit_vulkan_device_get_vk_device (device);
  VkDescriptorSetLayout vk_image_set_layout;
  VkChromaLocation vk_chroma;
  SitVulkanYcbcr *self;

  self = g_hash_table_lookup (priv->ycbcr_cache, info);
  if (self)
    return self;

  /* We expect calling code to check this */
  g_assert (sit_vulkan_ycbcr_is_supported (info->vk_features));

  self = sit_gpu_cached_new (cache, &SIT_VULKAN_YCBCR_CLASS);

  self->info = *info;

  vk_chroma = sit_vulkan_ycbcr_get_best_vk_chroma (info->vk_features);
  SIT_RENDER_VK_CHECK (vkCreateSamplerYcbcrConversion, vk_device,
                                                &(VkSamplerYcbcrConversionCreateInfo) {
                                                    .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO,
                                                    .format = self->info.vk_format,
                                                    .ycbcrModel = self->info.vk_ycbcr_model,
                                                    .ycbcrRange = self->info.vk_ycbcr_range,
                                                    .components = self->info.vk_components,
                                                    .xChromaOffset = vk_chroma,
                                                    .yChromaOffset = vk_chroma,
                                                    .chromaFilter = info->vk_features & VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT 
                                                                  ? VK_FILTER_LINEAR : VK_FILTER_NEAREST,
                                                    .forceExplicitReconstruction = VK_FALSE
                                                },
                                                NULL,
                                                &self->vk_conversion);

  SIT_RENDER_VK_CHECK (vkCreateSampler, vk_device,
                                 &(VkSamplerCreateInfo) {
                                     .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                                     .magFilter = sit_vulkan_ycbcr_is_filterable (self) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST,
                                     .minFilter = sit_vulkan_ycbcr_is_filterable (self) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST,
                                     .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                                     .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                     .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                     .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                     .borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,
                                     .unnormalizedCoordinates = VK_FALSE,
                                     .maxAnisotropy = 1.0,
                                     .minLod = 0.0,
                                     .maxLod = 0.0f,
                                     .pNext = &(VkSamplerYcbcrConversionInfo) {
                                         .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO,
                                         .conversion = self->vk_conversion
                                     }
                                 },
                                 NULL,
                                 &self->vk_sampler);

  SIT_RENDER_VK_CHECK (vkCreateDescriptorSetLayout, vk_device,
                                             &(VkDescriptorSetLayoutCreateInfo) {
                                                 .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                                                 .bindingCount = 1,
                                                 .flags = 0,
                                                 .pBindings = (VkDescriptorSetLayoutBinding[1]) {
                                                     {
                                                         .binding = 0,
                                                         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                                         .descriptorCount = 3,
                                                         .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                                                         .pImmutableSamplers = (VkSampler[3]) {
                                                             self->vk_sampler,
                                                             self->vk_sampler,
                                                             self->vk_sampler,
                                                         },
                                                     }
                                                 },
                                             },
                                             NULL,
                                             &self->vk_descriptor_set_layout);

  vk_image_set_layout = sit_vulkan_device_get_vk_image_set_layout (device);
  self->vk_pipeline_layouts[0] = sit_vulkan_device_create_vk_pipeline_layout (device,
                                                                              self->vk_descriptor_set_layout,
                                                                              vk_image_set_layout);
  self->vk_pipeline_layouts[1] = sit_vulkan_device_create_vk_pipeline_layout (device,
                                                                              vk_image_set_layout,
                                                                              self->vk_descriptor_set_layout);

  g_hash_table_insert (priv->ycbcr_cache, &self->info, self);

  return self;
}

SitVulkanYcbcr *
sit_vulkan_ycbcr_ref (SitVulkanYcbcr *self)
{
  self->ref_count++;

  return self;
}

void
sit_vulkan_ycbcr_unref (SitVulkanYcbcr *self)
{
  self->ref_count--;

  sit_gpu_cached_use ((SitGpuCached *) self);
}

gboolean
sit_vulkan_ycbcr_is_filterable (SitVulkanYcbcr *self)
{
  /* VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER_BIT specifies that
   * the format can have different chroma, min, and mag filters.
   */
  if (self->info.vk_features & VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER_BIT)
    return TRUE;

  /* VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT specifies that an application
   * can define a sampler Y′CBCR conversion using this format as a source with chromaFilter set to VK_FILTER_LINEAR.
   */
  if (self->info.vk_features & VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT)
    return TRUE;

  return FALSE;
}

VkSamplerYcbcrConversion
sit_vulkan_ycbcr_get_vk_conversion (SitVulkanYcbcr *self)
{
  return self->vk_conversion;
}

VkSampler
sit_vulkan_ycbcr_get_vk_sampler (SitVulkanYcbcr *self)
{
  return self->vk_sampler;
}

VkDescriptorSetLayout
sit_vulkan_ycbcr_get_vk_descriptor_set_layout (SitVulkanYcbcr *self)
{
  return self->vk_descriptor_set_layout;
}

VkPipelineLayout
sit_vulkan_ycbcr_get_vk_pipeline_layout (SitVulkanYcbcr  *self,
                                         gsize            id)
{
  g_assert (id < 2);

  return self->vk_pipeline_layouts[id];
}
