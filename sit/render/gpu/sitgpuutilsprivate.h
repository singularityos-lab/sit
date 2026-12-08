#pragma once

#include "sitgputypesprivate.h"
#include "sitrendernodeprivate.h"

SitGpuConversion        sit_gpu_color_state_get_conversion              (SitColorState                  *color_state);
SitColorState *         sit_gpu_color_state_apply_conversion            (SitColorState                  *color_state,
                                                                         SitGpuConversion                conversion);

void                    sit_gpu_color_stops_to_shader                   (const SitGradientStop          *stops,
                                                                         gsize                           n_stops,
                                                                         SitColorState                  *color_state,
                                                                         SitHueInterpolation             interp,
                                                                         SitColor                        colors[7],
                                                                         graphene_vec4_t                 offsets[2],
                                                                         graphene_vec4_t                 hints[2]);

static inline guint
sit_gpu_mipmap_levels (gsize width,
                       gsize height)
{
  return g_bit_nth_msf (MAX (width, height), -1) + 1;
}
