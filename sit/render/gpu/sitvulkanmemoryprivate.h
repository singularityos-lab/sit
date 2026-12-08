#pragma once

#include <sit/display.h>

#include <vulkan/vulkan.h>

G_BEGIN_DECLS

#define SIT_VULKAN_MEMORY_MAPPABLE (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | \
                                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)

typedef struct _SitVulkanAllocator SitVulkanAllocator;
typedef struct _SitVulkanAllocation SitVulkanAllocation;
typedef struct _SitVulkanMemory SitVulkanMemory;

struct _SitVulkanAllocation
{
  VkDeviceMemory vk_memory;
  guchar *map;
  VkDeviceSize offset;
  VkDeviceSize size;
  VkMemoryPropertyFlags memory_flags;
};

struct _SitVulkanAllocator
{
  int ref_count;

  void                  (* free_allocator)                              (SitVulkanAllocator             *allocator);

  void                  (* alloc)                                       (SitVulkanAllocator             *allocator,
                                                                         VkDeviceSize                    size,
                                                                         VkDeviceSize                    alignment,
                                                                         SitVulkanAllocation            *out_alloc);
  void                  (* free)                                        (SitVulkanAllocator             *allocator,
                                                                         SitVulkanAllocation            *alloc);
};

static inline void      sit_vulkan_alloc                                (SitVulkanAllocator             *allocator,
                                                                         VkDeviceSize                    size,
                                                                         VkDeviceSize                    alignment,
                                                                         SitVulkanAllocation            *out_alloc);
static inline void      sit_vulkan_free                                 (SitVulkanAllocator             *allocator,
                                                                         SitVulkanAllocation            *alloc);

static inline SitVulkanAllocator *
                        sit_vulkan_allocator_ref                        (SitVulkanAllocator             *self);
static inline void      sit_vulkan_allocator_unref                      (SitVulkanAllocator             *self);

SitVulkanAllocator *    sit_vulkan_direct_allocator_new                 (VkDevice                        device,
                                                                         uint32_t                        vk_type_index,
                                                                         const VkMemoryType             *vk_type);
SitVulkanAllocator *    sit_vulkan_buddy_allocator_new                  (SitVulkanAllocator             *allocator,
                                                                         gsize                           block_size);
SitVulkanAllocator *    sit_vulkan_stats_allocator_new                  (SitVulkanAllocator             *allocator);
SitVulkanAllocator *    sit_vulkan_external_allocator_new               (VkDevice                        device);

static inline void
sit_vulkan_alloc (SitVulkanAllocator  *allocator,
                  VkDeviceSize         size,
                  VkDeviceSize         alignment,
                  SitVulkanAllocation *out_alloc)
{
  allocator->alloc (allocator, size, alignment, out_alloc);
}

static inline void
sit_vulkan_free (SitVulkanAllocator  *allocator,
                 SitVulkanAllocation *alloc)
{
  allocator->free (allocator, alloc);
}

static inline SitVulkanAllocator *
sit_vulkan_allocator_ref (SitVulkanAllocator *self)
{
  self->ref_count++;
  return self;
}

static inline void
sit_vulkan_allocator_unref (SitVulkanAllocator *self)
{
  self->ref_count--;
  if (self->ref_count > 0)
    return;

  self->free_allocator (self);
}

G_END_DECLS

