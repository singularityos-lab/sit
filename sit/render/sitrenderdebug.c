#include "config.h"

#include "sitrenderdebugprivate.h"
#include "sit/display/sitdisplayprivate.h"

static const SitDebugKey sit_render_debug_keys[] = {
  { "renderer", SIT_RENDER_DEBUG_RENDERER, "General renderer information" },
  { "shaders", SIT_RENDER_DEBUG_SHADERS, "Information about shaders" },
  { "fallback", SIT_RENDER_DEBUG_FALLBACK, "Information about fallback usage in renderers" },
  { "cache", SIT_RENDER_DEBUG_CACHE, "Information about caching" },
  { "verbose", SIT_RENDER_DEBUG_VERBOSE, "Print verbose output while rendering" },
  { "diff", SIT_RENDER_DEBUG_DIFF, "Print the result of diff computations" },
  { "opacity", SIT_RENDER_DEBUG_OPACITY, "Print the result of every opacity computation" },
  { "geometry", SIT_RENDER_DEBUG_GEOMETRY, "Show borders (when using cairo)" },
  { "full-redraw", SIT_RENDER_DEBUG_FULL_REDRAW, "Force full redraws" },
  { "staging", SIT_RENDER_DEBUG_STAGING, "Use a staging image for texture upload (Vulkan only)" },
  { "cairo", SIT_RENDER_DEBUG_CAIRO, "Overlay error pattern over Cairo drawing (finds fallbacks)" },
  { "profile", SIT_RENDER_DEBUG_PROFILE, "Enable profiling (Vulkan only)" },
  { "snapshot", SIT_RENDER_DEBUG_SNAPSHOT, "Generate debug render nodes" },
  { "icontheme", SIT_RENDER_DEBUG_ICONTHEME, "Information about icon loading" },
  { "iconfallback", SIT_RENDER_DEBUG_ICONFALLBACK, "Information about icon fallback" },
};

static guint sit_debug_flags;

static void
init_debug_flags (void)
{
  static gsize sit_debug_flags__set;

  if (g_once_init_enter (&sit_debug_flags__set))
    {
      sit_debug_flags = sit_parse_debug_var ("SIT_RENDER_DEBUG",
          "SIT_RENDER_DEBUG can be set to values that make SIT print out different\n"
          "types of debugging information or change the behavior of SIT for\n"
          "debugging purposes.\n",
          sit_render_debug_keys,
          G_N_ELEMENTS (sit_render_debug_keys));

      g_once_init_leave (&sit_debug_flags__set, TRUE);
    }
}

gboolean
sit_check_debug_flags (SitRenderDebugFlags flags)
{
  init_debug_flags ();
  return (sit_debug_flags & flags) != 0;
}

SitRenderDebugFlags
sit_render_get_debug_flags (void)
{
  init_debug_flags ();
  return sit_debug_flags;
}

void
sit_render_set_debug_flags (SitRenderDebugFlags flags)
{
  init_debug_flags ();
  sit_debug_flags = flags;
}
