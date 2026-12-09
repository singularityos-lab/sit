#pragma once

#include "sitdisplaydisplayprivate.h"
#if defined(HAVE_DMABUF) && defined (HAVE_EGL)

#include "sitdmabufprivate.h"

#include <epoxy/egl.h>

guint                       sit_dmabuf_egl_import_dmabuf        (SitGLContext                   *context,
                                                                 int                             width,
                                                                 int                             height,
                                                                 const SitDmabuf                *dmabuf,
                                                                 EGLint                          color_space_hint,
                                                                 EGLint                          range_hint,
                                                                 gboolean                       *external);
gsize                       sit_dmabuf_egl_import_dmabuf_multiplane
                                                                (SitGLContext                   *context,
                                                                 int                             width,
                                                                 int                             height,
                                                                 const SitDmabuf                *dmabuf,
                                                                 guint                           out_tex_id[3]);

#endif  /* HAVE_DMABUF && HAVE_EGL */

void                        sit_dmabuf_egl_init                 (SitDisplay                     *display);
