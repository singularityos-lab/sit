#include "config.h"

#include "sitgpubufferprivate.h"

#include <sit/display/sitprofilerprivate.h>

typedef struct _SitGpuBufferPrivate SitGpuBufferPrivate;

struct _SitGpuBufferPrivate
{
  gsize size;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitGpuBuffer, sit_gpu_buffer, G_TYPE_OBJECT)

static guint profiler_buffer_uploads_id;
static gint64 profiler_buffer_uploads;

static void
sit_gpu_buffer_class_init (SitGpuBufferClass *klass)
{
  profiler_buffer_uploads_id = sit_profiler_define_int_counter ("buffer-uploads", "Number of bytes uploaded to GPU");
}

static void
sit_gpu_buffer_init (SitGpuBuffer *self)
{
}

void
sit_gpu_buffer_setup (SitGpuBuffer *self,
                      gsize         size)
{
  SitGpuBufferPrivate *priv = sit_gpu_buffer_get_instance_private (self);

  priv->size = size;
}

gsize
sit_gpu_buffer_get_size (SitGpuBuffer *self)
{
  SitGpuBufferPrivate *priv = sit_gpu_buffer_get_instance_private (self);

  return priv->size;
}

guchar *
sit_gpu_buffer_map (SitGpuBuffer *self)
{
  return SIT_GPU_BUFFER_GET_CLASS (self)->map (self);
}

void
sit_gpu_buffer_unmap (SitGpuBuffer *self,
                      gsize         used)
{
  SIT_GPU_BUFFER_GET_CLASS (self)->unmap (self, used);

  profiler_buffer_uploads += used;
  sit_profiler_set_int_counter (profiler_buffer_uploads_id, profiler_buffer_uploads);
}

