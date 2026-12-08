#pragma once

#include "sitvulkanframeprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_VULKAN_DEBUG_FRAME (sit_vulkan_debug_frame_get_type ())

G_DECLARE_FINAL_TYPE (SitVulkanDebugFrame, sit_vulkan_debug_frame, SIT, VULKAN_DEBUG_FRAME, SitVulkanFrame)


G_END_DECLS
