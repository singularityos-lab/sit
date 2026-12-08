#pragma once

#include "sitgpudeviceprivate.h"

#include "sitrenderdebugprivate.h"
#include "sitgpuclipprivate.h"
#include "sitvulkanmemoryprivate.h"

#include "sit/display/sitdisplaydisplayprivate.h"
#include "sit/display/sitvulkancontextprivate.h"

G_BEGIN_DECLS

/* forward declaration */
typedef struct _SitVulkanYcbcr SitVulkanYcbcr;
typedef struct _SitVulkanYcbcrInfo SitVulkanYcbcrInfo;

#define SIT_TYPE_VULKAN_DEVICE (sit_vulkan_device_get_type ())

G_DECLARE_FINAL_TYPE(SitVulkanDevice, sit_vulkan_device, SIT, VULKAN_DEVICE, SitGpuDevice)

SitGpuDevice *          sit_vulkan_device_get_for_display               (SitDisplay             *display,
                                                                         GError                **error);

gboolean                sit_vulkan_device_has_feature                   (SitVulkanDevice        *self,
                                                                         SitVulkanFeatures       feature) G_GNUC_PURE;

VkDevice                sit_vulkan_device_get_vk_device                 (SitVulkanDevice        *self) G_GNUC_PURE;
VkPhysicalDevice        sit_vulkan_device_get_vk_physical_device        (SitVulkanDevice        *self) G_GNUC_PURE;
VkQueue                 sit_vulkan_device_get_vk_queue                  (SitVulkanDevice        *self) G_GNUC_PURE;
uint32_t                sit_vulkan_device_get_vk_queue_family_index     (SitVulkanDevice        *self) G_GNUC_PURE;
VkCommandPool           sit_vulkan_device_get_vk_command_pool           (SitVulkanDevice        *self) G_GNUC_PURE;
VkDescriptorSet         sit_vulkan_device_allocate_descriptor           (SitVulkanDevice        *self,
                                                                         const VkDescriptorSetLayout layout,
                                                                         gsize                  *out_pool_id);
void                    sit_vulkan_device_free_descriptor               (SitVulkanDevice        *self,
                                                                         gsize                   pool_id,
                                                                         VkDescriptorSet         set);
VkDescriptorSetLayout   sit_vulkan_device_get_vk_image_set_layout       (SitVulkanDevice        *self) G_GNUC_PURE;
VkPipelineLayout        sit_vulkan_device_create_vk_pipeline_layout     (SitVulkanDevice        *self,
                                                                         VkDescriptorSetLayout   image1_layout,
                                                                         VkDescriptorSetLayout   image2_layout);
VkPipelineLayout        sit_vulkan_device_get_default_vk_pipeline_layout (SitVulkanDevice       *self) G_GNUC_PURE;
VkPipelineLayout        sit_vulkan_device_get_vk_pipeline_layout        (SitVulkanDevice        *self,
                                                                         SitVulkanYcbcr         *ycbcr0,
                                                                         SitVulkanYcbcr         *ycbcr1);
VkSampler               sit_vulkan_device_get_vk_sampler                (SitVulkanDevice        *self,
                                                                         SitGpuSampler           sampler) G_GNUC_PURE;

VkRenderPass            sit_vulkan_device_get_vk_render_pass            (SitVulkanDevice        *self,
                                                                         VkFormat                format,
                                                                         VkAttachmentLoadOp      vk_load_op,
                                                                         VkImageLayout           from_layout,
                                                                         VkImageLayout           to_layout);
VkPipeline              sit_vulkan_device_get_vk_pipeline               (SitVulkanDevice        *self,
                                                                         VkPipelineLayout        layout,
                                                                         const SitGpuShaderOpClass *op_class,
                                                                         SitGpuShaderFlags       flags,
                                                                         SitGpuColorStates       color_states,
                                                                         guint32                 variation,
                                                                         SitGpuBlend             blend,
                                                                         VkFormat                vk_format,
                                                                         VkRenderPass            render_pass);

SitVulkanAllocator *    sit_vulkan_device_get_external_allocator        (SitVulkanDevice        *self);
SitVulkanAllocator *    sit_vulkan_device_get_allocator                 (SitVulkanDevice        *self,
                                                                         gsize                   index);

gsize                   sit_vulkan_device_find_allocator                (SitVulkanDevice        *self,
                                                                         uint32_t                allowed_types,
                                                                         VkMemoryPropertyFlags   required_flags,
                                                                         VkMemoryPropertyFlags   desired_flags);

static inline VkResult
sit_render_vulkan_handle_result (VkResult    res,
                          const char *called_function)
{
  if (res != VK_SUCCESS)
    {
      g_warning ("%s(): %s (%d)", called_function, sit_vulkan_strerror (res), res);
    }
  return res;
}

#define SIT_RENDER_VK_CHECK(func, ...) sit_render_vulkan_handle_result (func (__VA_ARGS__), G_STRINGIFY (func))


G_END_DECLS
