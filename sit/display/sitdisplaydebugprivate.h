/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2020 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <glib.h>

#include "sitdisplaytypes.h"
#include <glib/gstdio.h>

G_BEGIN_DECLS

typedef enum {
  SIT_DISPLAY_DEBUG_MISC            = 1 <<  0,
  SIT_DISPLAY_DEBUG_EVENTS          = 1 <<  1,
  SIT_DISPLAY_DEBUG_DND             = 1 <<  2,
  SIT_DISPLAY_DEBUG_INPUT           = 1 <<  3,
  SIT_DISPLAY_DEBUG_EVENTLOOP       = 1 <<  4,
  SIT_DISPLAY_DEBUG_FRAMES          = 1 <<  5,
  SIT_DISPLAY_DEBUG_SETTINGS        = 1 <<  6,
  SIT_DISPLAY_DEBUG_OPENGL          = 1 <<  7,
  SIT_DISPLAY_DEBUG_VULKAN          = 1 <<  8,
  SIT_DISPLAY_DEBUG_SELECTION       = 1 <<  9,
  SIT_DISPLAY_DEBUG_CLIPBOARD       = 1 << 10,
  SIT_DISPLAY_DEBUG_DMABUF          = 1 << 11,
  SIT_DISPLAY_DEBUG_D3D12           = 1 << 12,
  SIT_DISPLAY_DEBUG_OFFLOAD         = 1 << 13,
  SIT_DISPLAY_DEBUG_LINEAR          = 1 << 14,
  SIT_DISPLAY_DEBUG_HDR             = 1 << 15,
  SIT_DISPLAY_DEBUG_PORTALS         = 1 << 16,
  SIT_DISPLAY_DEBUG_NO_PORTALS      = 1 << 17,
  SIT_DISPLAY_DEBUG_FORCE_OFFLOAD   = 1 << 18,
  SIT_DISPLAY_DEBUG_GL_PREFER_GL    = 1 << 19,
  SIT_DISPLAY_DEBUG_GL_DEBUG        = 1 << 20,
  SIT_DISPLAY_DEBUG_DEFAULT_SETTINGS= 1 << 21,
  SIT_DISPLAY_DEBUG_HIGH_DEPTH      = 1 << 22,
  SIT_DISPLAY_DEBUG_NO_VSYNC        = 1 << 23,
  SIT_DISPLAY_DEBUG_COLOR_MANAGEMENT= 1 << 24,
  SIT_DISPLAY_DEBUG_SESSION_MANAGEMENT= 1 << 25,
} SitDisplayDebugFlags;

typedef enum {
  SIT_FEATURE_OPENGL           = 1 << 0,
  SIT_FEATURE_GL_API           = 1 << 1,
  SIT_FEATURE_GLES_API         = 1 << 2,
  SIT_FEATURE_EGL              = 1 << 3,
  SIT_FEATURE_GLX              = 1 << 4,
  SIT_FEATURE_WGL              = 1 << 5,
  SIT_FEATURE_VULKAN           = 1 << 6,
  SIT_FEATURE_DMABUF           = 1 << 7,
  SIT_FEATURE_D3D11            = 1 << 8,
  SIT_FEATURE_D3D12            = 1 << 9,
  SIT_FEATURE_DCOMP            = 1 << 10,
  SIT_FEATURE_OFFLOAD          = 1 << 11,
  SIT_FEATURE_THREADS          = 1 << 12,
  SIT_FEATURE_ICON_NODES       = 1 << 13,
} SitFeatures;

#define SIT_ALL_FEATURES ((1 << 14) - 1)

extern guint _sit_debug_flags;

SitDisplayDebugFlags    sit_display_get_debug_flags    (SitDisplay       *display);
void             sit_display_set_debug_flags    (SitDisplay       *display,
                                                 SitDisplayDebugFlags     flags);

gboolean         sit_has_feature                (SitFeatures       feature);

static inline void
sit_debug_message (const char *format, ...) G_GNUC_PRINTF(1, 2);
static inline void
sit_debug_message (const char *format, ...)
{
  va_list args;

  va_start (args, format);
#ifdef GLIB_USING_SYSTEM_PRINTF
  vfprintf (stderr, format, args);
#else
  g_vfprintf (stderr, format, args);
#endif
  va_end (args);

  fprintf (stderr, "\n");
}

static inline void
sit_help_message (const char *format, ...) G_GNUC_PRINTF(1, 2);
static inline void
sit_help_message (const char *format, ...)
{
  va_list args;

  va_start (args, format);
#ifdef GLIB_USING_SYSTEM_PRINTF
  vfprintf (stderr, format, args);
#else
  g_vfprintf (stderr, format, args);
#endif
  va_end (args);

  fprintf (stderr, "\n");
}

#define SIT_DISPLAY_DISPLAY_DEBUG_CHECK_FULL(display, types) \
  G_UNLIKELY (sit_display_get_debug_flags (display) & (types))

#define SIT_DISPLAY_NOTE_ENABLED_FOR(display, type) \
  SIT_DISPLAY_DISPLAY_DEBUG_CHECK_FULL ((display), SIT_DISPLAY_DEBUG_##type)

#define SIT_DISPLAY_DISPLAY_DEBUG_FULL(display, types, ...)        \
  G_STMT_START                                             \
  {                                                        \
    if (SIT_DISPLAY_DISPLAY_DEBUG_CHECK_FULL ((display), (types))) \
      sit_debug_message (__VA_ARGS__);                     \
  }                                                        \
  G_STMT_END

#define SIT_DISPLAY_NOTE_FOR(display, type, ...) \
  SIT_DISPLAY_DISPLAY_DEBUG_FULL ((display), SIT_DISPLAY_DEBUG_##type, __VA_ARGS__)

#define SIT_DISPLAY_NOTE_ENABLED(type) SIT_DISPLAY_NOTE_ENABLED_FOR (NULL,type)
#define SIT_DISPLAY_DEBUG_CHECK_FULL(types) SIT_DISPLAY_NOTE_ENABLED_FOR (NULL, (types))
#define SIT_DISPLAY_NOTE(type,...) SIT_DISPLAY_NOTE_FOR (NULL,type,__VA_ARGS__)
#define SIT_DISPLAY_DEBUG_FULL(types, ...) \
  SIT_DISPLAY_DISPLAY_DEBUG_FULL (NULL, (types), __VA_ARGS__)

typedef struct
{
  const char *key;
  guint value;
  const char *help;
} SitDebugKey;

guint sit_parse_debug_var (const char        *variable,
                           const char        *docs,
                           const SitDebugKey *keys,
                           guint              nkeys);

G_END_DECLS
