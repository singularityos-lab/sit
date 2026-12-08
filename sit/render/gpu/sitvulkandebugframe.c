#include "config.h"

#include "sitvulkandebugframeprivate.h"

#include "sitgpuopprivate.h"
#include "sitdebugnodeprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sit/inspector/window.h"

typedef struct _SitVulkanDebugEntry SitVulkanDebugEntry;

/* for position tracking, we can't use 0 because that's a valid index */
#define NO_ITEM G_MAXSIZE

struct _SitVulkanDebugEntry {
  SitRenderNode *node;
  guint pos;
  /* positions in the debug array or NO_ITEM if none */
  gsize parent;
  gsize first_child;
  SitDebugProfile profile;
};

#define SIT_ARRAY_NAME sit_vulkan_debug
#define SIT_ARRAY_TYPE_NAME SitVulkanDebug
#define SIT_ARRAY_ELEMENT_TYPE SitVulkanDebugEntry
#define SIT_ARRAY_BY_VALUE 1
#include "sit/display/sitarrayimpl.c"

struct _SitVulkanDebugFrame
{
  SitVulkanFrame parent_instance;

  SitRenderNode *node;

  gsize n_ops;
  SitVulkanDebug debug;
  gsize debug_current;

  float vk_timestamp_scale;
  gsize pool_size;

  VkQueryPool vk_timestamp_pool;
  uint64_t *timestamp_pool_values;
  gsize *timestamp_pool_nodes;
  VkQueryPool vk_pixels_pool;
  uint64_t *pixels_pool_values;
};

struct _SitVulkanDebugFrameClass
{
  SitVulkanFrameClass parent_class;
};

G_DEFINE_TYPE (SitVulkanDebugFrame, sit_vulkan_debug_frame, SIT_TYPE_VULKAN_FRAME)

#if !GLIB_CHECK_VERSION(2, 87, 3)
#define g_get_monotonic_time_ns() (1000 * g_get_monotonic_time ())
#endif

static void
sit_vulkan_debug_frame_submit_ops (SitVulkanFrame        *frame,
                                   SitVulkanCommandState *state,
                                   SitGpuOp              *op)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);

  if (self->n_ops > self->pool_size)
    {
      SitVulkanDevice *device;
      VkDevice vk_device;

      device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (SIT_GPU_FRAME (self)));
      vk_device = sit_vulkan_device_get_vk_device (device);

      g_free (self->timestamp_pool_values);
      g_free (self->timestamp_pool_nodes);
      vkDestroyQueryPool (vk_device,
                          self->vk_timestamp_pool,
                          NULL);
      /* reserve 50% more than needed */
      self->pool_size = 3 * self->n_ops / 2;

      self->timestamp_pool_values = g_new (uint64_t, self->pool_size * 2);
      self->timestamp_pool_nodes = g_new (gsize, self->pool_size);
      SIT_RENDER_VK_CHECK (vkCreateQueryPool, vk_device,
                                       &(VkQueryPoolCreateInfo) {
                                           .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                           .flags = 0,
                                           VK_QUERY_TYPE_TIMESTAMP,
                                           .queryCount = self->pool_size * 2,
                                       },
                                       NULL,
                                       &self->vk_timestamp_pool);

      self->pixels_pool_values = g_new (uint64_t, self->pool_size);
      SIT_RENDER_VK_CHECK (vkCreateQueryPool, vk_device,
                                       &(VkQueryPoolCreateInfo) {
                                           .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                           .flags = 0,
                                           VK_QUERY_TYPE_PIPELINE_STATISTICS,
                                           .queryCount = self->pool_size,
                                           .pipelineStatistics = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT,
                                       },
                                       NULL,
                                       &self->vk_pixels_pool);
    }

  vkCmdResetQueryPool (state->vk_command_buffer, self->vk_timestamp_pool, 0, self->n_ops * 2);
  self->n_ops = 0;

  while (op)
    {
      if (op->node_id == NO_ITEM)
        {
          op = sit_gpu_op_vk_command (op, SIT_GPU_FRAME (frame), state);
        }
      else
        {
          SitVulkanDebugEntry *entry;

          self->timestamp_pool_nodes[self->n_ops] = op->node_id;
          vkCmdBeginQuery (state->vk_command_buffer,
                           self->vk_pixels_pool,
                           self->n_ops,
                           0);
          vkCmdWriteTimestamp (state->vk_command_buffer,
                               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                               self->vk_timestamp_pool,
                               self->n_ops * 2);
          entry = sit_vulkan_debug_get (&self->debug, op->node_id);
/* silence the warning about g_get_monotonic_time_ns() not existing yet, we actually check the version */
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
          entry->profile.self.cpu_submit_ns -= g_get_monotonic_time_ns ();

          op = sit_gpu_op_vk_command (op, SIT_GPU_FRAME (frame), state);

          entry->profile.self.cpu_submit_ns += g_get_monotonic_time_ns ();
G_GNUC_END_IGNORE_DEPRECATIONS

          vkCmdWriteTimestamp (state->vk_command_buffer,
                               VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                               self->vk_timestamp_pool,
                               self->n_ops * 2 + 1);
          vkCmdEndQuery (state->vk_command_buffer,
                         self->vk_pixels_pool,
                         self->n_ops);
          self->n_ops++;
        }
    }
}

static void
sit_vulkan_debug_frame_setup (SitGpuFrame *frame)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);
  SitVulkanDevice *device;
  VkPhysicalDeviceProperties vk_props;

  SIT_GPU_FRAME_CLASS (sit_vulkan_debug_frame_parent_class)->setup (frame);

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame));

  vkGetPhysicalDeviceProperties (sit_vulkan_device_get_vk_physical_device (device), &vk_props);
  self->vk_timestamp_scale = vk_props.limits.timestampPeriod;
}

static SitRenderNode *
sit_vulkan_debug_frame_filter_node (SitRenderReplay *replay,
                                    SitRenderNode   *node,
                                    gpointer         user_data)
{
  SitVulkanDebugFrame *self = user_data;
  SitVulkanDebugEntry *entry;
  SitRenderNode *result, *child;
  gsize pos;

  pos = self->debug_current;
  /* node wasn't rendered */
  if (pos == NO_ITEM)
    return sit_render_replay_default (replay, node);

  entry = sit_vulkan_debug_get (&self->debug, pos);

  self->debug_current = entry->first_child;
  child = sit_render_replay_default (replay, node);

  entry->profile.self.cpu_record_ns = entry->profile.total.cpu_record_ns;
  entry->profile.total.cpu_submit_ns = entry->profile.self.cpu_submit_ns;
  entry->profile.total.gpu_ns = entry->profile.self.gpu_ns;
  entry->profile.total.gpu_pixels = entry->profile.self.gpu_pixels;
  entry->profile.total.n_offscreens = entry->profile.self.n_offscreens;
  entry->profile.total.offscreen_pixels = entry->profile.self.offscreen_pixels;
  entry->profile.total.n_uploads = entry->profile.self.n_uploads;
  entry->profile.total.upload_pixels = entry->profile.self.upload_pixels;
  entry->profile.total.n_bases = entry->profile.self.n_bases;
  entry->profile.total.base_pixels = entry->profile.self.base_pixels;
  if (entry->first_child != NO_ITEM)
    {
      gsize i, n_children;

      sit_render_node_get_children (entry->node, &n_children);
      for (i = 0; i < n_children; i++)
        {
          SitVulkanDebugEntry *child_entry = sit_vulkan_debug_get (&self->debug, entry->first_child + i);
          entry->profile.self.cpu_record_ns -= child_entry->profile.total.cpu_record_ns;
          entry->profile.total.cpu_submit_ns += child_entry->profile.total.cpu_submit_ns;
          entry->profile.total.gpu_ns += child_entry->profile.total.gpu_ns;
          entry->profile.total.gpu_pixels += child_entry->profile.total.gpu_pixels;
          entry->profile.total.n_offscreens += child_entry->profile.total.n_offscreens;
          entry->profile.total.offscreen_pixels += child_entry->profile.total.offscreen_pixels;
          entry->profile.total.n_uploads += child_entry->profile.total.n_uploads;
          entry->profile.total.upload_pixels += child_entry->profile.total.upload_pixels;
          entry->profile.total.n_bases += child_entry->profile.total.n_bases;
          entry->profile.total.base_pixels += child_entry->profile.total.base_pixels;
        }
    }
  entry->profile.self.cpu_ns = entry->profile.self.cpu_record_ns + entry->profile.self.cpu_submit_ns;
  entry->profile.total.cpu_ns = entry->profile.total.cpu_record_ns + entry->profile.total.cpu_submit_ns;

  result = sit_debug_node_new_profile (child,
                                       &entry->profile,
                                       g_strdup_printf ("record total   : %lluns\n"
                                                        "record self    : %lluns\n"
                                                        "submit total   : %lluns\n"
                                                        "submit self    : %lluns\n"
                                                        "GPU total      : %lluns\n"
                                                        "GPU self       : %lluns\n"
                                                        "pixels total   : %llu\n"
                                                        "pixels self    : %llu\n"
                                                        "offscreen total: %zu @ %llu\n"
                                                        "offscreen self : %zu @ %llu"
                                                        "upload total   : %zu @ %llu\n"
                                                        "upload self    : %zu @ %llu\n"
                                                        "base total     : %zu @ %llu\n"
                                                        "base self      : %zu @ %llu",
                                                        (long long unsigned) entry->profile.total.cpu_record_ns,
                                                        (long long unsigned) entry->profile.self.cpu_record_ns,
                                                        (long long unsigned) entry->profile.total.cpu_submit_ns,
                                                        (long long unsigned) entry->profile.self.cpu_submit_ns,
                                                        (long long unsigned) entry->profile.total.gpu_ns,
                                                        (long long unsigned) entry->profile.self.gpu_ns,
                                                        (long long unsigned) entry->profile.total.gpu_pixels,
                                                        (long long unsigned) entry->profile.self.gpu_pixels,
                                                        entry->profile.total.n_offscreens,
                                                        (long long unsigned) entry->profile.total.offscreen_pixels,
                                                        entry->profile.self.n_offscreens,
                                                        (long long unsigned) entry->profile.self.offscreen_pixels,
                                                        entry->profile.total.n_uploads,
                                                        (long long unsigned) entry->profile.total.upload_pixels,
                                                        entry->profile.self.n_uploads,
                                                        (long long unsigned) entry->profile.self.upload_pixels,
                                                        entry->profile.total.n_bases,
                                                        (long long unsigned) entry->profile.total.base_pixels,
                                                        entry->profile.self.n_bases,
                                                        (long long unsigned) entry->profile.self.base_pixels));
  sit_render_node_unref (child);

  self->debug_current = pos + 1;

  return result;
}

static void
sit_vulkan_debug_frame_process (SitVulkanDebugFrame *self)
{
  SitRenderReplay *replay;
  SitRenderNode *result;

  g_assert (self->debug_current == NO_ITEM);

  self->debug_current = 0;
  replay = sit_render_replay_new ();
  sit_render_replay_set_node_filter (replay,
                                     sit_vulkan_debug_frame_filter_node,
                                     self,
                                     NULL);
  result = sit_render_replay_filter_node (replay, self->node);
  sit_render_replay_free (replay);

  sit_inspector_add_profile_node (sit_gpu_device_get_display (sit_gpu_frame_get_device (SIT_GPU_FRAME (self))),
                                  self->node,
                                  result);

  sit_render_node_unref (result);
  self->debug_current = NO_ITEM;
}

static void
sit_vulkan_debug_frame_cleanup (SitGpuFrame *frame)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);
  SitVulkanDevice *device;
  VkDevice vk_device;
  gsize i;

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (frame));
  vk_device = sit_vulkan_device_get_vk_device (device);

  SIT_RENDER_VK_CHECK (vkGetQueryPoolResults, vk_device,
                                       self->vk_timestamp_pool,
                                       0,
                                       2 * self->n_ops,
                                       2 * self->n_ops * sizeof (uint64_t),
                                       self->timestamp_pool_values,
                                       sizeof (uint64_t),
                                       VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
  SIT_RENDER_VK_CHECK (vkGetQueryPoolResults, vk_device,
                                       self->vk_pixels_pool,
                                       0,
                                       self->n_ops,
                                       self->n_ops * sizeof (uint64_t),
                                       self->pixels_pool_values,
                                       sizeof (uint64_t),
                                       VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
  for (i = 0; i < self->n_ops; i++)
    {
      SitVulkanDebugEntry *entry;

      g_assert (self->timestamp_pool_nodes[i] < sit_vulkan_debug_get_size (&self->debug));
      entry = sit_vulkan_debug_get (&self->debug, self->timestamp_pool_nodes[i]);
      entry->profile.self.gpu_ns += (self->timestamp_pool_values[2 * i + 1] - self->timestamp_pool_values[2 * i])
                                 * self->vk_timestamp_scale;
      entry->profile.self.gpu_pixels += self->pixels_pool_values[i];
    }

  if (self->node)
    sit_vulkan_debug_frame_process (self);

  sit_vulkan_debug_clear (&self->debug);
  g_clear_pointer (&self->node, sit_render_node_unref);

  self->n_ops = 0;
  g_assert (self->debug_current == NO_ITEM);

  SIT_GPU_FRAME_CLASS (sit_vulkan_debug_frame_parent_class)->cleanup (frame);
}

static gpointer
sit_vulkan_debug_frame_alloc_op (SitGpuFrame         *frame,
                                 const SitGpuOpClass *op_class)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);
  SitGpuOp *op;

  self->n_ops++;

  op = SIT_GPU_FRAME_CLASS (sit_vulkan_debug_frame_parent_class)->alloc_op (frame, op_class);
  op->node_id = self->debug_current;

  return op;
}

static void
sit_vulkan_debug_frame_start_node (SitGpuFrame   *frame,
                                   SitRenderNode *node,
                                   gsize          pos)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);
  SitVulkanDebugEntry *entry;

  SIT_GPU_FRAME_CLASS (sit_vulkan_debug_frame_parent_class)->start_node (frame, node, pos);

  if (self->debug_current == NO_ITEM)
    {
      if (sit_vulkan_debug_get_size (&self->debug) == 0)
        {
          sit_vulkan_debug_append (&self->debug,
                                   &(SitVulkanDebugEntry) {
                                     .node = node,
                                     .pos = pos,
                                     .parent = NO_ITEM,
                                     .first_child = NO_ITEM
                                   });
          self->node = sit_render_node_ref (node);
        }
      self->debug_current = 0;
    }
  else
    {
      SitVulkanDebugEntry *cur;
      
      cur = sit_vulkan_debug_get (&self->debug, self->debug_current);
      if (cur->first_child == NO_ITEM)
        {
          SitRenderNode **children;
          gsize i, n_children;

          children = sit_render_node_get_children (cur->node, &n_children);
          g_assert (n_children > 0);
          cur->first_child = sit_vulkan_debug_get_size (&self->debug);

          for (i = 0; i < n_children; i++)
            {
              sit_vulkan_debug_append (&self->debug,
                                       &(SitVulkanDebugEntry) {
                                         .node = children[i],
                                         .pos = i,
                                         .parent = self->debug_current,
                                         .first_child = NO_ITEM,
                                       });
            }
          cur = sit_vulkan_debug_get (&self->debug, self->debug_current);
        }

      self->debug_current = cur->first_child + pos;
    }

  entry = sit_vulkan_debug_get (&self->debug, self->debug_current);

  entry->profile.total.cpu_record_ns -= g_get_monotonic_time () * 1000;
}

static void
sit_vulkan_debug_frame_end_node (SitGpuFrame *frame)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);
  SitVulkanDebugEntry *entry;

  entry = sit_vulkan_debug_get (&self->debug, self->debug_current);

  entry->profile.total.cpu_record_ns += g_get_monotonic_time () * 1000;

  self->debug_current = entry->parent;

  SIT_GPU_FRAME_CLASS (sit_vulkan_debug_frame_parent_class)->end_node (frame);
}

static SitDebugProfile *
sit_vulkan_debug_frame_get_profile (SitGpuFrame *frame)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (frame);

  if (self->debug_current == NO_ITEM)
    return NULL;

  return &sit_vulkan_debug_get (&self->debug, self->debug_current)->profile;
}

static void
sit_vulkan_debug_frame_finalize (GObject *object)
{
  SitVulkanDebugFrame *self = SIT_VULKAN_DEBUG_FRAME (object);
  SitVulkanDevice *device;
  VkDevice vk_device;

  device = SIT_VULKAN_DEVICE (sit_gpu_frame_get_device (SIT_GPU_FRAME (self)));
  vk_device = sit_vulkan_device_get_vk_device (device);

  g_free (self->timestamp_pool_values);
  g_free (self->timestamp_pool_nodes);
  vkDestroyQueryPool (vk_device,
                      self->vk_timestamp_pool,
                      NULL);

  sit_vulkan_debug_clear (&self->debug);

  G_OBJECT_CLASS (sit_vulkan_debug_frame_parent_class)->finalize (object);
}

static void
sit_vulkan_debug_frame_class_init (SitVulkanDebugFrameClass *klass)
{
  SitVulkanFrameClass *vulkan_frame_class = SIT_VULKAN_FRAME_CLASS (klass);
  SitGpuFrameClass *gpu_frame_class = SIT_GPU_FRAME_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  vulkan_frame_class->submit_ops = sit_vulkan_debug_frame_submit_ops;

  gpu_frame_class->setup = sit_vulkan_debug_frame_setup;
  gpu_frame_class->cleanup = sit_vulkan_debug_frame_cleanup;
  gpu_frame_class->alloc_op = sit_vulkan_debug_frame_alloc_op;
  gpu_frame_class->start_node = sit_vulkan_debug_frame_start_node;
  gpu_frame_class->end_node = sit_vulkan_debug_frame_end_node;
  gpu_frame_class->get_profile = sit_vulkan_debug_frame_get_profile;

  object_class->finalize = sit_vulkan_debug_frame_finalize;
}

static void
sit_vulkan_debug_frame_init (SitVulkanDebugFrame *self)
{
  self->debug_current = NO_ITEM;
  sit_vulkan_debug_init (&self->debug);
}

