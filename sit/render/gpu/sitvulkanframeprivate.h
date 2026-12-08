#pragma once

#include "sitgpuframeprivate.h"

#include "sitgpuopprivate.h"
#include "sitvulkandeviceprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_VULKAN_FRAME         (sit_vulkan_frame_get_type ())
#define SIT_VULKAN_FRAME(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_VULKAN_FRAME, SitVulkanFrame))
#define SIT_VULKAN_FRAME_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_VULKAN_FRAME, SitVulkanFrameClass))
#define SIT_IS_VULKAN_FRAME(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_VULKAN_FRAME))
#define SIT_IS_VULKAN_FRAME_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_VULKAN_FRAME))
#define SIT_VULKAN_FRAME_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_VULKAN_FRAME, SitVulkanFrameClass))

typedef struct _SitVulkanFrame SitVulkanFrame;
typedef struct _SitVulkanFrameClass SitVulkanFrameClass;

struct _SitVulkanFrame
{
  SitGpuFrame parent_instance;
};

struct _SitVulkanFrameClass
{
  SitGpuFrameClass parent_class;

  void                  (* submit_ops)                                  (SitVulkanFrame         *frame,
                                                                         SitVulkanCommandState  *state,
                                                                         SitGpuOp               *op);
};

GType                   sit_vulkan_frame_get_type                       (void) G_GNUC_CONST;

void                    sit_vulkan_semaphores_add_wait                  (SitVulkanSemaphores    *self,
                                                                         VkSemaphore             semaphore,
                                                                         uint64_t                semaphore_wait,
                                                                         VkPipelineStageFlags    stage);
void                    sit_vulkan_semaphores_add_signal                (SitVulkanSemaphores    *self,
                                                                         VkSemaphore             semaphore);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitVulkanFrame, g_object_unref)

G_END_DECLS
