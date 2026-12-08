#include "config.h"

#include "sitgpurendererprivate.h"

#include "sitrenderdebugprivate.h"
#include "sitgpudeviceprivate.h"
#include "sitgpuframeprivate.h"
#include "sitrenderprivate.h"
#include "sitrendererprivate.h"
#include "sitrendernodeprivate.h"
#include "sitgpuimageprivate.h"

#include "sit/display/sitdisplaydebugprivate.h"
#include "sit/display/sitdisplaydisplayprivate.h"
#include "sit/display/sitdmabuftextureprivate.h"
#include "sit/display/sitmemorytextureprivate.h"
#include "sit/display/sitdrawcontextprivate.h"
#include "sit/display/sitprofilerprivate.h"
#include "sit/display/sittextureprivate.h"
#include "sit/display/sitdrawcontextprivate.h"
#include "sit/display/sitcolorstateprivate.h"

#include <graphene.h>

#define SIT_GPU_MAX_FRAMES 4

static const SitDebugKey sit_gpu_optimization_keys[] = {
  { "clear",     SIT_GPU_OPTIMIZE_CLEAR,             "Use shaders instead of vkCmdClearAttachment()/glClear()" },
  { "merge",     SIT_GPU_OPTIMIZE_MERGE,             "Use one vkCmdDraw()/glDrawArrays() per operation" },
  { "blit",      SIT_GPU_OPTIMIZE_BLIT,              "Use shaders instead of vkCmdBlit()/glBlitFramebuffer()" },
  { "gradients", SIT_GPU_OPTIMIZE_GRADIENTS,         "Don't supersample gradients" },
  { "mipmap",    SIT_GPU_OPTIMIZE_MIPMAP,            "Avoid creating mipmaps" },
  { "to-image",  SIT_GPU_OPTIMIZE_TO_IMAGE,          "Don't fast-path creation of images for nodes" },
  { "occlusion", SIT_GPU_OPTIMIZE_OCCLUSION_CULLING, "Disable occlusion culling via opaque node tracking" },
  { "repeat",    SIT_GPU_OPTIMIZE_REPEAT,            "Repeat drawing operations instead of using offscreen and GL_REPEAT" },
  { "profile",   SIT_GPU_OPTIMIZE_PROFILE,           "Disable profiling support" },
};

typedef struct _SitGpuRendererPrivate SitGpuRendererPrivate;

struct _SitGpuRendererPrivate
{
  SitGpuDevice *device;
  SitDrawContext *context;
  SitGpuOptimizations optimizations;

  SitGpuFrame *frames[SIT_GPU_MAX_FRAMES];
};

static void     sit_gpu_renderer_dmabuf_downloader_init         (SitDmabufDownloaderInterface   *iface);

G_DEFINE_TYPE_EXTENDED (SitGpuRenderer, sit_gpu_renderer, SIT_TYPE_RENDERER, 0,
                        G_ADD_PRIVATE (SitGpuRenderer)
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_DMABUF_DOWNLOADER,
                                               sit_gpu_renderer_dmabuf_downloader_init))

static void
sit_gpu_renderer_make_current (SitGpuRenderer *self)
{
  SIT_GPU_RENDERER_GET_CLASS (self)->make_current (self);
}

static gpointer
sit_gpu_renderer_save_current (SitGpuRenderer *self)
{
  return SIT_GPU_RENDERER_GET_CLASS (self)->save_current (self);
}

static void
sit_gpu_renderer_restore_current (SitGpuRenderer *self,
                                  gpointer        current)
{
  SIT_GPU_RENDERER_GET_CLASS (self)->restore_current (self, current);
}

static SitGpuFrame *
sit_gpu_renderer_create_frame (SitGpuRenderer *self)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuRendererClass *klass = SIT_GPU_RENDERER_GET_CLASS (self);
  SitGpuFrame *result;

  if (SIT_RENDERER_DEBUG_CHECK (SIT_RENDERER (self), PROFILE) &&
      priv->optimizations & SIT_GPU_OPTIMIZE_PROFILE)
    result = g_object_new (klass->profile_frame_type, NULL);
  else
    result = g_object_new (klass->frame_type, NULL);

  sit_gpu_frame_setup (result, self, priv->device, priv->optimizations);

  return result;
}

static SitGpuFrame *
sit_gpu_renderer_get_frame (SitGpuRenderer *self)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuFrame *earliest_frame = NULL;
  gint64 earliest_time = G_MAXINT64;
  guint i;

  for (i = 0; i < G_N_ELEMENTS (priv->frames); i++)
    {
      gint64 timestamp;

      if (priv->frames[i] == NULL)
        {
          priv->frames[i] = sit_gpu_renderer_create_frame (self);
          return priv->frames[i];
        }

      if (!sit_gpu_frame_is_busy (priv->frames[i]))
        return priv->frames[i];

      timestamp = sit_gpu_frame_get_timestamp (priv->frames[i]);
      if (timestamp < earliest_time)
        {
          earliest_time = timestamp;
          earliest_frame = priv->frames[i];
        }
    }

  g_assert (earliest_frame);

  sit_gpu_frame_wait (earliest_frame);

  return earliest_frame;
}

static void
sit_gpu_renderer_dmabuf_downloader_close (SitDmabufDownloader *downloader)
{
  sit_renderer_unrealize (SIT_RENDERER (downloader));
}

static gboolean
sit_gpu_renderer_dmabuf_downloader_download (SitDmabufDownloader   *downloader,
                                             SitDmabufTexture      *texture,
                                             guchar                *data,
                                             const SitMemoryLayout *layout,
                                             SitColorState         *color_state)
{
  SitGpuRenderer *self = SIT_GPU_RENDERER (downloader);
  SitGpuFrame *frame;
  gpointer previous;
  gboolean retval = FALSE;

  previous = sit_gpu_renderer_save_current (self);

  sit_gpu_renderer_make_current (self);

  frame = sit_gpu_renderer_get_frame (self);

  if (sit_gpu_frame_download_texture (frame,
                                      g_get_monotonic_time (),
                                      SIT_TEXTURE (texture),
                                      data,
                                      layout,
                                      color_state))
    {
      retval = TRUE;

      SIT_DISPLAY_NOTE_FOR (sit_dmabuf_texture_get_display (texture), DMABUF,
                         "Used %s for downloading %dx%d dmabuf (format %.4s:%#" G_GINT64_MODIFIER "x)",
                         G_OBJECT_TYPE_NAME (downloader),
                         sit_texture_get_width (SIT_TEXTURE (texture)),
                         sit_texture_get_height (SIT_TEXTURE (texture)),
                         (char *)&(sit_dmabuf_texture_get_dmabuf (texture)->fourcc),
                         sit_dmabuf_texture_get_dmabuf (texture)->modifier);

      sit_gpu_frame_wait (frame);
    }

  sit_gpu_renderer_restore_current (self, previous);

  return retval;
}

static void
sit_gpu_renderer_dmabuf_downloader_init (SitDmabufDownloaderInterface *iface)
{
  iface->close = sit_gpu_renderer_dmabuf_downloader_close;
  iface->download = sit_gpu_renderer_dmabuf_downloader_download;
}

static gboolean
sit_gpu_renderer_realize (SitRenderer  *renderer,
                          SitDisplay   *display,
                          SitSurface   *surface,
                          gboolean      attach,
                          GError      **error)
{
  SitGpuRenderer *self = SIT_GPU_RENDERER (renderer);
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuOptimizations context_optimizations;
  G_GNUC_UNUSED gint64 start_time = SIT_PROFILER_CURRENT_TIME;

  priv->device = SIT_GPU_RENDERER_GET_CLASS (self)->get_device (display, error);
  if (priv->device == NULL)
    return FALSE;

  priv->context = SIT_GPU_RENDERER_GET_CLASS (self)->create_context (self, display, surface, &context_optimizations, error);
  if (priv->context == NULL)
    {
      g_clear_object (&priv->device);
      return FALSE;
    }
  if (attach && !sit_draw_context_attach (priv->context, error))
    {
      g_clear_object (&priv->context);
      g_clear_object (&priv->device);
      return FALSE;
    }

  priv->optimizations &= context_optimizations;

  sit_profiler_end_mark (start_time, "Realize SitGpuRenderer", NULL);

  return TRUE;
}

static void
sit_gpu_renderer_unrealize (SitRenderer *renderer)
{
  SitGpuRenderer *self = SIT_GPU_RENDERER (renderer);
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  gsize i;

  sit_gpu_renderer_make_current (self);

  for (i = 0; i < G_N_ELEMENTS (priv->frames); i++)
    {
      if (priv->frames[i] == NULL)
        break;
      if (sit_gpu_frame_is_busy (priv->frames[i]))
        sit_gpu_frame_wait (priv->frames[i]);
      g_clear_object (&priv->frames[i]);
    }

  sit_draw_context_detach (priv->context);

  g_clear_object (&priv->context);
  g_clear_object (&priv->device);
}

static SitTexture *
sit_gpu_renderer_fallback_render_texture (SitGpuRenderer        *self,
                                          SitRenderNode         *root,
                                          const graphene_rect_t *rounded_viewport)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuImage *image;
  gsize width, height, max_size, image_width, image_height;
  gsize x, y;
  SitMemoryDepth depth;
  SitColorState *color_state;
  GBytes *bytes;
  guchar *data;
  SitTexture *texture;
  cairo_region_t *clip_region;
  SitGpuFrame *frame;
  SitMemoryLayout layout;

  max_size = sit_gpu_device_get_max_image_size (priv->device);
  depth = sit_render_node_get_preferred_depth (root);
  do
    {
      image = sit_gpu_device_create_download_image (priv->device,
                                                    sit_render_node_get_preferred_depth (root),
                                                    MIN (max_size, rounded_viewport->size.width),
                                                    MIN (max_size, rounded_viewport->size.height));
      max_size /= 2;
    }
  while (image == NULL);

  width = rounded_viewport->size.width;
  height = rounded_viewport->size.height;

  if (!sit_memory_layout_try_init (&layout, 
                                   sit_gpu_image_get_format (image),
                                   width,
                                   height,
                                   1) ||
      !(data = g_malloc (layout.size)))
    {
      g_critical ("Image size %zux%zu too large", width, height);
      return NULL;
    }

  image_width = sit_gpu_image_get_width (image);
  image_height = sit_gpu_image_get_height (image);

  if (sit_gpu_image_get_conversion (image) & SIT_GPU_CONVERSION_SRGB)
    color_state = SIT_COLOR_STATE_SRGB_LINEAR;
  else
    color_state = SIT_COLOR_STATE_SRGB;

  for (y = 0; y < height; y += image_height)
    {
      for (x = 0; x < width; x += image_width)
        {
          gsize tile_width, tile_height;
          SitMemoryLayout sub;

          tile_width = MIN (image_width, width - x);
          tile_height = MIN (image_height, height - y);
          texture = NULL;

          if (image == NULL)
            {
              image = sit_gpu_device_create_download_image (priv->device,
                                                            depth,
                                                            tile_width, tile_height);

              if (sit_gpu_image_get_conversion (image) & SIT_GPU_CONVERSION_SRGB)
                color_state = SIT_COLOR_STATE_SRGB_LINEAR;
              else
                color_state = SIT_COLOR_STATE_SRGB;
            }

          clip_region = cairo_region_create_rectangle (&(cairo_rectangle_int_t) {
                                                           0, 0,
                                                           tile_width, tile_height
                                                       });
          frame = sit_gpu_renderer_get_frame (self);
          sit_gpu_frame_render (frame,
                                g_get_monotonic_time (),
                                image,
                                color_state,
                                clip_region,
                                root,
                                &GRAPHENE_RECT_INIT (rounded_viewport->origin.x + x,
                                                     rounded_viewport->origin.y + y,
                                                     tile_width,
                                                     tile_height),
                                &texture);
          sit_gpu_frame_sync (frame);
          sit_gpu_frame_wait (frame);

          g_assert (texture);
          sit_memory_layout_init_sublayout (&sub,
                                            &layout,
                                            &(cairo_rectangle_int_t) {
                                                x,
                                                y,
                                                tile_width,
                                                tile_height
                                            });
          sit_texture_do_download (texture, data, &sub, color_state);

          g_object_unref (texture);
          g_clear_object (&image);

          /* Let's GC like a madman, we draw oversized stuff and don't want to OOM */
          sit_gpu_device_maybe_gc (priv->device);
          sit_gpu_renderer_make_current (self);
        }
    }

  bytes = g_bytes_new_take (data, layout.size);
  texture = sit_memory_texture_new_from_layout (bytes, &layout, color_state, NULL, NULL);
  g_bytes_unref (bytes);
  return texture;
}

static SitTexture *
sit_gpu_renderer_render_texture (SitRenderer           *renderer,
                                 SitRenderNode         *root,
                                 const graphene_rect_t *viewport)
{
  SitGpuRenderer *self = SIT_GPU_RENDERER (renderer);
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuFrame *frame;
  SitGpuImage *image;
  SitTexture *texture;
  graphene_rect_t rounded_viewport;
  SitColorState *color_state;
  cairo_region_t *clip_region;

  sit_gpu_device_maybe_gc (priv->device);

  sit_gpu_renderer_make_current (self);

  rounded_viewport = GRAPHENE_RECT_INIT (viewport->origin.x,
                                         viewport->origin.y,
                                         ceil (viewport->size.width),
                                         ceil (viewport->size.height));
  image = sit_gpu_device_create_download_image (priv->device,
                                                sit_render_node_get_preferred_depth (root),
                                                rounded_viewport.size.width,
                                                rounded_viewport.size.height);

  if (image == NULL)
    return sit_gpu_renderer_fallback_render_texture (self, root, &rounded_viewport);

  if (sit_gpu_image_get_conversion (image) == SIT_GPU_CONVERSION_SRGB)
    color_state = SIT_COLOR_STATE_SRGB_LINEAR;
  else
    color_state = SIT_COLOR_STATE_SRGB;

  frame = sit_gpu_renderer_get_frame (self);

  clip_region = cairo_region_create_rectangle (&(cairo_rectangle_int_t) {
                                                   0, 0,
                                                   sit_gpu_image_get_width (image),
                                                   sit_gpu_image_get_height (image)
                                               });

  texture = NULL;
  sit_gpu_frame_render (frame,
                        g_get_monotonic_time (),
                        image,
                        color_state,
                        clip_region,
                        root,
                        &rounded_viewport,
                        &texture);
  sit_gpu_frame_sync (frame);

  sit_gpu_frame_wait (frame);
  g_object_unref (image);

  sit_gpu_device_queue_gc (priv->device);

  /* check that callback setting texture was actually called, as its technically async */
  g_assert (texture);

  return texture;
}

static void
sit_gpu_renderer_render (SitRenderer          *renderer,
                         SitRenderNode        *root,
                         const cairo_region_t *region)
{
  SitGpuRenderer *self = SIT_GPU_RENDERER (renderer);
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);
  SitGpuFrame *frame;
  SitGpuImage *backbuffer;
  cairo_region_t *render_region;
  graphene_rect_t opaque_tmp;
  const graphene_rect_t *opaque;
  double scale;
  SitMemoryDepth depth;

  if (cairo_region_is_empty (region))
    {
      sit_draw_context_empty_frame (priv->context);
      return;
    }

  sit_gpu_device_maybe_gc (priv->device);

  sit_gpu_renderer_make_current (self);

  depth = sit_render_node_get_preferred_depth (root);
  frame = sit_gpu_renderer_get_frame (self);
  scale = sit_surface_get_scale (sit_draw_context_get_surface (priv->context));

  if (sit_render_node_get_opaque_rect (root, &opaque_tmp))
    opaque = &opaque_tmp;
  else
    opaque = NULL;
  sit_gpu_frame_begin (frame, priv->context, depth, region, opaque);

  backbuffer = SIT_GPU_RENDERER_GET_CLASS (self)->get_backbuffer (self);

  render_region = cairo_region_copy (sit_draw_context_get_render_region (priv->context));

  sit_gpu_frame_render (frame,
                        g_get_monotonic_time (),
                        backbuffer,
                        sit_draw_context_get_color_state (priv->context),
                        render_region,
                        root,
                        &GRAPHENE_RECT_INIT (
                          0, 0,
                          sit_gpu_image_get_width (backbuffer) / scale,
                          sit_gpu_image_get_height (backbuffer) / scale
                        ),
                        NULL);

  sit_gpu_frame_end (frame, priv->context);

  g_object_unref (backbuffer);

  sit_gpu_device_queue_gc (priv->device);
}

static void
sit_gpu_renderer_class_init (SitGpuRendererClass *klass)
{
  SitRendererClass *renderer_class = SIT_RENDERER_CLASS (klass);

  renderer_class->supports_offload = TRUE;

  renderer_class->realize = sit_gpu_renderer_realize;
  renderer_class->unrealize = sit_gpu_renderer_unrealize;
  renderer_class->render = sit_gpu_renderer_render;
  renderer_class->render_texture = sit_gpu_renderer_render_texture;

  sit_render_ensure_resources ();

  klass->optimizations = -1;
  klass->optimizations &= ~sit_parse_debug_var ("SIT_GPU_DISABLE",
      "SIT_GPU_DISABLE can be set to of values which cause SIT to disable\n"
      "certain optimizations in the \'ngl\' and \'vulkan\' renderers.\n",
      sit_gpu_optimization_keys,
      G_N_ELEMENTS (sit_gpu_optimization_keys));
}

static void
sit_gpu_renderer_init (SitGpuRenderer *self)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);

  priv->optimizations = SIT_GPU_RENDERER_GET_CLASS (self)->optimizations;
}

SitDrawContext *
sit_gpu_renderer_get_context (SitGpuRenderer *self)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);

  return priv->context;
}

SitGpuDevice *
sit_gpu_renderer_get_device (SitGpuRenderer *self)
{
  SitGpuRendererPrivate *priv = sit_gpu_renderer_get_instance_private (self);

  return priv->device;
}
