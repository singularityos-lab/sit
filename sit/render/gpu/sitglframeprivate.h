#pragma once

#include "sitgpuframeprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_GL_FRAME (sit_gl_frame_get_type ())

G_DECLARE_FINAL_TYPE (SitGLFrame, sit_gl_frame, SIT, GL_FRAME, SitGpuFrame)

void                    sit_gl_frame_use_program                        (SitGLFrame             *self,
                                                                         const SitGpuShaderOpClass *op_class,
                                                                         SitGpuShaderFlags       flags,
                                                                         SitGpuColorStates       color_states,
                                                                         guint32                 variation);

G_END_DECLS
