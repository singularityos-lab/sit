#include "sitgradientprivate.h"

SitGradient *
sit_gradient_new (void)
{
  SitGradient *gradient = g_new0 (SitGradient, 1);

  gradient_stops_init (&gradient->stops);

  gradient->interpolation = SIT_COLOR_STATE_SRGB;
  gradient->hue_interpolation = SIT_HUE_INTERPOLATION_SHORTER;
  gradient->premultiplied = TRUE;
  gradient->repeat = SIT_REPEAT_PAD;
  gradient->opaque = TRUE;

  return gradient;
}

SitGradient *
sit_gradient_copy (const SitGradient *gradient)
{
  return sit_gradient_init_copy (sit_gradient_new (), gradient);
}

SitGradient *
sit_gradient_init_copy (SitGradient       *gradient,
                        const SitGradient *orig)
{
  gradient_stops_splice (&gradient->stops,
                         0, 0, FALSE,
                         gradient_stops_get_data (&orig->stops),
                         gradient_stops_get_size (&orig->stops));

  for (unsigned int i = 0; i < gradient_stops_get_size (&gradient->stops); i++)
    {
      SitGradientStop *s = gradient_stops_index (&gradient->stops, i);
      sit_color_state_ref (s->color.color_state);
    }

  gradient->interpolation = sit_color_state_ref (orig->interpolation);
  gradient->hue_interpolation = orig->hue_interpolation;
  gradient->premultiplied = orig->premultiplied;
  gradient->repeat = orig->repeat;
  gradient->opaque = orig->opaque;

  return gradient;
}

void
sit_gradient_clear (SitGradient *gradient)
{
  gradient_stops_clear (&gradient->stops);
  sit_color_state_unref (gradient->interpolation);
  g_free (gradient->rgba_stops);
}

void
sit_gradient_free (SitGradient *gradient)
{
  sit_gradient_clear (gradient);
  g_free (gradient);
}

gboolean
sit_gradient_equal (const SitGradient *gradient0,
                    const SitGradient *gradient1)
{
  if (gradient0->repeat != gradient1->repeat ||
      gradient0->hue_interpolation != gradient1->hue_interpolation ||
      gradient0->premultiplied != gradient1->premultiplied ||
      gradient_stops_get_size (&gradient0->stops) != gradient_stops_get_size (&gradient1->stops) ||
      !sit_color_state_equal (gradient0->interpolation, gradient1->interpolation))
    return FALSE;

  for (gsize i = 0; i < gradient_stops_get_size (&gradient0->stops); i++)
    {
      SitGradientStop *stop0 = gradient_stops_index (&gradient0->stops, i);
      SitGradientStop *stop1 = gradient_stops_index (&gradient1->stops, i);

      if (stop0->offset != stop1->offset ||
          stop0->transition_hint != stop1->transition_hint ||
          !sit_color_equal (&stop0->color, &stop1->color))
        return FALSE;
    }

  return TRUE;
}

void
sit_gradient_add_stop (SitGradient    *gradient,
                       float           offset,
                       float           transition_hint,
                       const SitColor *color)
{
  SitGradientStop stop;

  g_return_if_fail (0 <= offset && offset <= 1);

  if (gradient_stops_get_size (&gradient->stops) > 0)
    g_return_if_fail (offset >= gradient_stops_index (&gradient->stops, gradient_stops_get_size (&gradient->stops) - 1)->offset);

  stop.offset = offset;
  stop.transition_hint = transition_hint;
  sit_color_init_copy (&stop.color, color);
  gradient_stops_append (&gradient->stops, &stop);

  gradient->opaque = gradient->opaque & sit_color_is_opaque (color);
}

void
sit_gradient_add_color_stops (SitGradient        *gradient,
                              const SitColorStop *stops,
                              gsize               n_stops)
{
  for (gsize i = 0; i < n_stops; i++)
    {
      SitGradientStop stop;

      stop.offset = stops[i].offset;
      stop.transition_hint = 0.5;
      sit_color_init_from_rgba (&stop.color, &stops[i].color);
      gradient_stops_append (&gradient->stops, &stop);
      gradient->opaque = gradient->opaque & sit_color_is_opaque (&stop.color);
    }
}

void
sit_gradient_set_repeat (SitGradient *gradient,
                         SitRepeat    repeat)
{
  gradient->repeat = repeat;
}

void
sit_gradient_set_interpolation (SitGradient   *gradient,
                                SitColorState *interpolation)
{
  sit_color_state_unref (gradient->interpolation);
  gradient->interpolation = sit_color_state_ref (interpolation);
}

void
sit_gradient_set_hue_interpolation (SitGradient         *gradient,
                                    SitHueInterpolation  hue_interpolation)
{
  gradient->hue_interpolation = hue_interpolation;
}

void
sit_gradient_set_premultiplied (SitGradient *gradient,
                                gboolean     premultiplied)
{
  gradient->premultiplied = premultiplied;
}

gsize
sit_gradient_get_n_stops (const SitGradient *gradient)
{
  return gradient_stops_get_size (&gradient->stops);
}

const SitGradientStop *
sit_gradient_get_stops (const SitGradient *gradient)
{
  return (const SitGradientStop *) gradient_stops_get_data (&gradient->stops);
}

const SitColor *
sit_gradient_get_stop_color (const SitGradient *gradient,
                             gsize              idx)
{
  return &gradient_stops_index (&gradient->stops, idx)->color;
}

float
sit_gradient_get_stop_offset (const SitGradient *gradient,
                              gsize              idx)
{
  return gradient_stops_index (&gradient->stops, idx)->offset;
}

float
sit_gradient_get_stop_transition_hint (const SitGradient *gradient,
                                       gsize              idx)
{
  return gradient_stops_index (&gradient->stops, idx)->transition_hint;
}

SitColorState *
sit_gradient_get_interpolation (const SitGradient *gradient)
{
  return gradient->interpolation;
}

SitHueInterpolation
sit_gradient_get_hue_interpolation (const SitGradient *gradient)
{
  return gradient->hue_interpolation;
}

gboolean
sit_gradient_get_premultiplied (const SitGradient *gradient)
{
  return gradient->premultiplied;
}

SitRepeat
sit_gradient_get_repeat (const SitGradient *gradient)
{
  return gradient->repeat;
}

/*< private >
 * sit_gradient_get_color_stops:
 * @gradient: a gradient
 * @n_stops: (out): Return location for the number of stops
 *
 * Returns an array of SitColorStop structs representing
 * the color stops of the gradient.
 *
 * This is used to implement the deprecated render node
 * APIs for color stops.
 */
const SitColorStop *
sit_gradient_get_color_stops (SitGradient *gradient,
                              gsize       *n_stops)
{
  const SitColorStop *stops;

  if (n_stops != NULL)
    *n_stops = gradient_stops_get_size (&gradient->stops);

  if (gradient->rgba_stops == NULL)
    {
      gradient->rgba_stops = g_new (SitColorStop, gradient_stops_get_size (&gradient->stops));
      for (gsize i = 0; i < gradient_stops_get_size (&gradient->stops); i++)
        {
          const SitGradientStop *stop = gradient_stops_index (&gradient->stops, i);
          gradient->rgba_stops[i].offset = stop->offset;
          sit_color_to_float (&stop->color, SIT_COLOR_STATE_SRGB, (float *) &gradient->rgba_stops[i].color);
        }
    }

  stops = gradient->rgba_stops;

  return stops;
}

/*< private >
 * sit_gradient_is_opaque:
 * @gradient: a gradient
 *
 * Returns whether @gradient completely covers
 * the plane with non-translucent color.
 *
 * Returns: true if @gradient is opaque
 */
gboolean
sit_gradient_is_opaque (const SitGradient *gradient)
{
  return gradient->opaque &&
         gradient_stops_get_size (&gradient->stops) > 0 &&
         gradient->repeat != SIT_REPEAT_NONE;
}

/*< private >
 * sit_gradient_check_single_color:
 * @gradient: a gradient
 *
 * Checks whether the gradient fills the entire plane
 * with a single color.
 *
 * This API is used to optimize away gradient nodes
 * that can be replaced by color nodes.
 *
 * Returns: (transfer none) (nullable): the single color
 *   that the gradient will fill the plane with, or `NULL`
 *   if the gradient will not fill the plane with a single
 *   color
 */
const SitColor *
sit_gradient_check_single_color (const SitGradient *gradient)
{
  SitGradientStop *first = gradient_stops_index (&gradient->stops, 0);

  if (gradient->hue_interpolation == SIT_HUE_INTERPOLATION_LONGER)
    return NULL;

  if (gradient->repeat == SIT_REPEAT_NONE)
    return NULL;

  for (unsigned int i = 1; i < gradient_stops_get_size (&gradient->stops); i++)
    {
      SitGradientStop *next = gradient_stops_index (&gradient->stops, i);
      if (!sit_color_equal (&first->color, &next->color))
        return NULL;
    }

  return &first->color;
}

static void
add_to_average (float values[4],
                float amount,
                float hint,
                float start[4],
                float end[4])
{
  gsize i;
  float lerp;

  if (amount <= 0.0)
    return;

  if (hint == 0.5)
    lerp = 0.5f;
  else if (hint <= 0.0)
    lerp = 1.0f;
  else if (hint >= 1.0)
    lerp = 0.0f;
  else
    lerp = logf (hint) / (logf (hint) - logf (2.0f));

  for (i = 0; i < 4; i++)
    {
      values[i] += amount * ((1.0f - lerp) * start[i] + lerp * end[i]); 
    }
}

static void
color_convert (const SitGradient *self,
               const SitColor    *color,
               float              out_values[4])
{
  SitColor tmp;
  gsize i;

  sit_color_convert (&tmp, self->interpolation, color);

  if (self->premultiplied)
    {
      for (i = 0; i < 3; i++)
        {
          out_values[i] = tmp.values[i] * tmp.alpha;
        }
      out_values[SIT_COLOR_CHANNEL_ALPHA] = tmp.alpha;
    }
  else
    {
      for (i = 0; i < 4; i++)
        out_values[i] = tmp.values[i];
    }
}

/**
 * sit_gradient_get_average_color:
 * @self: a gradient
 * @out_color: (out caller-allocates): Return location to place the color
 *
 * Computes the weighted average color of all color stops, respecting
 * transition hints and premultiplication. This can be imagined as the gradient
 * line being shrunk to a single pixel. Not relevant for this computation is
 * the repeat.
 *
 * This color is used in some cases for repeating zero-length gradients.
 *
 * Note that different gradient implementations have a different meaning for
 * degenerate gradient corner cases and not all of them may trivially map to
 * this function.
 **/
void
sit_gradient_get_average_color (const SitGradient *self,
                                SitColor          *out_color)
{
  float values[4] = { 0, 0, 0, 0 };
  SitGradientStop *cur, *next;
  float cur_offset;
  float cur_values[4], next_values[4];
  gsize i;

  cur = gradient_stops_get (&self->stops, 0);
  color_convert (self, &cur->color, cur_values);
  cur_offset = cur->offset;
  add_to_average (values, cur->offset, 0.5, cur_values, cur_values);

  for (i = 1; i < gradient_stops_get_size (&self->stops); i++)
    {
      next = gradient_stops_get (&self->stops, i);
      color_convert (self, &next->color, next_values);
      if (self->interpolation->hue_channel != SIT_COLOR_CHANNEL_ALPHA)
        {
          next_values[self->interpolation->hue_channel] =
              sit_hue_interpolation_fixup (self->hue_interpolation,
                                           cur_values[self->interpolation->hue_channel],
                                           next_values[self->interpolation->hue_channel]);
        }

      add_to_average (values, next->offset - cur_offset, next->transition_hint, cur_values, next_values);
      cur_values[0] = next_values[0];
      cur_values[1] = next_values[1];
      cur_values[2] = next_values[2];
      cur_values[3] = next_values[3];
      cur_offset = next->offset;
    }

  add_to_average (values, 1.0f - cur_offset, 0.5, cur_values, cur_values);
  if (self->premultiplied && values[SIT_COLOR_CHANNEL_ALPHA] > 0.0f)
    {
      for (i = 0; i < 3; i++)
        {
          values[i] /= values[SIT_COLOR_CHANNEL_ALPHA];
        }
    }
  sit_color_init (out_color, sit_color_state_ref (self->interpolation), values);
}

float
sit_hue_interpolation_fixup (SitHueInterpolation  interp,
                             float                h1,
                             float                h2)
{
  float d;

  d = h2 - h1;

  while (d > 360)
    {
      h2 -= 360;
      d = h2 - h1;
    }
  while (d < -360)
    {
      h2 += 360;
      d = h2 - h1;
    }

  g_assert (fabsf (d) <= 360);

  switch (interp)
    {
    case SIT_HUE_INTERPOLATION_SHORTER:
      {
        if (d > 180)
          h2 -= 360;
        else if (d < -180)
          h2 += 360;
      }
      g_assert (fabsf (h2 - h1) <= 180);
      break;

   case SIT_HUE_INTERPOLATION_LONGER:
      {
        if (0 < d && d < 180)
          h2 -= 360;
        else if (-180 < d && d <= 0)
          h2 += 360;
      g_assert (fabsf (h2 - h1) >= 180);
      }
      break;

    case SIT_HUE_INTERPOLATION_INCREASING:
      if (h2 < h1)
        h2 += 360;
      d = h2 - h1;
      g_assert (h1 <= h2);
      break;

    case SIT_HUE_INTERPOLATION_DECREASING:
      if (h1 < h2)
        h2 -= 360;
      d = h2 - h1;
      g_assert (h1 >= h2);
      break;

    default:
      g_assert_not_reached ();
    }

  return h2;
}

cairo_extend_t
sit_repeat_to_cairo (SitRepeat repeat)
{
  switch (repeat)
    {
    case SIT_REPEAT_NONE: return CAIRO_EXTEND_NONE;
    case SIT_REPEAT_REPEAT: return CAIRO_EXTEND_REPEAT;
    case SIT_REPEAT_REFLECT: return CAIRO_EXTEND_REFLECT;
    case SIT_REPEAT_PAD: return CAIRO_EXTEND_PAD;
    default: g_assert_not_reached ();
    }
}
