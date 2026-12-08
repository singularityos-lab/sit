#include "config.h"

#include "sitvulkanrenderer.h"

#include "sitgpurendererprivate.h"

#include <glib/gi18n-lib.h>

#ifdef SIT_RENDERING_VULKAN

#include "sitvulkandeviceprivate.h"
#include "sitvulkandebugframeprivate.h"
#include "sitvulkanframeprivate.h"
#include "sitvulkanimageprivate.h"

#include "sit/display/sitvulkancontextprivate.h"
#include "sit/display/sitdisplaydisplayprivate.h"
#endif

struct _SitVulkanRenderer
{
  SitGpuRenderer parent_instance;

#ifdef SIT_RENDERING_VULKAN
  guint n_targets;
  SitGpuImage **targets;
#endif
};

struct _SitVulkanRendererClass
{
  SitGpuRendererClass parent_class;
};

G_DEFINE_TYPE (SitVulkanRenderer, sit_vulkan_renderer, SIT_TYPE_GPU_RENDERER)

#ifdef SIT_RENDERING_VULKAN
static void
sit_vulkan_renderer_free_targets (SitVulkanRenderer *self)
{
  guint i;

  for (i = 0; i < self->n_targets; i++)
    {
      g_object_unref (self->targets[i]);
    }

  g_clear_pointer (&self->targets, g_free);
  self->n_targets = 0;
}

static void
sit_vulkan_renderer_update_images_cb (SitVulkanContext  *context,
                                      SitVulkanRenderer *self)
{
  SitVulkanDevice *device;
  SitSurface *surface;
  guint width, height;
  guint i;

  surface = sit_renderer_get_surface (SIT_RENDERER (self));
  if (surface == NULL)
    return;

  device = SIT_VULKAN_DEVICE (sit_gpu_renderer_get_device (SIT_GPU_RENDERER (self)));

  sit_vulkan_renderer_free_targets (self);

  self->n_targets = sit_vulkan_context_get_n_images (context);
  self->targets = g_new (SitGpuImage *, self->n_targets);

  sit_draw_context_get_buffer_size (SIT_DRAW_CONTEXT (context), &width, &height);

  for (i = 0; i < self->n_targets; i++)
    {
      self->targets[i] = sit_vulkan_image_new_for_swapchain (device,
                                                             sit_vulkan_context_get_image (context, i),
                                                             sit_vulkan_context_get_image_format (context),
                                                             sit_vulkan_context_get_memory_format (context),
                                                             width, height);
    }
}

static SitDrawContext *
sit_vulkan_renderer_create_context (SitGpuRenderer       *renderer,
                                    SitDisplay           *display,
                                    SitSurface           *surface,
                                    SitGpuOptimizations  *supported,
                                    GError              **error)
{
  SitVulkanRenderer *self = SIT_VULKAN_RENDERER (renderer);
  SitVulkanContext *context;

  context = sit_display_create_vulkan_context (display, surface, error);
  if (context == NULL)
    return NULL;

  g_signal_connect (context,
                    "images-updated",
                    G_CALLBACK (sit_vulkan_renderer_update_images_cb),
                    self);
  sit_vulkan_renderer_update_images_cb (context, self);

  *supported = -1;
  if (!(display->vulkan_features & SIT_VULKAN_FEATURE_DUAL_SOURCE_BLEND))
    *supported &= ~SIT_GPU_OPTIMIZE_DUAL_BLEND;
  if (!(display->vulkan_features & SIT_VULKAN_FEATURE_PROFILE))
    *supported &= ~SIT_GPU_OPTIMIZE_PROFILE;

  return SIT_DRAW_CONTEXT (context);
}

static void
sit_vulkan_renderer_make_current (SitGpuRenderer *renderer)
{
}

static gpointer
sit_vulkan_renderer_save_current (SitGpuRenderer *renderer)
{
  return NULL;
}

static void
sit_vulkan_renderer_restore_current (SitGpuRenderer *renderer,
                                     gpointer        current)
{
}

static SitGpuImage *
sit_vulkan_renderer_get_backbuffer (SitGpuRenderer *renderer)
{
  SitVulkanRenderer *self = SIT_VULKAN_RENDERER (renderer);
  SitVulkanContext *context;
  
  context = SIT_VULKAN_CONTEXT (sit_gpu_renderer_get_context (renderer));

  return g_object_ref (self->targets[sit_vulkan_context_get_draw_index (context)]);
}

static void
sit_vulkan_renderer_unrealize (SitRenderer *renderer)
{
  SitVulkanRenderer *self = SIT_VULKAN_RENDERER (renderer);

  sit_vulkan_renderer_free_targets (self);
  g_signal_handlers_disconnect_by_func (sit_gpu_renderer_get_context (SIT_GPU_RENDERER (self)),
                                        sit_vulkan_renderer_update_images_cb,
                                        self);

  SIT_RENDERER_CLASS (sit_vulkan_renderer_parent_class)->unrealize (renderer);
}

#else /* !SIT_RENDERING_VULKAN */

static gboolean
sit_vulkan_renderer_realize (SitRenderer  *renderer,
                             SitDisplay   *display,
                             SitSurface   *surface,
                             gboolean      attach,
                             GError      **error)
{
  g_set_error_literal (error, SIT_VULKAN_ERROR, SIT_VULKAN_ERROR_NOT_AVAILABLE,
                       _("Vulkan support disabled during SIT build"));

  return FALSE;
}
#endif /* SIT_RENDERING_VULKAN */

static void
sit_vulkan_renderer_class_init (SitVulkanRendererClass *klass)
{
  SitRendererClass *renderer_class = SIT_RENDERER_CLASS (klass);
#ifdef SIT_RENDERING_VULKAN
  SitGpuRendererClass *gpu_renderer_class = SIT_GPU_RENDERER_CLASS (klass);

  gpu_renderer_class->frame_type = SIT_TYPE_VULKAN_FRAME;
  gpu_renderer_class->profile_frame_type = SIT_TYPE_VULKAN_DEBUG_FRAME;

  gpu_renderer_class->get_device = sit_vulkan_device_get_for_display;
  gpu_renderer_class->create_context = sit_vulkan_renderer_create_context;
  gpu_renderer_class->make_current = sit_vulkan_renderer_make_current;
  gpu_renderer_class->save_current = sit_vulkan_renderer_save_current;
  gpu_renderer_class->restore_current = sit_vulkan_renderer_restore_current;
  gpu_renderer_class->get_backbuffer = sit_vulkan_renderer_get_backbuffer;

  renderer_class->unrealize = sit_vulkan_renderer_unrealize;
#else
  renderer_class->realize = sit_vulkan_renderer_realize;
#endif
}

static void
sit_vulkan_renderer_init (SitVulkanRenderer *self)
{
}

/**
 * sit_vulkan_renderer_new:
 *
 * Creates a new Vulkan renderer.
 *
 * The Vulkan renderer is a renderer that uses the Vulkan library for
 * rendering.
 *
 * This renderer will fail to realize when SIT was not compiled with
 * Vulkan support.
 *
 * Returns: a new Vulkan renderer
 **/
SitRenderer *
sit_vulkan_renderer_new (void)
{
  return g_object_new (SIT_TYPE_VULKAN_RENDERER, NULL);
}
