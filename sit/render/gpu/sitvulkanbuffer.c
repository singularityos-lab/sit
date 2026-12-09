#include "config.h"

#include "sitvulkanbufferprivate.h"

#include "sitvulkandeviceprivate.h"
#include "sitvulkanmemoryprivate.h"

struct _SitVulkanBuffer
{
  SitGpuBuffer parent_instance;

  SitVulkanDevice *device;

  VkBuffer vk_buffer;

  SitVulkanAllocator *allocator;
  SitVulkanAllocation allocation;
};

G_DEFINE_TYPE (SitVulkanBuffer, sit_vulkan_buffer, SIT_TYPE_GPU_BUFFER)

static void
sit_vulkan_buffer_finalize (GObject *object)
{
  SitVulkanBuffer *self = SIT_VULKAN_BUFFER (object);

  vkDestroyBuffer (sit_vulkan_device_get_vk_device (self->device),
                   self->vk_buffer,
                   NULL);

  sit_vulkan_free (self->allocator, &self->allocation);
  sit_vulkan_allocator_unref (self->allocator);

  g_object_unref (self->device);

  G_OBJECT_CLASS (sit_vulkan_buffer_parent_class)->finalize (object);
}

static guchar *
sit_vulkan_buffer_map (SitGpuBuffer *buffer)
{
  SitVulkanBuffer *self = SIT_VULKAN_BUFFER (buffer);

  return self->allocation.map;
}

static void
sit_vulkan_buffer_unmap (SitGpuBuffer *buffer,
                         gsize         size)
{
}

static void
sit_vulkan_buffer_class_init (SitVulkanBufferClass *klass)
{
  SitGpuBufferClass *buffer_class = SIT_GPU_BUFFER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  buffer_class->map = sit_vulkan_buffer_map;
  buffer_class->unmap = sit_vulkan_buffer_unmap;

  gobject_class->finalize = sit_vulkan_buffer_finalize;
}

static void
sit_vulkan_buffer_init (SitVulkanBuffer *self)
{
}

static SitGpuBuffer *
sit_vulkan_buffer_new_internal (SitVulkanDevice   *device,
                                gsize              size,
                                VkBufferUsageFlags usage)
{
  VkMemoryRequirements requirements;
  SitVulkanBuffer *self;
  gsize memory_index;

  self = g_object_new (SIT_TYPE_VULKAN_BUFFER, NULL);

  self->device = g_object_ref (device);

  SIT_RENDER_VK_CHECK (vkCreateBuffer, sit_vulkan_device_get_vk_device (device),
                                &(VkBufferCreateInfo) {
                                    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                                    .size = size,
                                    .flags = 0,
                                    .usage = usage,
                                    .sharingMode = VK_SHARING_MODE_EXCLUSIVE
                                },
                                NULL,
                                &self->vk_buffer);

  vkGetBufferMemoryRequirements (sit_vulkan_device_get_vk_device (device),
                                 self->vk_buffer,
                                 &requirements);
  
  memory_index = sit_vulkan_device_find_allocator (device,
                                                   requirements.memoryTypeBits,
                                                   SIT_VULKAN_MEMORY_MAPPABLE,
                                                   SIT_VULKAN_MEMORY_MAPPABLE |
                                                   VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
  self->allocator = sit_vulkan_device_get_allocator (device, memory_index);
  sit_vulkan_allocator_ref (self->allocator);

  sit_vulkan_alloc (self->allocator,
                    requirements.size,
                    requirements.alignment,
                    &self->allocation);

  sit_gpu_buffer_setup (SIT_GPU_BUFFER (self), self->allocation.size);

  SIT_RENDER_VK_CHECK (vkBindBufferMemory, sit_vulkan_device_get_vk_device (device),
                                    self->vk_buffer,
                                    self->allocation.vk_memory,
                                    self->allocation.offset);

  return SIT_GPU_BUFFER (self);
}

SitGpuBuffer *
sit_vulkan_buffer_new_vertex (SitVulkanDevice *device,
                              gsize            size)
{
  return sit_vulkan_buffer_new_internal (device, size,
                                         VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
                                         | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
}

SitGpuBuffer *
sit_vulkan_buffer_new_storage (SitVulkanDevice *device,
                               gsize            size)
{
  return sit_vulkan_buffer_new_internal (device, size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
}

SitGpuBuffer *
sit_vulkan_buffer_new_write (SitVulkanDevice *device,
                             gsize            size)
{
  return sit_vulkan_buffer_new_internal (device, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
}

SitGpuBuffer *
sit_vulkan_buffer_new_read (SitVulkanDevice *device,
                            gsize            size)
{
  return sit_vulkan_buffer_new_internal (device, size, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
}

VkBuffer
sit_vulkan_buffer_get_vk_buffer (SitVulkanBuffer *self)
{
  return self->vk_buffer;
}

