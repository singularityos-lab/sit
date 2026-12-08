/* SIT - The GIMP Drawing Kit
 *
 * sitglcontextprivate.h: GL context abstraction
 *
 * Copyright © 2014  Emmanuele Bassi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <sitdisplayenums.h>

G_BEGIN_DECLS

/* Version requirements for EGL contexts.
 *
 * If you add support for EGL to your backend, please require this.
 */
#define SIT_EGL_MIN_VERSION_MAJOR (1)
#define SIT_EGL_MIN_VERSION_MINOR (4)

/* Minimum OpenGL versions supported by SIT.
 * Backends should make sure to never create a context of a previous version.
 */
#define SIT_GL_MIN_GL_VERSION SIT_GL_VERSION_INIT (3, 3)
#define SIT_GL_MIN_GLES_VERSION SIT_GL_VERSION_INIT (3, 0)

typedef struct _SitGLVersion SitGLVersion;

struct _SitGLVersion
{
  int major;
  int minor;
};

#define SIT_GL_VERSION_INIT(maj,min) { maj, min }

static const SitGLVersion supported_gl_versions[] = {
  SIT_GL_VERSION_INIT (4, 6),
  SIT_GL_VERSION_INIT (4, 5),
  SIT_GL_VERSION_INIT (4, 4),
  SIT_GL_VERSION_INIT (4, 3),
  SIT_GL_VERSION_INIT (4, 2),
  SIT_GL_VERSION_INIT (4, 1),
  SIT_GL_VERSION_INIT (4, 0),
  SIT_GL_VERSION_INIT (3, 3),

  SIT_GL_VERSION_INIT (0, 0)
};

static const SitGLVersion supported_gles_versions[] = {
  SIT_GL_VERSION_INIT (3, 2),
  SIT_GL_VERSION_INIT (3, 1),
  SIT_GL_VERSION_INIT (3, 0),

  SIT_GL_VERSION_INIT (0, 0)
};

#undef SIT_GL_VERSION_INIT
#define SIT_GL_VERSION_INIT(maj,min) (SitGLVersion) { maj, min }
#define SIT_GL_VERSION_STRING(str) SIT_GL_VERSION_INIT(str[0] - '0', str[2] - '0')

static inline const SitGLVersion *
sit_gl_versions_get_for_api (SitGLAPI api)
{
  switch (api)
    {
      case SIT_GL_API_GL:
        return supported_gl_versions;
      case SIT_GL_API_GLES:
        return supported_gles_versions;
      default:
        g_assert_not_reached ();
        return NULL;
    }
}

static inline int
sit_gl_version_get_major (const SitGLVersion *self)
{
  return self->major;
}

static inline int
sit_gl_version_get_minor (const SitGLVersion *self)
{
  return self->minor;
}

static inline int
sit_gl_version_compare (const SitGLVersion *a,
                        const SitGLVersion *b)
{
  if (a->major > b->major)
    return 1;
  if (a->major < b->major)
    return -1;

  if (a->minor > b->minor)
    return 1;
  if (a->minor < b->minor)
    return -1;

  return 0;
}

static inline gboolean
sit_gl_version_greater_equal (const SitGLVersion *a,
                              const SitGLVersion *b)
{
  return sit_gl_version_compare (a, b) >= 0;
}

/* in sitglcontext.c */
void            sit_gl_version_init_epoxy                       (SitGLVersion           *version);

G_END_DECLS

