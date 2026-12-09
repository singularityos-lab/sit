#pragma once

#include "sitgputypesprivate.h"

#include "sit/display/sitcolorprivate.h"
#include "sit/display/sitcolorstateprivate.h"

#define COLOR_SPACE_OUTPUT_PREMULTIPLIED (1u << 2)
#define COLOR_SPACE_ALT_PREMULTIPLIED    (1u << 3)
#define COLOR_SPACE_OUTPUT_SHIFT 8u
#define COLOR_SPACE_ALT_SHIFT 16u
#define COLOR_SPACE_COLOR_STATE_MASK 0xFFu

static inline SitGpuColorStates
sit_gpu_color_states_create_equal (gboolean output_is_premultiplied,
                                   gboolean alt_is_premultiplied)
{
  /* We use ID 0 here for the colorspaces - if that ever becomes an issue
   * that it maps to SRGB, we need to invent something */
  return (output_is_premultiplied ? COLOR_SPACE_OUTPUT_PREMULTIPLIED : 0) |
         (alt_is_premultiplied ? COLOR_SPACE_ALT_PREMULTIPLIED : 0);
}

static inline SitGpuColorStates
sit_gpu_color_states_create (SitColorState *output_color_state,
                             gboolean       output_is_premultiplied,
                             SitColorState *alt_color_state,
                             gboolean       alt_is_premultiplied)
{
  g_assert (SIT_IS_DEFAULT_COLOR_STATE (output_color_state));
  g_assert (SIT_IS_DEFAULT_COLOR_STATE (alt_color_state));

  if (sit_color_state_equal (output_color_state, alt_color_state))
    return sit_gpu_color_states_create_equal (output_is_premultiplied, alt_is_premultiplied);

  return (SIT_DEFAULT_COLOR_STATE_ID (output_color_state) << COLOR_SPACE_OUTPUT_SHIFT) |
         (output_is_premultiplied ? COLOR_SPACE_OUTPUT_PREMULTIPLIED : 0) |
         (SIT_DEFAULT_COLOR_STATE_ID (alt_color_state) << COLOR_SPACE_ALT_SHIFT) |
         (alt_is_premultiplied ? COLOR_SPACE_ALT_PREMULTIPLIED : 0);
}

static inline SitColorState *
sit_gpu_color_states_get_output (SitGpuColorStates self)
{
  return ((SitColorState *) &sit_default_color_states[(self >> COLOR_SPACE_OUTPUT_SHIFT) & COLOR_SPACE_COLOR_STATE_MASK]);
}

static inline gboolean
sit_gpu_color_states_is_output_premultiplied (SitGpuColorStates self)
{
  return !!(self & COLOR_SPACE_OUTPUT_PREMULTIPLIED);
}

static inline SitColorState *
sit_gpu_color_states_get_alt (SitGpuColorStates self)
{
  return ((SitColorState *) &sit_default_color_states[(self >> COLOR_SPACE_ALT_SHIFT) & COLOR_SPACE_COLOR_STATE_MASK]);
}

static inline gboolean
sit_gpu_color_states_is_alt_premultiplied (SitGpuColorStates self)
{
  return !!(self & COLOR_SPACE_ALT_PREMULTIPLIED);
}

/* Note: this function should only return a colorstate other than
 * color->color_state *only* if the shaders can't handle the conversion
 * from color->color_state to ccs.
 */
static inline SitColorState *
sit_gpu_color_states_find (SitColorState  *ccs,
                           const SitColor *color)
{
  if (SIT_IS_DEFAULT_COLOR_STATE (color->color_state))
    return color->color_state;
  else
    return ccs;
}
