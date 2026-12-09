#include "config.h"

#include "sitgpuutilsprivate.h"

#include "sit/display/sitcolorstateprivate.h"

SitGpuConversion
sit_gpu_color_state_get_conversion (SitColorState *color_state)
{
  const SitCicp *cicp;

  if (sit_color_state_get_no_srgb_tf (color_state))
    return SIT_GPU_CONVERSION_SRGB;

  cicp = sit_color_state_get_cicp (color_state);
  if (cicp != NULL)
    {
      switch (cicp->matrix_coefficients)
        {
        case 1:
          return cicp->range == SIT_CICP_RANGE_NARROW ? SIT_GPU_CONVERSION_BT709_NARROW
                                                      : SIT_GPU_CONVERSION_BT709;
        case 5:
        case 6:
          return cicp->range == SIT_CICP_RANGE_NARROW ? SIT_GPU_CONVERSION_BT601_NARROW
                                                      : SIT_GPU_CONVERSION_BT601;
        case 9:
          return cicp->range == SIT_CICP_RANGE_NARROW ? SIT_GPU_CONVERSION_BT2020_NARROW
                                                      : SIT_GPU_CONVERSION_BT2020;
        default:
          break;
        }
    }

  return SIT_GPU_CONVERSION_NONE;
}

static gboolean
sit_gpu_cicp_apply_conversion (const SitCicp    *cicp,
                               SitGpuConversion  conversion,
                               SitCicp          *result)
{
  switch (conversion)
    {
    case SIT_GPU_CONVERSION_NONE:
    case SIT_GPU_CONVERSION_SRGB:
      return FALSE;

    case SIT_GPU_CONVERSION_BT601:
      if ((cicp->matrix_coefficients != 5 &&
           cicp->matrix_coefficients != 6) ||
          cicp->range != SIT_CICP_RANGE_FULL)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      return TRUE;

    case SIT_GPU_CONVERSION_BT601_NARROW:
      if ((cicp->matrix_coefficients != 5 &&
           cicp->matrix_coefficients != 6) ||
          cicp->range != SIT_CICP_RANGE_NARROW)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      result->range = SIT_CICP_RANGE_FULL;
      return TRUE;

    case SIT_GPU_CONVERSION_BT709:
      if (cicp->matrix_coefficients != 1 ||
          cicp->range != SIT_CICP_RANGE_FULL)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      return TRUE;

    case SIT_GPU_CONVERSION_BT709_NARROW:
      if (cicp->matrix_coefficients != 1 ||
          cicp->range != SIT_CICP_RANGE_NARROW)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      result->range = SIT_CICP_RANGE_FULL;
      return TRUE;

    case SIT_GPU_CONVERSION_BT2020:
      if (cicp->matrix_coefficients != 9 ||
          cicp->range != SIT_CICP_RANGE_FULL)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      return TRUE;

    case SIT_GPU_CONVERSION_BT2020_NARROW:
      if (cicp->matrix_coefficients != 9 ||
          cicp->range != SIT_CICP_RANGE_NARROW)
        return FALSE;
      *result = *cicp;
      result->matrix_coefficients = 0;
      result->range = SIT_CICP_RANGE_FULL;
      return TRUE;

    default:
      g_assert_not_reached ();
      return FALSE;
  }
}

/**
 * sit_gpu_color_state_apply_conversion:
 * @color_state: a color state
 * @conversion: the conversion to apply to the color state
 *
 * Applies the conversion to the color state and returns the result.
 *
 * If the conversion is not possible with the given color state, then NULL is
 * returned.
 *
 * Returns: (transfer full) (nullable): The new color state after the conversion
 **/
SitColorState *
sit_gpu_color_state_apply_conversion (SitColorState    *color_state,
                                      SitGpuConversion  conversion)
{
  SitColorState *result;

  switch (conversion)
    {
    case SIT_GPU_CONVERSION_NONE:
      return sit_color_state_ref (color_state);

    case SIT_GPU_CONVERSION_SRGB:
      result = sit_color_state_get_no_srgb_tf (color_state);
      if (result == NULL)
        return NULL;
      return sit_color_state_ref (result);

    case SIT_GPU_CONVERSION_BT601:
    case SIT_GPU_CONVERSION_BT601_NARROW:
    case SIT_GPU_CONVERSION_BT709:
    case SIT_GPU_CONVERSION_BT709_NARROW:
    case SIT_GPU_CONVERSION_BT2020:
    case SIT_GPU_CONVERSION_BT2020_NARROW:
      {
        const SitCicp *cicp;
        SitCicp converted;

        cicp = sit_color_state_get_cicp (color_state);
        if (cicp == NULL)
          return NULL;

        if (!sit_gpu_cicp_apply_conversion (cicp, conversion, &converted))
          return NULL;

        return sit_color_state_new_for_cicp (&converted, NULL);
      }

    default:
      g_assert_not_reached ();
      return NULL;
  }
}

void
sit_gpu_color_stops_to_shader (const SitGradientStop *stops,
                               gsize                  n_stops,
                               SitColorState         *color_state,
                               SitHueInterpolation    interp,
                               SitColor               colors[7],
                               graphene_vec4_t        offsets[2],
                               graphene_vec4_t        hints[2])
{
  SitColorChannel channel;
  float o[8], h[8];
  gsize i;

  for (i = 0; i < n_stops; i++)
    {
      sit_color_convert (&colors[i], color_state, &stops[i].color);
      o[i] = stops[i].offset;
      h[i] = stops[i].transition_hint;
    }
  for (; i < 7; i++)
    {
      colors[i] = colors[i-1];
      o[i] = o[i-1];
      h[i] = h[i-1];
    }

  if (sit_color_state_get_hue_channel (color_state, &channel))
    {
      for (i = 1; i < n_stops; i++)
        {
          colors[i].values[channel] = sit_hue_interpolation_fixup (interp,
                                                                   colors[i-1].values[channel],
                                                                   colors[i].values[channel]);
        }
      for (; i < 7; i++)
        colors[i].values[channel] = colors[i-1].values[channel];
    }

  graphene_vec4_init_from_float (&offsets[0], &o[0]);
  graphene_vec4_init_from_float (&offsets[1], &o[4]);
  graphene_vec4_init_from_float (&hints[0], &h[0]);
  graphene_vec4_init_from_float (&hints[1], &h[4]);
}

