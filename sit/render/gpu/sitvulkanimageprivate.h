#pragma once

#include "sitgpuimageprivate.h"
#include "sitvulkandeviceprivate.h"

#include "sit/display/sitdmabufprivate.h"


G_BEGIN_DECLS

#define SIT_TYPE_VULKAN_IMAGE (sit_vulkan_image_get_type ())

G_DECLARE_FINAL_TYPE (SitVulkanImage, sit_vulkan_image, SIT, VULKAN_IMAGE, SitGpuImage)

SitGpuImage *           sit_vulkan_image_new_for_swapchain              (SitVulkanDevice        *device,
                                                                         VkImage                 image,
                                                                         VkFormat                format,
                                                                         SitMemoryFormat         memory_format,
                                                                         gsize                   width,
                                                                         gsize                   height);

SitGpuImage *           sit_vulkan_image_new_for_atlas                  (SitVulkanDevice        *device,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_vulkan_image_new_for_offscreen              (SitVulkanDevice        *device,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         preferred_format,
                                                                         gboolean                try_srgb,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_vulkan_image_new_for_upload                 (SitVulkanDevice        *device,
                                                                         gboolean                with_mipmap,
                                                                         SitMemoryFormat         format,
                                                                         SitGpuConversion        conv,
                                                                         gsize                   width,
                                                                         gsize                   height);
#ifdef HAVE_DMABUF
SitGpuImage *           sit_vulkan_image_new_dmabuf                     (SitVulkanDevice        *device,
                                                                         SitMemoryFormat         format,
                                                                         gboolean                try_srgb,
                                                                         gsize                   width,
                                                                         gsize                   height);
SitGpuImage *           sit_vulkan_image_new_for_dmabuf                 (SitVulkanDevice        *device,
                                                                         gsize                   width,
                                                                         gsize                   height,
                                                                         const SitDmabuf        *dmabuf,
                                                                         gboolean                premultiplied,
                                                                         SitGpuConversion        conv);
SitTexture *            sit_vulkan_image_to_dmabuf_texture              (SitVulkanImage         *self,
                                                                         SitColorState          *color_state);
#endif

guchar *                sit_vulkan_image_get_data                       (SitVulkanImage         *self,
                                                                         SitMemoryLayout        *out_layout);

SitVulkanYcbcr *        sit_vulkan_image_get_ycbcr                      (SitVulkanImage         *self);
VkDescriptorSet         sit_vulkan_image_get_vk_descriptor_set          (SitVulkanImage         *self,
                                                                         SitGpuSampler           sampler);
VkPipelineStageFlags    sit_vulkan_image_get_vk_pipeline_stage          (SitVulkanImage         *self);
VkImageLayout           sit_vulkan_image_get_vk_image_layout            (SitVulkanImage         *self);
VkAccessFlags           sit_vulkan_image_get_vk_access                  (SitVulkanImage         *self);
void                    sit_vulkan_image_set_vk_image_layout            (SitVulkanImage         *self,
                                                                         VkPipelineStageFlags    stage,
                                                                         VkImageLayout           image_layout,
                                                                         VkAccessFlags           access);
void                    sit_vulkan_image_transition                     (SitVulkanImage         *self,
                                                                         SitVulkanSemaphores    *semaphores,
                                                                         VkCommandBuffer         command_buffer,
                                                                         VkPipelineStageFlags    stage,
                                                                         VkImageLayout           image_layout,
                                                                         VkAccessFlags           access);
#define sit_vulkan_image_transition_shader(image) \
  sit_vulkan_image_transition ((image), VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, \
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_SHADER_READ_BIT)

VkImage                 sit_vulkan_image_get_vk_image                   (SitVulkanImage         *self);
VkImageView             sit_vulkan_image_get_vk_image_view              (SitVulkanImage         *self);
VkFormat                sit_vulkan_image_get_vk_format                  (SitVulkanImage         *self);
VkFramebuffer           sit_vulkan_image_get_vk_framebuffer             (SitVulkanImage         *self,
                                                                         VkRenderPass            pass);

G_END_DECLS

