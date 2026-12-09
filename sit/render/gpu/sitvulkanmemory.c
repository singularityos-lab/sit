#include "config.h"

#include "sitvulkanmemoryprivate.h"

/* for SIT_RENDER_VK_CHECK */
#include "sitvulkandeviceprivate.h"

/* {{{ direct allocator ***/

typedef struct _SitVulkanDirectAllocator SitVulkanDirectAllocator;

struct _SitVulkanDirectAllocator
{
  SitVulkanAllocator allocator_class;

  VkDevice device; /* no reference held */
  uint32_t vk_memory_type_index;
  VkMemoryType vk_memory_type;
};

static void
sit_vulkan_direct_allocator_free_allocator (SitVulkanAllocator *allocator)
{
  g_free (allocator);
}

static void
sit_vulkan_direct_allocator_alloc (SitVulkanAllocator  *allocator,
                                   VkDeviceSize         size,
                                   VkDeviceSize         alignment,
                                   SitVulkanAllocation *alloc)
{
  SitVulkanDirectAllocator *self = (SitVulkanDirectAllocator *) allocator;

  SIT_RENDER_VK_CHECK (vkAllocateMemory, self->device,
                                  &(VkMemoryAllocateInfo) {
                                      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
                                      .allocationSize = size,
                                      .memoryTypeIndex = self->vk_memory_type_index
                                  },
                                  NULL,
                                  &alloc->vk_memory);

  if ((self->vk_memory_type.propertyFlags & SIT_VULKAN_MEMORY_MAPPABLE) == SIT_VULKAN_MEMORY_MAPPABLE)
    {
        SIT_RENDER_VK_CHECK (vkMapMemory, self->device,
                                   alloc->vk_memory,
                                   0,
                                   size,
                                   0,
                                   (void **) &alloc->map);
    }
  else
    {
      alloc->map = NULL;
    }

  alloc->offset = 0;
  alloc->size = size;
  alloc->memory_flags = self->vk_memory_type.propertyFlags;
}

static void
sit_vulkan_direct_allocator_free (SitVulkanAllocator  *allocator,
                                  SitVulkanAllocation *alloc)
{
  SitVulkanDirectAllocator *self = (SitVulkanDirectAllocator *) allocator;

  if (alloc->map)
    vkUnmapMemory (self->device, alloc->vk_memory);

  vkFreeMemory (self->device,
                alloc->vk_memory,
                NULL);
}

SitVulkanAllocator *
sit_vulkan_direct_allocator_new (VkDevice            device,
                                 uint32_t            vk_type_index,
                                 const VkMemoryType *vk_type)
{
  SitVulkanDirectAllocator *self;

  self = g_new0 (SitVulkanDirectAllocator, 1);
  self->allocator_class.ref_count = 1;
  self->allocator_class.free_allocator = sit_vulkan_direct_allocator_free_allocator;
  self->allocator_class.alloc = sit_vulkan_direct_allocator_alloc;
  self->allocator_class.free = sit_vulkan_direct_allocator_free;
  self->device = device;
  self->vk_memory_type_index = vk_type_index;
  self->vk_memory_type = *vk_type;

  return (SitVulkanAllocator *) self;
}

/* }}} */
/* {{{ buddy allocator ***/

#define SIT_ARRAY_NAME sit_vulkan_allocation_list
#define SIT_ARRAY_TYPE_NAME SitVulkanAllocationList
#define SIT_ARRAY_ELEMENT_TYPE SitVulkanAllocation
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_PREALLOC 4
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

#define N_SUBDIVISIONS 10

typedef struct _SitVulkanBuddyAllocator SitVulkanBuddyAllocator;

struct _SitVulkanBuddyAllocator
{
  SitVulkanAllocator allocator_class;

  SitVulkanAllocator *allocator;

  gsize block_size_slot;

  SitVulkanAllocation cache;
  SitVulkanAllocationList free_lists[N_SUBDIVISIONS];
};

static void
sit_vulkan_buddy_allocator_free_allocator (SitVulkanAllocator *allocator)
{
  SitVulkanBuddyAllocator *self = (SitVulkanBuddyAllocator *) allocator;
  gsize i;

  if (self->cache.vk_memory)
    sit_vulkan_free (self->allocator, &self->cache);

  for (i = 0; i < N_SUBDIVISIONS; i++)
    {
      sit_vulkan_allocation_list_clear (&self->free_lists[i]);
    }

  sit_vulkan_allocator_unref (self->allocator);

  g_free (self);
}

/* must not be 0:
 * gets exponent for next power of 2 that's >= num.
 * So num=1234 gets 11, because 2048 = 2^11 */
static gsize
find_slot (gsize num)
{
  return g_bit_storage (num - 1);
}

static void
sit_vulkan_buddy_allocator_alloc (SitVulkanAllocator  *allocator,
                                  VkDeviceSize         size,
                                  VkDeviceSize         align,
                                  SitVulkanAllocation *alloc)
{
  SitVulkanBuddyAllocator *self = (SitVulkanBuddyAllocator *) allocator;
  gsize slot;
  int i;

  size = MAX (size, align);

  slot = find_slot (size);
  if (slot >= self->block_size_slot)
    {
      sit_vulkan_alloc (self->allocator, size, align, alloc);
      return;
    }

  slot = MIN (self->block_size_slot - slot, N_SUBDIVISIONS) - 1;
  for (i = slot; i >= 0; i--)
    {
      if (sit_vulkan_allocation_list_get_size (&self->free_lists[i]) > 0)
        break;
    }
  if (i < 0)
    {
      if (self->cache.vk_memory)
        {
          *alloc = self->cache;
          self->cache.vk_memory = VK_NULL_HANDLE;
        }
      else
        {
          /* We force alignment to our size, so that we can use offset
           * to find the buddy allocation.
           */
          sit_vulkan_alloc (self->allocator, 1 << self->block_size_slot, 1 << self->block_size_slot, alloc);
        }
    }
  else
    {
      gsize n = sit_vulkan_allocation_list_get_size (&self->free_lists[i]);
      *alloc = *sit_vulkan_allocation_list_get (&self->free_lists[i], n - 1);
      sit_vulkan_allocation_list_set_size (&self->free_lists[i], n - 1);
    }

  while (i != slot)
    {
      i++;
      alloc->size >>= 1;
      sit_vulkan_allocation_list_append (&self->free_lists[i], alloc);
      alloc->offset += alloc->size;
      if (alloc->map)
        alloc->map += alloc->size;
    }

  g_assert (alloc->size >= size);
}

static void
sit_vulkan_buddy_allocator_free (SitVulkanAllocator  *allocator,
                                 SitVulkanAllocation *alloc)
{
  SitVulkanBuddyAllocator *self = (SitVulkanBuddyAllocator *) allocator;
  gsize slot, i, n;

  slot = find_slot (alloc->size);
  if (slot >= self->block_size_slot)
    {
      sit_vulkan_free (self->allocator, alloc);
      return;
    }

  slot = MIN (self->block_size_slot - slot, N_SUBDIVISIONS) - 1;
restart:
  n = sit_vulkan_allocation_list_get_size (&self->free_lists[slot]);
  for (i = 0; i < n; i++)
    {
      SitVulkanAllocation *maybe_buddy = sit_vulkan_allocation_list_index (&self->free_lists[slot], i);
      if (maybe_buddy->vk_memory == alloc->vk_memory &&
          maybe_buddy->offset == (alloc->offset ^ alloc->size))
        {
          if (i < n - 1)
            *maybe_buddy = *sit_vulkan_allocation_list_get (&self->free_lists[slot], n - 1);
          sit_vulkan_allocation_list_set_size (&self->free_lists[slot], n - 1);
          if (alloc->map && alloc->offset & alloc->size)
            alloc->map -= alloc->size;
          alloc->offset &= ~alloc->size;
          alloc->size <<= 1;
          if (slot == 0)
            {
              if (self->cache.vk_memory == VK_NULL_HANDLE)
                self->cache = *alloc;
              else
                sit_vulkan_free (self->allocator, alloc);
              return;
            }
          else
            {
              slot--;
              /* no idea how to make this look good with loops */
              goto restart;
            }
        }
    }
  sit_vulkan_allocation_list_append (&self->free_lists[slot], alloc);
}

SitVulkanAllocator *
sit_vulkan_buddy_allocator_new (SitVulkanAllocator *allocator,
                                gsize               block_size)
{
  SitVulkanBuddyAllocator *self;
  gsize i;

  self = g_new0 (SitVulkanBuddyAllocator, 1);
  self->allocator_class.ref_count = 1;
  self->allocator_class.free_allocator = sit_vulkan_buddy_allocator_free_allocator;
  self->allocator_class.alloc = sit_vulkan_buddy_allocator_alloc;
  self->allocator_class.free = sit_vulkan_buddy_allocator_free;
  self->allocator = allocator;
  self->block_size_slot = find_slot (block_size);

  for (i = 0; i < N_SUBDIVISIONS; i++)
    {
      sit_vulkan_allocation_list_init (&self->free_lists[i]);
    }

  return (SitVulkanAllocator *) self;
}

/* }}} */
/* {{{ stats allocator ***/

typedef struct _SitVulkanStatsAllocator SitVulkanStatsAllocator;

struct _SitVulkanStatsAllocator
{
  SitVulkanAllocator allocator_class;

  SitVulkanAllocator *allocator;

  gsize n_alloc;
  gsize n_free;

  gsize n_bytes_requested;
  gsize n_bytes_allocated;
  gsize n_bytes_freed;
};

static void
sit_vulkan_stats_allocator_dump_stats (SitVulkanStatsAllocator *self,
                                       const char              *reason)
{
  g_printerr ("%s\n", reason);
  g_printerr ("  %zu bytes requested in %zu allocations\n", self->n_bytes_requested, self->n_alloc);
  g_printerr ("  %zu bytes allocated (%.2f%% overhead)\n", self->n_bytes_allocated,
              (self->n_bytes_allocated - self->n_bytes_requested) * 100. / self->n_bytes_requested);
  g_printerr ("  %zu bytes freed in %zu frees\n", self->n_bytes_freed , self->n_free);
  g_printerr ("  %zu bytes remaining in %zu allocations\n",
              self->n_bytes_allocated - self->n_bytes_freed, self->n_alloc - self->n_free);
}

static void
sit_vulkan_stats_allocator_free_allocator (SitVulkanAllocator *allocator)
{
  SitVulkanStatsAllocator *self = (SitVulkanStatsAllocator *) allocator;

  g_assert (self->n_alloc == self->n_free);
  g_assert (self->n_bytes_allocated == self->n_bytes_freed);

  sit_vulkan_allocator_unref (self->allocator);

  g_free (self);
}

static void
sit_vulkan_stats_allocator_alloc (SitVulkanAllocator  *allocator,
                                  VkDeviceSize         size,
                                  VkDeviceSize         align,
                                  SitVulkanAllocation *alloc)
{
  SitVulkanStatsAllocator *self = (SitVulkanStatsAllocator *) allocator;

  sit_vulkan_alloc (self->allocator, size, align, alloc);

  self->n_alloc++;
  self->n_bytes_requested += size;
  self->n_bytes_allocated += alloc->size;

  sit_vulkan_stats_allocator_dump_stats (self, "alloc()");
}

static void
sit_vulkan_stats_allocator_free (SitVulkanAllocator  *allocator,
                                 SitVulkanAllocation *alloc)
{
  SitVulkanStatsAllocator *self = (SitVulkanStatsAllocator *) allocator;

  self->n_free++;
  self->n_bytes_freed += alloc->size;

  sit_vulkan_free (self->allocator, alloc);

  sit_vulkan_stats_allocator_dump_stats (self, "free()");
}

SitVulkanAllocator *
sit_vulkan_stats_allocator_new (SitVulkanAllocator *allocator)
{
  SitVulkanStatsAllocator *self;

  self = g_new0 (SitVulkanStatsAllocator, 1);
  self->allocator_class.ref_count = 1;
  self->allocator_class.free_allocator = sit_vulkan_stats_allocator_free_allocator;
  self->allocator_class.alloc = sit_vulkan_stats_allocator_alloc;
  self->allocator_class.free = sit_vulkan_stats_allocator_free;
  self->allocator = allocator;

  return (SitVulkanAllocator *) self;
}

/* }}} */
/* {{{ external allocator ***/

typedef struct _SitVulkanExteralAllocator SitVulkanExteralAllocator;

struct _SitVulkanExteralAllocator
{
  SitVulkanAllocator allocator_class;

  VkDevice device; /* no reference held */
};

static void
sit_vulkan_external_allocator_free_allocator (SitVulkanAllocator *allocator)
{
  g_free (allocator);
}

static void
sit_vulkan_external_allocator_alloc (SitVulkanAllocator  *allocator,
                                     VkDeviceSize         size,
                                     VkDeviceSize         alignment,
                                     SitVulkanAllocation *alloc)
{
  alloc->vk_memory = VK_NULL_HANDLE;
  alloc->map = NULL;
  alloc->offset = 0;
  alloc->size = size;
  alloc->memory_flags = 0;
}

static void
sit_vulkan_external_allocator_free (SitVulkanAllocator  *allocator,
                                    SitVulkanAllocation *alloc)
{
  SitVulkanExteralAllocator *self = (SitVulkanExteralAllocator *) allocator;

  g_assert (alloc->map == NULL);

  if (alloc->vk_memory)
    vkFreeMemory (self->device,
                  alloc->vk_memory,
                  NULL);
}

/* The external allocator assumes you call alloc() and then set alloc->vk_memory
 * manually.
 * You can even usnet it before calling free() if you set it back to VK_NULL_HANDLE.
 */
SitVulkanAllocator *
sit_vulkan_external_allocator_new (VkDevice device)
{
  SitVulkanExteralAllocator *self;

  self = g_new0 (SitVulkanExteralAllocator, 1);
  self->allocator_class.ref_count = 1;
  self->allocator_class.free_allocator = sit_vulkan_external_allocator_free_allocator;
  self->allocator_class.alloc = sit_vulkan_external_allocator_alloc;
  self->allocator_class.free = sit_vulkan_external_allocator_free;
  self->device = device;

  return (SitVulkanAllocator *) self;
}

/* }}} */

