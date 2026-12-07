/* GTK - The GIMP Toolkit
 *
 * sitglarea.h: A GL drawing area
 *
 * Copyright © 2014  Emmanuele Bassi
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_GL_AREA                (sit_gl_area_get_type ())
#define SIT_GL_AREA(obj)                (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GL_AREA, SitGLArea))
#define SIT_IS_GL_AREA(obj)             (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GL_AREA))
#define SIT_GL_AREA_CLASS(klass)        (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GL_AREA, SitGLAreaClass))
#define SIT_IS_GL_AREA_CLASS(klass)     (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GL_AREA))
#define SIT_GL_AREA_GET_CLASS(obj)      (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GL_AREA, SitGLAreaClass))

typedef struct _SitGLArea               SitGLArea;
typedef struct _SitGLAreaClass          SitGLAreaClass;

struct _SitGLArea
{
  /*< private >*/
  SitWidget parent_instance;
};

/**
 * SitGLAreaClass:
 * @render: class closure for the `SitGLArea::render` signal
 * @resize: class closeure for the `SitGLArea::resize` signal
 * @create_context: class closure for the `SitGLArea::create-context` signal
 *
 * The `SitGLAreaClass` structure contains only private data.
 */
struct _SitGLAreaClass
{
  /*< private >*/
  SitWidgetClass parent_class;

  /*< public >*/
  gboolean       (* render)         (SitGLArea        *area,
                                     GdkGLContext     *context);
  void           (* resize)         (SitGLArea        *area,
                                     int               width,
                                     int               height);
  GdkGLContext * (* create_context) (SitGLArea        *area);

  /*< private >*/
  gpointer _padding[8];
};

GDK_AVAILABLE_IN_ALL
GType sit_gl_area_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_gl_area_new                         (void);

GDK_AVAILABLE_IN_4_12
void            sit_gl_area_set_allowed_apis            (SitGLArea    *area,
                                                         GdkGLAPI      apis);
GDK_AVAILABLE_IN_4_12
GdkGLAPI        sit_gl_area_get_allowed_apis            (SitGLArea    *area);
GDK_AVAILABLE_IN_4_12
GdkGLAPI        sit_gl_area_get_api                     (SitGLArea    *area);

GDK_DEPRECATED_IN_4_12_FOR(sit_gl_area_set_allowed_apis)
void            sit_gl_area_set_use_es                  (SitGLArea    *area,
                                                         gboolean      use_es);
GDK_DEPRECATED_IN_4_12_FOR(sit_gl_area_get_api)
gboolean        sit_gl_area_get_use_es                  (SitGLArea    *area);

GDK_AVAILABLE_IN_ALL
void            sit_gl_area_set_required_version        (SitGLArea    *area,
                                                         int           major,
                                                         int           minor);
GDK_AVAILABLE_IN_ALL
void            sit_gl_area_get_required_version        (SitGLArea    *area,
                                                         int          *major,
                                                         int          *minor);
GDK_AVAILABLE_IN_ALL
gboolean        sit_gl_area_get_has_depth_buffer        (SitGLArea    *area);
GDK_AVAILABLE_IN_ALL
void            sit_gl_area_set_has_depth_buffer        (SitGLArea    *area,
                                                         gboolean      has_depth_buffer);
GDK_AVAILABLE_IN_ALL
gboolean        sit_gl_area_get_has_stencil_buffer      (SitGLArea    *area);
GDK_AVAILABLE_IN_ALL
void            sit_gl_area_set_has_stencil_buffer      (SitGLArea    *area,
                                                         gboolean      has_stencil_buffer);
GDK_AVAILABLE_IN_ALL
gboolean        sit_gl_area_get_auto_render             (SitGLArea    *area);
GDK_AVAILABLE_IN_ALL
void            sit_gl_area_set_auto_render             (SitGLArea    *area,
                                                         gboolean      auto_render);
GDK_AVAILABLE_IN_ALL
void           sit_gl_area_queue_render                 (SitGLArea    *area);


GDK_AVAILABLE_IN_ALL
GdkGLContext *  sit_gl_area_get_context                 (SitGLArea    *area);

GDK_AVAILABLE_IN_ALL
void            sit_gl_area_make_current                (SitGLArea    *area);
GDK_AVAILABLE_IN_ALL
void            sit_gl_area_attach_buffers              (SitGLArea    *area);

GDK_AVAILABLE_IN_ALL
void            sit_gl_area_set_error                   (SitGLArea    *area,
                                                         const GError *error);
GDK_AVAILABLE_IN_ALL
GError *        sit_gl_area_get_error                   (SitGLArea    *area);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGLArea, g_object_unref)

G_END_DECLS

