#include "config.h"

#include "sitglrenderer.h"

#include "sitgpuimageprivate.h"
#include "sitgpurendererprivate.h"
#include "sitgldeviceprivate.h"
#include "sitglframeprivate.h"
#include "sitglimageprivate.h"

#include "sit/display/sitdisplaydisplayprivate.h"
#include "sit/display/sitdmabufeglprivate.h"
#include "sit/display/sitglcontextprivate.h"

#include <glib/gi18n-lib.h>

/**
 * SitGLRenderer:
 *
 * Renders a SIT rendernode tree with OpenGL.
 *
 * See [class@Sit.Renderer].
 *
 * Since: 4.2
 */
struct _SitGLRenderer
{
  SitGpuRenderer parent_instance;
};

struct _SitGLRendererClass
{
  SitGpuRendererClass parent_class;
};

G_DEFINE_TYPE (SitGLRenderer, sit_gl_renderer, SIT_TYPE_GPU_RENDERER)

static SitDrawContext *
sit_gl_renderer_create_context (SitGpuRenderer       *renderer,
                                SitDisplay           *display,
                                SitSurface           *surface,
                                SitGpuOptimizations  *supported,
                                GError              **error)
{
  SitGLContext *context;

  if (!sit_display_prepare_gl (display, error))
    return NULL;

  context = sit_gl_context_new (display, surface, surface != NULL);

  if (!sit_gl_context_realize (context, error))
    {
      g_object_unref (context);
      return NULL;
    }

  sit_gl_context_make_current (context);

  if (!sit_gl_context_check_version (context, "3.3", "0.0"))
    {
      g_set_error_literal (error, SIT_GL_ERROR,
                           SIT_GL_ERROR_NOT_AVAILABLE,
                           _("OpenGL 3.3 required"));
      g_object_unref (context);
      return NULL;
    }

  *supported = ~SIT_GPU_OPTIMIZE_PROFILE;
  if (!sit_gl_context_has_feature (context, SIT_GL_FEATURE_BLEND_FUNC_EXTENDED))
    *supported &= ~SIT_GPU_OPTIMIZE_DUAL_BLEND;

  return SIT_DRAW_CONTEXT (context);
}

static void
sit_gl_renderer_make_current (SitGpuRenderer *renderer)
{
  sit_gl_context_make_current (SIT_GL_CONTEXT (sit_gpu_renderer_get_context (renderer)));
}

static gpointer
sit_gl_renderer_save_current (SitGpuRenderer *renderer)
{
  SitGLContext *current;

  current = sit_gl_context_get_current ();
  if (current)
    g_object_ref (current);

  return current;
}

static void
sit_gl_renderer_restore_current (SitGpuRenderer *renderer,
                                 gpointer        current)
{
  if (current)
    {
      sit_gl_context_make_current (current);
      g_object_unref (current);
    }
  else
    sit_gl_context_clear_current ();
}

static SitGpuImage *
sit_gl_renderer_get_backbuffer (SitGpuRenderer *renderer)
{
  SitDrawContext *context;
  SitSurface *surface;
  guint width, height;

  context = sit_gpu_renderer_get_context (renderer);
  surface = sit_draw_context_get_surface (context);
  sit_draw_context_get_buffer_size (context, &width, &height);

  return sit_gl_image_new_backbuffer (SIT_GL_DEVICE (sit_gpu_renderer_get_device (renderer)),
                                      SIT_GL_CONTEXT (context),
                                      SIT_MEMORY_DEFAULT /* FIXME */,
                                      sit_surface_get_gl_is_srgb (surface),
                                      width,
                                      height);
}

static void
sit_gl_renderer_unrealize (SitRenderer *renderer)
{
  sit_gl_context_clear_current ();

  SIT_RENDERER_CLASS (sit_gl_renderer_parent_class)->unrealize (renderer);
}

static void
sit_gl_renderer_class_init (SitGLRendererClass *klass)
{
  SitGpuRendererClass *gpu_renderer_class = SIT_GPU_RENDERER_CLASS (klass);
  SitRendererClass *renderer_class = SIT_RENDERER_CLASS (klass);

  gpu_renderer_class->frame_type = SIT_TYPE_GL_FRAME;
  gpu_renderer_class->profile_frame_type = SIT_TYPE_GL_FRAME; /* unused */

  gpu_renderer_class->get_device = sit_gl_device_get_for_display;
  gpu_renderer_class->create_context = sit_gl_renderer_create_context;
  gpu_renderer_class->make_current = sit_gl_renderer_make_current;
  gpu_renderer_class->save_current = sit_gl_renderer_save_current;
  gpu_renderer_class->restore_current = sit_gl_renderer_restore_current;
  gpu_renderer_class->get_backbuffer = sit_gl_renderer_get_backbuffer;

  renderer_class->unrealize = sit_gl_renderer_unrealize;
}

static void
sit_gl_renderer_init (SitGLRenderer *self)
{
}

/**
 * sit_gl_renderer_new:
 *
 * Creates an instance of the GL renderer.
 *
 * Returns: (transfer full): a GL renderer
 */
SitRenderer *
sit_gl_renderer_new (void)
{
  return g_object_new (SIT_TYPE_GL_RENDERER, NULL);
}

/**
 * SitNglRenderer:
 *
 * A GL based renderer.
 *
 * See [class@Sit.Renderer].
 */
typedef struct {
  SitRenderer parent_instance;
} SitNglRenderer;

typedef struct {
  SitRendererClass parent_class;
} SitNglRendererClass;

G_DEFINE_TYPE (SitNglRenderer, sit_ngl_renderer, SIT_TYPE_RENDERER)

static void
sit_ngl_renderer_init (SitNglRenderer *renderer)
{
}

static gboolean
sit_ngl_renderer_realize (SitRenderer  *renderer,
                          SitDisplay   *display,
                          SitSurface   *surface,
                          gboolean      attach,
                          GError      **error)
{
  g_set_error_literal (error,
                       G_IO_ERROR, G_IO_ERROR_FAILED,
                       "Please use the GL renderer instead");
  return FALSE;
}

static void
sit_ngl_renderer_class_init (SitNglRendererClass *class)
{
  SIT_RENDERER_CLASS (class)->realize = sit_ngl_renderer_realize;
}

/**
 * sit_ngl_renderer_new:
 *
 * Same as sit_gl_renderer_new().
 *
 * Returns: (transfer full): a GL renderer
 *
 * Deprecated: 4.18: Use sit_gl_renderer_new()
 */
SitRenderer *
sit_ngl_renderer_new (void)
{
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  return g_object_new (sit_ngl_renderer_get_type (), NULL);
G_GNUC_END_IGNORE_DEPRECATIONS
}
