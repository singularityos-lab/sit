/* SIT - The GIMP Drawing Kit
 *
 * Copyright (C) 2021 Benjamin Otte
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

#include "config.h"

#include "sitcolorprivate.h"
#include "sitcolorstateprivate.h"
#include "sitrgbaprivate.h"

/*< private >
 * SitColor:
 * @color_state: the color state to interpret the values in
 * @values: the 3 coordinates that define the color, followed
 *   by the alpha value
 *
 * A `SitColor` represents a color.
 *
 * The color state defines the meaning and range of the values.
 * E.g., the srgb color state has r, g, b components representing
 * red, green and blue with a range of [0,1], while the oklch color
 * state has l, c, h components representing luminosity, chromaticity
 * and hue, with l ranging from 0 to 1 and c from 0 to about 0.4, while
 * h is interpreted as angle in degrees.
 *
 * value[3] is always the alpha value with a range of [0,1].
 *
 * The values are also available under the names red, green, blue
 * and alpha, or r, g, b and a.
 */

/*< private >
 * sit_color_init:
 * @self: the `SitColor` struct to initialize
 * @color_state: the color state
 * @values: the values
 *
 * Initializes the `SitColor` with the given color state
 * and values.
 *
 * Note that this takes a reference on @color_state that
 * must be freed by calling [function@Sit.Color.finish]
 * when the `SitColor` is no longer needed.
 */
void
(sit_color_init) (SitColor      *self,
                  SitColorState *color_state,
                  const float    values[4])
{
  _sit_color_init (self, color_state, values);
}

/*< private >
 * sit_color_init_copy:
 * @self: the `SitColor` struct to initialize
 * @color: the `SitColor` to copy
 *
 * Initializes the `SitColor` by copying the contents
 * of another `SitColor`.
 *
 * Note that this takes a reference on the color state
 * that must be freed by calling [function@Sit.Color.finish]
 * when the `SitColor` is no longer needed.
 */
void
(sit_color_init_copy) (SitColor      *self,
                       const SitColor *color)
{
  _sit_color_init_copy (self, color);
}

/*< private >
 * sit_color_init_from_rgba:
 * @self: the `SitColor` struct to initialize
 * @rgba: the `SitRGBA` to copy
 *
 * Initializes the `SitColor` by copying the contents
 * of a `SitRGBA`.
 *
 * Note that `SitRGBA` colors are always in the sRGB
 * color state.
 *
 * Note that this takes a reference on the color state
 * that must be freed by calling [function@Sit.Color.finish]
 * when the `SitColor` is no longer needed.
 */
void
(sit_color_init_from_rgba) (SitColor       *self,
                            const SitRGBA  *rgba)
{
  _sit_color_init_from_rgba (self, rgba);
}

/*< private >
 * @self: a `SitColor`
 *
 * Drop the reference on the color state of @self.
 *
 * After this, @self is empty and can be initialized again
 * with [function@Sit.Color.init] and its variants.
 */
void
(sit_color_finish) (SitColor *self)
{
  _sit_color_finish (self);
}

/*< private >
 * sit_color_equal:
 * @self: a `SitColor`
 * @other: another `SitColor`
 *
 * Compares two `SitColor` structs for equality.
 *
 * Returns: `TRUE` if @self and @other are equal
 */
gboolean
(sit_color_equal) (const SitColor *self,
                   const SitColor *other)
{
  return _sit_color_equal (self, other);
}

/*< private >
 * sit_color_is_clear:
 * @self: a `SitColor`
 *
 * Returns whether @self is fully transparent.
 *
 * Returns: `TRUE` if @self is transparent
 */
gboolean
(sit_color_is_clear) (const SitColor *self)
{
  return _sit_color_is_clear (self);
}

/*< private >
 * sit_color_is_opaque:
 * @self: a `SitColor`
 *
 * Returns whether @self is fully opaque.
 *
 * Returns: `TRUE` if @self if opaque
 */
gboolean
(sit_color_is_opaque) (const SitColor *self)
{
  return _sit_color_is_opaque (self);
}

/*< private >
 * sit_color_is_srgb:
 * @self: a `SitColor`
 *
 * Returns whether @self is inside the sRGB color volume.
 *
 * Returns: `TRUE` if @self if inside the sRGB color volume
 */
gboolean
sit_color_is_srgb (const SitColor *self)
{
  return self->color_state == SIT_COLOR_STATE_SRGB ||
         self->color_state == SIT_COLOR_STATE_SRGB_LINEAR;
}

/*< private >
 * sit_color_convert:
 * @self: the `SitColor` to store the result in
 * @color_state: the target color state
 * @other: the `SitColor` to convert
 *
 * Converts a given `SitColor` to another color state.
 *
 * After the conversion, @self will represent the same
 * color as @other in @color_state, to the degree possible.
 *
 * Different color states have different gamuts of colors
 * they can represent, and converting a color to a color
 * state with a smaller gamut may yield an 'out of gamut'
 * result.
 */
void
(sit_color_convert) (SitColor        *self,
                     SitColorState   *color_state,
                     const SitColor  *other)
{
  sit_color_convert (self, color_state, other);
}

/*< private >
 * sit_color_to_float:
 * @self: a `SitColor`
 * @target: the color state to convert to
 * @values: the location to store the result in
 *
 * Converts a given `SitColor to another color state
 * and stores the result in a `float[4]`.
 */
void
(sit_color_to_float) (const SitColor *self,
                      SitColorState  *target,
                      float           values[4])
{
  sit_color_to_float (self, target, values);
}

/*< private >
 * sit_color_from_rgba:
 * @self: the `SitColor` to store the result in
 * @color_state: the target color state
 * @rgba: the `SitRGBA` to convert
 *
 * Converts a given `SitRGBA` to the target @color_state.
 */
void
sit_color_from_rgba (SitColor        *self,
                     SitColorState   *color_state,
                     const SitRGBA   *rgba)
{
  SitColor tmp = {
    .color_state = SIT_COLOR_STATE_SRGB,
    .r = rgba->red,
    .g = rgba->green,
    .b = rgba->blue,
    .a = rgba->alpha
  };

  sit_color_convert (self, color_state, &tmp);
  sit_color_finish (&tmp);
}

/*< private >
 * sit_color_print:
 * @self: the `SitColor` to print
 * @string: the string to print to
 *
 * Appends a representation of @self to @string.
 *
 * The representation is inspired by CSS3 colors,
 * but not 100% identical, and looks like this:
 *
 *     color(NAME R G B / A)
 *
 * where `NAME` identifies color state, and
 * `R`, `G`, `B` and `A` are the components of the color.
 *
 * The alpha may be omitted if it is 1.
 */
void
sit_color_print (const SitColor *self,
                 GString        *string)
{
  if (sit_color_state_equal (self->color_state, SIT_COLOR_STATE_SRGB))
    {
      sit_rgba_print ((const SitRGBA *) self->values, string);
    }
  else
    {
      g_string_append_printf (string, "color(%s %g %g %g",
                              sit_color_state_get_name (self->color_state),
                              self->r, self->g, self->b);
      if (self->a < 1)
        g_string_append_printf (string, " / %g", self->a);
      g_string_append_c (string, ')');
    }
}

/*< private >
 * sit_color_to_string:
 * @self: the `SitColor` to print
 *
 * Create a string representation of @self.
 *
 * See [method@Sit.Color.print] for details about
 * the format.

 * Returns: (transfer full): a newly-allocated string
 */
char *
sit_color_to_string (const SitColor *self)
{
  GString *string = g_string_new ("");
  sit_color_print (self, string);
  return g_string_free (string, FALSE);
}


