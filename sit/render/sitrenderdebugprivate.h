#pragma once

#include <glib.h>
#include "sit/display/sitdisplaydebugprivate.h"

G_BEGIN_DECLS

typedef enum {
  SIT_RENDER_DEBUG_RENDERER              = 1 <<  0,
  SIT_RENDER_DEBUG_SHADERS               = 1 <<  1,
  SIT_RENDER_DEBUG_FALLBACK              = 1 <<  2,
  SIT_RENDER_DEBUG_CACHE                 = 1 <<  3,
  SIT_RENDER_DEBUG_VERBOSE               = 1 <<  4,
  SIT_RENDER_DEBUG_DIFF                  = 1 <<  5,
  SIT_RENDER_DEBUG_OPACITY               = 1 <<  6,
  /* flags below may affect behavior */
  SIT_RENDER_DEBUG_GEOMETRY              = 1 <<  7,
  SIT_RENDER_DEBUG_FULL_REDRAW           = 1 <<  8,
  SIT_RENDER_DEBUG_STAGING               = 1 <<  9,
  SIT_RENDER_DEBUG_CAIRO                 = 1 << 10,
  SIT_RENDER_DEBUG_PROFILE               = 1 << 11,
  SIT_RENDER_DEBUG_SNAPSHOT              = 1 << 12,
  SIT_RENDER_DEBUG_ICONTHEME             = 1 << 13,
  SIT_RENDER_DEBUG_ICONFALLBACK          = 1 << 14,
} SitRenderDebugFlags;

#define SIT_RENDER_DEBUG_ANY ((1 << 15) - 1)

SitRenderDebugFlags sit_render_get_debug_flags (void);
void          sit_render_set_debug_flags (SitRenderDebugFlags flags);

gboolean sit_check_debug_flags (SitRenderDebugFlags flags);

#define SIT_RENDER_NOTE_ENABLED(type)           G_UNLIKELY (sit_check_debug_flags (SIT_RENDER_DEBUG_ ## type))
#define SIT_RENDERER_DEBUG_CHECK(renderer,type) \
  G_UNLIKELY ((sit_renderer_get_debug_flags (renderer) & SIT_RENDER_DEBUG_ ## type) != 0)

#define SIT_RENDERER_DEBUG(renderer,type,...)                               \
    G_STMT_START {                                                          \
    if (SIT_RENDERER_DEBUG_CHECK (renderer,type))                           \
      sit_debug_message (__VA_ARGS__);                                      \
    } G_STMT_END

#define SIT_RENDER_NOTE(type,...)                                                 \
    G_STMT_START {                                                          \
    if (SIT_RENDER_NOTE_ENABLED (type))                                             \
      sit_debug_message (__VA_ARGS__);                                      \
    } G_STMT_END

G_END_DECLS

