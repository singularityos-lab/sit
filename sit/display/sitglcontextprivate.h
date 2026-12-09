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

#include "sitglcontext.h"
#include "sitdrawcontextprivate.h"
#include "sitglversionprivate.h"
#include "sitdmabufprivate.h"
#include "sitdisplaydebugprivate.h"

G_BEGIN_DECLS

typedef enum {
  SIT_GL_FEATURE_DEBUG                      = 1 << 0,
  SIT_GL_FEATURE_BASE_INSTANCE              = 1 << 1,
  SIT_GL_FEATURE_BUFFER_STORAGE             = 1 << 2,
  SIT_GL_FEATURE_EXTERNAL_OBJECTS           = 1 << 3,
  SIT_GL_FEATURE_EXTERNAL_OBJECTS_WIN32     = 1 << 4,
  SIT_GL_FEATURE_BLEND_FUNC_EXTENDED        = 1 << 5,
} SitGLFeatures;

#define SIT_GL_N_FEATURES 3

extern const SitDebugKey sit_gl_feature_keys[];

typedef enum {
  SIT_GL_NONE = 0,
  SIT_GL_EGL,
  SIT_GL_GLX,
  SIT_GL_WGL,
  SIT_GL_CGL
} SitGLBackend;

typedef enum {
  /* The format is supported for glTexImage2D() */
  SIT_GL_FORMAT_USABLE = 1 << 0,
  /* The format can be rendered to.
   * GL/GLES spec term: "color-renderable" */
  SIT_GL_FORMAT_RENDERABLE = 1 << 1,
  /* GL_LINEAR/GL_MIPMAP_LINEAR can be used for textures in this format.
   * GLES spec term: "texture-filterable" */
  SIT_GL_FORMAT_FILTERABLE = 1 << 2
} SitGLMemoryFlags;

/* The maximum amount of buffers we track update regions for.
 * Note that this is equal to the max buffer age value we
 * can provide a damage region for */
#define SIT_GL_MAX_TRACKED_BUFFERS 4

#define SIT_GL_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GL_CONTEXT, SitGLContextClass))
#define SIT_IS_GL_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GL_CONTEXT))
#define SIT_GL_CONTEXT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GL_CONTEXT, SitGLContextClass))

typedef struct _SitGLContextClass       SitGLContextClass;

struct _SitGLContext
{
  SitDrawContext parent_instance;

  /* We store the old drawn areas to support buffer-age optimizations */
  cairo_region_t *old_updated_area[SIT_GL_MAX_TRACKED_BUFFERS];
};

struct _SitGLContextClass
{
  SitDrawContextClass parent_class;

  SitGLBackend        backend_type;

  SitGLAPI              (* realize)                             (SitGLContext          *context,
                                                                 GError               **error);

  gboolean              (* make_current)                        (SitGLContext          *context,
                                                                 gboolean               surfaceless);
  gboolean              (* clear_current)                       (SitGLContext          *context);
  gboolean              (* is_current)                          (SitGLContext          *context);
  cairo_region_t *      (* get_damage)                          (SitGLContext          *context);

  gboolean              (* is_shared)                           (SitGLContext          *self,
                                                                 SitGLContext          *other);

  guint                 (* get_default_framebuffer)             (SitGLContext          *self);
};

typedef struct {
  guint program;
  guint position_location;
  guint uv_location;
  guint map_location;
  guint flip_location;
} SitGLContextProgram;

typedef struct {
  guint tmp_framebuffer;
  guint tmp_vertex_buffer;

  SitGLContextProgram texture_2d_quad_program;
  SitGLContextProgram texture_rect_quad_program;

  SitGLContextProgram *current_program;

  guint is_legacy : 1;
  guint use_es : 1;
} SitGLContextPaintData;

gboolean                sit_gl_backend_can_be_used              (SitGLBackend     backend_type,
                                                                 GError         **error);
void                    sit_gl_backend_use                      (SitGLBackend     backend_type);

SitGLContext *          sit_gl_context_clear_current_if_surface (SitSurface             *surface) G_GNUC_WARN_UNUSED_RESULT;

SitGLContext *          sit_gl_context_new                      (SitDisplay             *display,
                                                                 SitSurface             *surface,
                                                                 gboolean                surface_attached);

gboolean                sit_gl_context_is_api_allowed           (SitGLContext           *self,
                                                                 SitGLAPI                api,
                                                                 GError                **error);
void                    sit_gl_context_set_version              (SitGLContext           *context,
                                                                 const SitGLVersion     *version);
void                    sit_gl_context_set_is_legacy            (SitGLContext           *context,
                                                                 gboolean                is_legacy);
gboolean                sit_gl_context_check_gl_version         (SitGLContext           *self,
                                                                 const SitGLVersion     *gl_version,
                                                                 const SitGLVersion     *gles_version);

static inline gboolean
sit_gl_context_check_version (SitGLContext *self,
                              const char   *gl_version,
                              const char   *gles_version)
{
  return sit_gl_context_check_gl_version (self,
                                          gl_version ? &SIT_GL_VERSION_STRING (gl_version) : NULL,
                                          gles_version ? &SIT_GL_VERSION_STRING (gles_version) : NULL);
}

void                    sit_gl_context_get_matching_version     (SitGLContext           *context,
                                                                 SitGLAPI                api,
                                                                 gboolean                legacy,
                                                                 SitGLVersion           *out_version);

#ifdef HAVE_EGL
void                    sit_gl_context_set_egl_native_window    (SitGLContext           *self,
                                                                 gpointer                native_window);
#endif

void                    sit_gl_context_push_debug_group         (SitGLContext    *context,
                                                                 const char      *message);
void                    sit_gl_context_push_debug_group_printf  (SitGLContext    *context,
                                                                 const char      *format,
                                                                 ...)  G_GNUC_PRINTF (2, 3);
void                    sit_gl_context_pop_debug_group          (SitGLContext    *context);
void                    sit_gl_context_label_object             (SitGLContext    *context,
                                                                 guint            identifier,
                                                                 guint            name,
                                                                 const char      *label);
void                    sit_gl_context_label_object_printf      (SitGLContext    *context,
                                                                 guint            identifier,
                                                                 guint            name,
                                                                 const char      *format,
                                                                ...)  G_GNUC_PRINTF (4, 5);

const char *            sit_gl_context_get_glsl_version_string  (SitGLContext    *self);

SitGLMemoryFlags        sit_gl_context_get_format_flags         (SitGLContext    *self,
                                                                 SitMemoryFormat  format) G_GNUC_PURE;
gboolean                sit_gl_context_has_feature              (SitGLContext    *self,
                                                                 SitGLFeatures    feature) G_GNUC_PURE;

gboolean                sit_gl_context_use_es_bgra              (SitGLContext    *context);

gboolean                sit_gl_context_has_vertex_arrays        (SitGLContext    *self) G_GNUC_PURE;

void                    sit_gl_context_download                 (SitGLContext    *self,
                                                                 GLuint           tex_id,
                                                                 SitMemoryFormat  tex_format,
                                                                 SitColorState   *tex_color_state,
                                                                 guchar          *dest_data,
                                                                 const SitMemoryLayout *dest_layout,
                                                                 SitColorState   *dest_color_state);

gboolean                sit_gl_context_export_dmabuf            (SitGLContext    *self,
                                                                 unsigned int     texture_id,
                                                                 SitDmabuf       *dmabuf);

G_END_DECLS
