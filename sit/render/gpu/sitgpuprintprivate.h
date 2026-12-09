#pragma once

#include "sitgputypesprivate.h"

#include "sitroundedrect.h"

#include <cairo.h>
#include <graphene.h>

void                    sit_gpu_print_indent                            (GString                        *string,
                                                                         guint                           indent);
void                    sit_gpu_print_op                                (GString                        *string,
                                                                         guint                           indent,
                                                                         const char                     *op_name);

void                    sit_gpu_print_newline                           (GString                        *string);

void                    sit_gpu_print_string                            (GString                        *string,
                                                                         const char                     *s);
void                    sit_gpu_print_shader_flags                      (GString                        *string,
                                                                         SitGpuShaderFlags               flags,
                                                                         gboolean                        first);
void                    sit_gpu_print_color_states                      (GString                        *string,
                                                                         SitGpuColorStates               color_states);
void                    sit_gpu_print_enum                              (GString                        *string,
                                                                         GType                           type,
                                                                         int                             value);
void                    sit_gpu_print_rect                              (GString                        *string,
                                                                         const float                     rect[4]);
void                    sit_gpu_print_int_rect                          (GString                        *string,
                                                                         const cairo_rectangle_int_t    *rect);
void                    sit_gpu_print_rounded_rect                      (GString                        *string,
                                                                         const float                     rect[12]);
void                    sit_gpu_print_rgba                              (GString                        *string,
                                                                         const float                     rgba[4]);
void                    sit_gpu_print_image                             (GString                        *string,
                                                                         SitGpuImage                    *image);
