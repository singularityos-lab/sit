/*
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#include "sitstylepropertyprivate.h"

#include <gobject/gvaluecollector.h>
#include <math.h>

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcssstylepropertyprivate.h"
#include "sitcsstypesprivate.h"
#include "sitprivatetypebuiltins.h"

/* the actual parsers we have */
#include "sitcssarrayvalueprivate.h"
#include "sitcssbgsizevalueprivate.h"
#include "sitcssbordervalueprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcsscornervalueprivate.h"
#include "sitcsseasevalueprivate.h"
#include "sitcssfiltervalueprivate.h"
#include "sitcssfontfeaturesvalueprivate.h"
#include "sitcssimageprivate.h"
#include "sitcssimagevalueprivate.h"
#include "sitcssinitialvalueprivate.h"
#include "sitcssenumvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcsspalettevalueprivate.h"
#include "sitcsspositionvalueprivate.h"
#include "sitcssrepeatvalueprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcssstringvalueprivate.h"
#include "sitcsstransformvalueprivate.h"
#include "sitcssfontvariationsvalueprivate.h"
#include "sitcsslineheightvalueprivate.h"
#include "sittypebuiltins.h"

/*** REGISTRATION ***/

typedef enum {
  SIT_STYLE_PROPERTY_INHERIT = (1 << 0),
  SIT_STYLE_PROPERTY_ANIMATED = (1 << 1),
} SitStylePropertyFlags;

static void
sit_css_style_property_register (const char *                   name,
                                 guint                          expected_id,
                                 SitStylePropertyFlags          flags,
                                 SitCssAffects                  affects,
                                 SitCssStylePropertyParseFunc   parse_value,
                                 SitCssValue *                  initial_value)
{
  SitCssStyleProperty *node;

  g_assert (initial_value != NULL);
  g_assert (parse_value != NULL);

  node = g_object_new (SIT_TYPE_CSS_STYLE_PROPERTY,
                       "affects", affects,
                       "animated", (flags & SIT_STYLE_PROPERTY_ANIMATED) ? TRUE : FALSE,
                       "inherit", (flags & SIT_STYLE_PROPERTY_INHERIT) ? TRUE : FALSE,
                       "initial-value", initial_value,
                       "name", name,
                       NULL);

  node->parse_value = parse_value;

  sit_css_value_unref (initial_value);

  g_assert (_sit_css_style_property_get_id (node) == expected_id);
}

/*** IMPLEMENTATIONS ***/

static SitCssValue *
color_parse (SitCssStyleProperty *property,
             SitCssParser        *parser)
{
  return sit_css_color_value_parse (parser);
}

static SitCssValue *
font_family_parse_one (SitCssParser *parser)
{
  char *name;

  if (sit_css_parser_has_token (parser, SIT_CSS_TOKEN_IDENT))
    {
      GString *string = g_string_new (NULL);

      name = sit_css_parser_consume_ident (parser);
      g_string_append (string, name);
      g_free (name);
      while (sit_css_parser_has_token (parser, SIT_CSS_TOKEN_IDENT))
        {
          name = sit_css_parser_consume_ident (parser);
          g_string_append_c (string, ' ');
          g_string_append (string, name);
          g_free (name);
        }
      name = g_string_free (string, FALSE);
    }
  else 
    {
      name = sit_css_parser_consume_string (parser);
      if (name == NULL)
        return NULL;
    }

  return _sit_css_string_value_new_take (name);
}

SitCssValue *
sit_css_font_family_value_parse (SitCssParser *parser)
{
  return _sit_css_array_value_parse (parser, font_family_parse_one);
}

static SitCssValue *
font_family_parse (SitCssStyleProperty *property,
                   SitCssParser        *parser)
{
  return sit_css_font_family_value_parse (parser);
}

static SitCssValue *
font_style_parse (SitCssStyleProperty *property,
                  SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_style_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font style value");

  return value;
}

static SitCssValue *
font_weight_parse (SitCssStyleProperty *property,
                   SitCssParser        *parser)
{
  SitCssValue *value;
  
  value = sit_css_font_weight_value_try_parse (parser);
  if (value == NULL)
    {
      value = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER | SIT_CSS_POSITIVE_ONLY);
      if (value == NULL)
        return NULL;

      if (sit_css_number_value_get (value, 100) < 1 || 
          sit_css_number_value_get (value, 100) > 1000)
        {
          sit_css_parser_error_value (parser, "Font weight values must be between 1 and 1000");
          g_clear_pointer (&value, sit_css_value_unref);
        }
    }

  return value;
}

static SitCssValue *
font_stretch_parse (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_stretch_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font stretch value");

  return value;
}

static SitCssValue *
parse_border_style (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_border_style_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown border style value");

  return value;
}

static SitCssValue *
parse_css_area_one (SitCssParser *parser)
{
  SitCssValue *value = _sit_css_area_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown box value");

  return value;
}

static SitCssValue *
parse_css_area (SitCssStyleProperty *property,
                SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, parse_css_area_one);
}

static SitCssValue *
parse_one_css_direction (SitCssParser *parser)
{
  SitCssValue *value = _sit_css_direction_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown direction value");

  return value;
}

static SitCssValue *
parse_css_direction (SitCssStyleProperty *property,
                     SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, parse_one_css_direction);
}

static SitCssValue *
opacity_parse (SitCssStyleProperty *property,
               SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER
                                             | SIT_CSS_PARSE_PERCENT);
}

static SitCssValue *
parse_one_css_play_state (SitCssParser *parser)
{
  SitCssValue *value = _sit_css_play_state_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown play state value");

  return value;
}

static SitCssValue *
parse_css_play_state (SitCssStyleProperty *property,
                      SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, parse_one_css_play_state);
}

static SitCssValue *
parse_one_css_fill_mode (SitCssParser *parser)
{
  SitCssValue *value = _sit_css_fill_mode_value_try_parse (parser);
  
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown fill mode value");

  return value;
}

static SitCssValue *
parse_css_fill_mode (SitCssStyleProperty *property,
                     SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, parse_one_css_fill_mode);
}

static SitCssValue *
icon_size_parse (SitCssStyleProperty *property,
		 SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser, 
                                     SIT_CSS_PARSE_LENGTH
                                     | SIT_CSS_PARSE_PERCENT
                                     | SIT_CSS_POSITIVE_ONLY);
}

static SitCssValue *
icon_palette_parse (SitCssStyleProperty *property,
		    SitCssParser        *parser)
{
  return sit_css_palette_value_parse (parser);
}

static SitCssValue *
icon_style_parse (SitCssStyleProperty *property,
		  SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_icon_style_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown icon style value");

  return value;
}

static SitCssValue *
icon_weight_parse (SitCssStyleProperty *property,
                   SitCssParser        *parser)
{
  SitCssValue *value;

  value = sit_css_font_weight_value_try_parse (parser);
  if (value == NULL)
    {
      value = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER | SIT_CSS_POSITIVE_ONLY);
      if (value == NULL)
        return NULL;

      if (sit_css_number_value_get (value, 100) < 1 ||
          sit_css_number_value_get (value, 100) > 1000)
        {
          sit_css_parser_error_value (parser, "Icon weight values must be between 1 and 1000");
          g_clear_pointer (&value, sit_css_value_unref);
        }
    }

  return value;
}

static SitCssValue *
parse_letter_spacing (SitCssStyleProperty *property,
                      SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_LENGTH);
}

static gboolean
value_is_done_parsing (SitCssParser *parser)
{
  return sit_css_parser_has_token (parser, SIT_CSS_TOKEN_EOF) ||
         sit_css_parser_has_token (parser, SIT_CSS_TOKEN_COMMA) ||
         sit_css_parser_has_token (parser, SIT_CSS_TOKEN_SEMICOLON) ||
         sit_css_parser_has_token (parser, SIT_CSS_TOKEN_CLOSE_CURLY);
}

static SitCssValue *
parse_text_decoration_line (SitCssStyleProperty *property,
                            SitCssParser        *parser)
{
  SitCssValue *value = NULL;
  SitTextDecorationLine line;

  line = 0;
  do {
    SitTextDecorationLine parsed;

    parsed = _sit_css_text_decoration_line_try_parse_one (parser, line);
    if (parsed == 0 || parsed == line)
      {
        sit_css_parser_error_syntax (parser, "Not a valid value");
        return NULL;
      }
    line = parsed;
  } while (!value_is_done_parsing (parser));

  value = _sit_css_text_decoration_line_value_new (line);
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "Invalid combination of values");

  return value;
}

static SitCssValue *
parse_text_decoration_style (SitCssStyleProperty *property,
                             SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_text_decoration_style_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown text decoration style value");

  return value;
}

static SitCssValue *
parse_text_transform (SitCssStyleProperty *property,
                      SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_text_transform_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown text transform value");

  return value;
}

static SitCssValue *
parse_font_kerning (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_kerning_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font kerning value");

  return value;
}

static SitCssValue *
parse_font_variant_ligatures (SitCssStyleProperty *property,
                              SitCssParser        *parser)
{
  SitCssValue *value = NULL;
  SitCssFontVariantLigature ligatures;

  ligatures = 0;
  do {
    SitCssFontVariantLigature parsed;

    parsed = _sit_css_font_variant_ligature_try_parse_one (parser, ligatures);
    if (parsed == 0 || parsed == ligatures)
      {
        sit_css_parser_error_syntax (parser, "Not a valid value");
        return NULL;
      }
    ligatures = parsed;
  } while (!value_is_done_parsing (parser));

  value = _sit_css_font_variant_ligature_value_new (ligatures);
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "Invalid combination of values");

  return value;
}

static SitCssValue *
parse_font_variant_position (SitCssStyleProperty *property,
                             SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_variant_position_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font variant position value");

  return value;
}

static SitCssValue *
parse_font_variant_caps (SitCssStyleProperty *property,
                         SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_variant_caps_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font variant caps value");

  return value;
}

static SitCssValue *
parse_font_variant_numeric (SitCssStyleProperty *property,
                            SitCssParser        *parser)
{
  SitCssValue *value = NULL;
  SitCssFontVariantNumeric numeric;

  numeric = 0;
  do {
    SitCssFontVariantNumeric parsed;

    parsed = _sit_css_font_variant_numeric_try_parse_one (parser, numeric);
    if (parsed == 0 || parsed == numeric)
      {
        sit_css_parser_error_syntax (parser, "Not a valid value");
        return NULL;
      }
    numeric = parsed;
  } while (!value_is_done_parsing (parser));

  value = _sit_css_font_variant_numeric_value_new (numeric);
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "Invalid combination of values");

  return value;
}

static SitCssValue *
parse_font_variant_alternates (SitCssStyleProperty *property,
                               SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_font_variant_alternate_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "unknown font variant alternate value");

  return value;
}

static SitCssValue *
parse_font_variant_east_asian (SitCssStyleProperty *property,
                               SitCssParser        *parser)
{
  SitCssValue *value = NULL;
  SitCssFontVariantEastAsian east_asian;

  east_asian = 0;
  do {
    SitCssFontVariantEastAsian parsed;

    parsed = _sit_css_font_variant_east_asian_try_parse_one (parser, east_asian);
    if (parsed == 0 || parsed == east_asian)
      {
        sit_css_parser_error_syntax (parser, "Not a valid value");
        return NULL;
      }
    east_asian = parsed;
  } while (!value_is_done_parsing (parser));

  value = _sit_css_font_variant_east_asian_value_new (east_asian);
  if (value == NULL)
    sit_css_parser_error_syntax (parser, "Invalid combination of values");

  return value;
}

static SitCssValue *
parse_font_feature_settings (SitCssStyleProperty *property,
                             SitCssParser        *parser)
{
  return sit_css_font_features_value_parse (parser);
}

static SitCssValue *
parse_font_variation_settings (SitCssStyleProperty *property,
                               SitCssParser        *parser)
{
  return sit_css_font_variations_value_parse (parser);
}

static SitCssValue *
box_shadow_value_parse (SitCssStyleProperty *property,
                        SitCssParser        *parser)
{
  return sit_css_shadow_value_parse (parser, TRUE);
}

static SitCssValue *
shadow_value_parse (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  return sit_css_shadow_value_parse (parser, FALSE);
}

static SitCssValue *
transform_value_parse (SitCssStyleProperty *property,
                       SitCssParser        *parser)
{
  return _sit_css_transform_value_parse (parser);
}

static SitCssValue *
filter_value_parse (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  return sit_css_filter_value_parse (parser);
}

static SitCssValue *
border_spacing_value_parse (SitCssStyleProperty *property,
                            SitCssParser        *parser)
{
  return sit_css_position_value_parse_spacing (parser);
}

static SitCssValue *
border_corner_radius_value_parse (SitCssStyleProperty *property,
                                  SitCssParser        *parser)
{
  return _sit_css_corner_value_parse (parser);
}

static SitCssValue *
css_image_value_parse (SitCssStyleProperty *property,
                       SitCssParser        *parser)
{
  SitCssImage *image;

  if (sit_css_parser_try_ident (parser, "none"))
    image = NULL;
  else
    {
      image = _sit_css_image_new_parse (parser);
      if (image == NULL)
        return NULL;
    }

  return _sit_css_image_value_new (image);
}

static SitCssValue *
background_image_value_parse_one (SitCssParser *parser)
{
  return css_image_value_parse (NULL, parser);
}

static SitCssValue *
background_image_value_parse (SitCssStyleProperty *property,
                              SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, background_image_value_parse_one);
}

static SitCssValue *
dpi_parse (SitCssStyleProperty *property,
	   SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER);
}

SitCssValue *
sit_css_font_size_value_parse (SitCssParser *parser)
{
  SitCssValue *value;

  value = _sit_css_font_size_value_try_parse (parser);
  if (value)
    return value;

  return sit_css_number_value_parse (parser,
                                     SIT_CSS_PARSE_LENGTH
                                     | SIT_CSS_PARSE_PERCENT
                                     | SIT_CSS_POSITIVE_ONLY);
}

static SitCssValue *
font_size_parse (SitCssStyleProperty *property,
                 SitCssParser        *parser)
{
  return sit_css_font_size_value_parse (parser);
}

static SitCssValue *
outline_parse (SitCssStyleProperty *property,
               SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser,
                                     SIT_CSS_PARSE_LENGTH);
}

static SitCssValue *
border_image_repeat_parse (SitCssStyleProperty *property,
                           SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_border_repeat_value_try_parse (parser);

  if (value == NULL)
    {
      sit_css_parser_error_syntax (parser, "Not a valid border repeat value");
      return NULL;
    }

  return value;
}

static SitCssValue *
border_image_slice_parse (SitCssStyleProperty *property,
                          SitCssParser        *parser)
{
  return _sit_css_border_value_parse (parser,
                                      SIT_CSS_PARSE_PERCENT
                                      | SIT_CSS_PARSE_NUMBER
                                      | SIT_CSS_POSITIVE_ONLY,
                                      FALSE,
                                      TRUE);
}

static SitCssValue *
border_image_width_parse (SitCssStyleProperty *property,
                          SitCssParser        *parser)
{
  return _sit_css_border_value_parse (parser,
                                      SIT_CSS_PARSE_PERCENT
                                      | SIT_CSS_PARSE_LENGTH
                                      | SIT_CSS_PARSE_NUMBER
                                      | SIT_CSS_POSITIVE_ONLY,
                                      TRUE,
                                      FALSE);
}

static SitCssValue *
minmax_parse (SitCssStyleProperty *property,
              SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser,
                                     SIT_CSS_PARSE_LENGTH
                                     | SIT_CSS_POSITIVE_ONLY);
}

static SitCssValue *
transition_property_parse_one (SitCssParser *parser)
{
  SitCssValue *value;

  value = _sit_css_ident_value_try_parse (parser);

  if (value == NULL)
    {
      sit_css_parser_error_syntax (parser, "Expected an identifier");
      return NULL;
    }

  return value;
}

static SitCssValue *
transition_property_parse (SitCssStyleProperty *property,
                           SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, transition_property_parse_one);
}

static SitCssValue *
transition_time_parse_one (SitCssParser *parser)
{
  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_TIME);
}

static SitCssValue *
transition_time_parse (SitCssStyleProperty *property,
                       SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, transition_time_parse_one);
}

static SitCssValue *
transition_timing_function_parse (SitCssStyleProperty *property,
                                  SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, _sit_css_ease_value_parse);
}

static SitCssValue *
iteration_count_parse_one (SitCssParser *parser)
{
  if (sit_css_parser_try_ident (parser, "infinite"))
    return sit_css_number_value_new (HUGE_VAL, SIT_CSS_NUMBER);

  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER | SIT_CSS_POSITIVE_ONLY);
}

static SitCssValue *
iteration_count_parse (SitCssStyleProperty *property,
                       SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, iteration_count_parse_one);
}

static SitCssValue *
parse_margin (SitCssStyleProperty *property,
              SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser, SIT_CSS_PARSE_LENGTH);
}

static SitCssValue *
parse_padding (SitCssStyleProperty *property,
               SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser,
                                     SIT_CSS_POSITIVE_ONLY
                                     | SIT_CSS_PARSE_LENGTH);
}

static SitCssValue *
parse_border_width (SitCssStyleProperty *property,
                    SitCssParser        *parser)
{
  return sit_css_number_value_parse (parser,
                                     SIT_CSS_POSITIVE_ONLY
                                     | SIT_CSS_PARSE_LENGTH);
}

static SitCssValue *
blend_mode_value_parse_one (SitCssParser        *parser)
{
  SitCssValue *value = _sit_css_blend_mode_value_try_parse (parser);

  if (value == NULL)
    sit_css_parser_error_syntax (parser, "Unknown blend mode value");

  return value;
}

static SitCssValue *
blend_mode_value_parse (SitCssStyleProperty *property,
                        SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, blend_mode_value_parse_one);
}

static SitCssValue *
background_repeat_value_parse_one (SitCssParser *parser)
{
  SitCssValue *value = _sit_css_background_repeat_value_try_parse (parser);

  if (value == NULL)
    {
      sit_css_parser_error_syntax (parser, "Unknown repeat value");
      return NULL;
    }

  return value;
}

static SitCssValue *
background_repeat_value_parse (SitCssStyleProperty *property,
                               SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, background_repeat_value_parse_one);
}

static SitCssValue *
background_size_parse (SitCssStyleProperty *property,
                       SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, _sit_css_bg_size_value_parse);
}

static SitCssValue *
background_position_parse (SitCssStyleProperty *property,
			   SitCssParser        *parser)
{
  return _sit_css_array_value_parse (parser, _sit_css_position_value_parse);
}

static SitCssValue *
transform_origin_parse (SitCssStyleProperty *property,
                        SitCssParser        *parser)
{
  return _sit_css_position_value_parse (parser);
}

static SitCssValue *
parse_line_height (SitCssStyleProperty *property,
                   SitCssParser        *parser)
{
  return sit_css_line_height_value_parse (parser);
}

/*** REGISTRATION ***/

G_STATIC_ASSERT (SIT_CSS_PROPERTY_COLOR == 0);
G_STATIC_ASSERT (SIT_CSS_PROPERTY_DPI < SIT_CSS_PROPERTY_FONT_SIZE);

void
_sit_css_style_property_init_properties (void)
{
  /* Initialize "color", "-gtk-dpi" and "font-size" first,
   * so that when computing values later they are
   * done first. That way, 'currentColor' and font
   * sizes in em can be looked up properly */
  sit_css_style_property_register        ("color",
                                          SIT_CSS_PROPERTY_COLOR,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_CONTENT | SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC,
                                          color_parse,
                                          sit_css_color_value_new_white ());
  sit_css_style_property_register        ("-gtk-dpi",
                                          SIT_CSS_PROPERTY_DPI,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          dpi_parse,
                                          sit_css_number_value_new (96.0, SIT_CSS_NUMBER));
  sit_css_style_property_register        ("font-size",
                                          SIT_CSS_PROPERTY_FONT_SIZE,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          font_size_parse,
                                          _sit_css_font_size_value_new (SIT_CSS_FONT_SIZE_MEDIUM));
  sit_css_style_property_register        ("-gtk-icon-palette",
					  SIT_CSS_PROPERTY_ICON_PALETTE,
					  SIT_STYLE_PROPERTY_ANIMATED | SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC,
					  icon_palette_parse,
					  sit_css_palette_value_new_default ());


  /* properties that aren't referenced when computing values
   * start here */
  sit_css_style_property_register        ("background-color",
                                          SIT_CSS_PROPERTY_BACKGROUND_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          color_parse,
                                          sit_css_color_value_new_transparent ());

  sit_css_style_property_register        ("font-family",
                                          SIT_CSS_PROPERTY_FONT_FAMILY,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_SIZE,
                                          font_family_parse,
                                          _sit_css_string_value_new ("Sans"));
  sit_css_style_property_register        ("font-style",
                                          SIT_CSS_PROPERTY_FONT_STYLE,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_SIZE,
                                          font_style_parse,
                                          _sit_css_font_style_value_new (PANGO_STYLE_NORMAL));
  sit_css_style_property_register        ("font-weight",
                                          SIT_CSS_PROPERTY_FONT_WEIGHT,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_SIZE,
                                          font_weight_parse,
                                          sit_css_number_value_new (PANGO_WEIGHT_NORMAL, SIT_CSS_NUMBER));
  sit_css_style_property_register        ("font-stretch",
                                          SIT_CSS_PROPERTY_FONT_STRETCH,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_SIZE,
                                          font_stretch_parse,
                                          _sit_css_font_stretch_value_new (PANGO_STRETCH_NORMAL));

  sit_css_style_property_register        ("letter-spacing",
                                          SIT_CSS_PROPERTY_LETTER_SPACING,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_letter_spacing,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));

  sit_css_style_property_register        ("text-decoration-line",
                                          SIT_CSS_PROPERTY_TEXT_DECORATION_LINE,
                                          0,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_text_decoration_line,
                                          _sit_css_text_decoration_line_value_new (SIT_CSS_TEXT_DECORATION_LINE_NONE));
  sit_css_style_property_register        ("text-decoration-color",
                                          SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("text-decoration-style",
                                          SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_text_decoration_style,
                                          _sit_css_text_decoration_style_value_new (SIT_CSS_TEXT_DECORATION_STYLE_SOLID));
  sit_css_style_property_register        ("text-transform",
                                          SIT_CSS_PROPERTY_TEXT_TRANSFORM,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_text_transform,
                                          _sit_css_text_transform_value_new (SIT_CSS_TEXT_TRANSFORM_NONE));
  sit_css_style_property_register        ("font-kerning",
                                          SIT_CSS_PROPERTY_FONT_KERNING,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_font_kerning,
                                          _sit_css_font_kerning_value_new (SIT_CSS_FONT_KERNING_AUTO));
  sit_css_style_property_register        ("font-variant-ligatures",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_LIGATURES,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_ligatures,
                                          _sit_css_font_variant_ligature_value_new (SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL));
  sit_css_style_property_register        ("font-variant-position",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_POSITION,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_position,
                                          _sit_css_font_variant_position_value_new (SIT_CSS_FONT_VARIANT_POSITION_NORMAL));
  sit_css_style_property_register        ("font-variant-caps",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_CAPS,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_caps,
                                          _sit_css_font_variant_caps_value_new (SIT_CSS_FONT_VARIANT_CAPS_NORMAL));
  sit_css_style_property_register        ("font-variant-numeric",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_NUMERIC,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_numeric,
                                          _sit_css_font_variant_numeric_value_new (SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL));
  sit_css_style_property_register        ("font-variant-alternates",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_ALTERNATES,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_alternates,
                                          _sit_css_font_variant_alternate_value_new (SIT_CSS_FONT_VARIANT_ALTERNATE_NORMAL));
  sit_css_style_property_register        ("font-variant-east-asian",
                                          SIT_CSS_PROPERTY_FONT_VARIANT_EAST_ASIAN,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS,
                                          parse_font_variant_east_asian,
                                          _sit_css_font_variant_east_asian_value_new (SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL));
  sit_css_style_property_register        ("text-shadow",
                                          SIT_CSS_PROPERTY_TEXT_SHADOW,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_CONTENT,
                                          shadow_value_parse,
                                          sit_css_shadow_value_new_none ());

  sit_css_style_property_register        ("box-shadow",
                                          SIT_CSS_PROPERTY_BOX_SHADOW,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          box_shadow_value_parse,
                                          sit_css_shadow_value_new_none ());

  sit_css_style_property_register        ("margin-top",
                                          SIT_CSS_PROPERTY_MARGIN_TOP,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_margin,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("margin-left",
                                          SIT_CSS_PROPERTY_MARGIN_LEFT,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_margin,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("margin-bottom",
                                          SIT_CSS_PROPERTY_MARGIN_BOTTOM,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_margin,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("margin-right",
                                          SIT_CSS_PROPERTY_MARGIN_RIGHT,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_margin,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("padding-top",
                                          SIT_CSS_PROPERTY_PADDING_TOP,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_padding,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("padding-left",
                                          SIT_CSS_PROPERTY_PADDING_LEFT,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_padding,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("padding-bottom",
                                          SIT_CSS_PROPERTY_PADDING_BOTTOM,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_padding,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("padding-right",
                                          SIT_CSS_PROPERTY_PADDING_RIGHT,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          parse_padding,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  /* IMPORTANT: the border-width properties must come after border-style properties,
   * they depend on them for their value computation.
   */
  sit_css_style_property_register        ("border-top-style",
                                          SIT_CSS_PROPERTY_BORDER_TOP_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          parse_border_style,
                                          _sit_css_border_style_value_new (SIT_BORDER_STYLE_NONE));
  sit_css_style_property_register        ("border-top-width",
                                          SIT_CSS_PROPERTY_BORDER_TOP_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER | SIT_CSS_AFFECTS_SIZE,
                                          parse_border_width,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("border-left-style",
                                          SIT_CSS_PROPERTY_BORDER_LEFT_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          parse_border_style,
                                          _sit_css_border_style_value_new (SIT_BORDER_STYLE_NONE));
  sit_css_style_property_register        ("border-left-width",
                                          SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER | SIT_CSS_AFFECTS_SIZE,
                                          parse_border_width,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("border-bottom-style",
                                          SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          parse_border_style,
                                          _sit_css_border_style_value_new (SIT_BORDER_STYLE_NONE));
  sit_css_style_property_register        ("border-bottom-width",
                                          SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER | SIT_CSS_AFFECTS_SIZE,
                                          parse_border_width,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("border-right-style",
                                          SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          parse_border_style,
                                          _sit_css_border_style_value_new (SIT_BORDER_STYLE_NONE));
  sit_css_style_property_register        ("border-right-width",
                                          SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER | SIT_CSS_AFFECTS_SIZE,
                                          parse_border_width,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));

  sit_css_style_property_register        ("border-top-left-radius",
                                          SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND | SIT_CSS_AFFECTS_BORDER,
                                          border_corner_radius_value_parse,
                                          _sit_css_corner_value_new (sit_css_number_value_new (0, SIT_CSS_PX),
                                                                     sit_css_number_value_new (0, SIT_CSS_PX)));
  sit_css_style_property_register        ("border-top-right-radius",
                                          SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND | SIT_CSS_AFFECTS_BORDER,
                                          border_corner_radius_value_parse,
                                          _sit_css_corner_value_new (sit_css_number_value_new (0, SIT_CSS_PX),
                                                                     sit_css_number_value_new (0, SIT_CSS_PX)));
  sit_css_style_property_register        ("border-bottom-right-radius",
                                          SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND | SIT_CSS_AFFECTS_BORDER,
                                          border_corner_radius_value_parse,
                                          _sit_css_corner_value_new (sit_css_number_value_new (0, SIT_CSS_PX),
                                                                     sit_css_number_value_new (0, SIT_CSS_PX)));
  sit_css_style_property_register        ("border-bottom-left-radius",
                                          SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND | SIT_CSS_AFFECTS_BORDER,
                                          border_corner_radius_value_parse,
                                          _sit_css_corner_value_new (sit_css_number_value_new (0, SIT_CSS_PX),
                                                                     sit_css_number_value_new (0, SIT_CSS_PX)));

  sit_css_style_property_register        ("outline-style",
                                          SIT_CSS_PROPERTY_OUTLINE_STYLE,
                                          0,
                                          SIT_CSS_AFFECTS_OUTLINE,
                                          parse_border_style,
                                          _sit_css_border_style_value_new (SIT_BORDER_STYLE_NONE));
  sit_css_style_property_register        ("outline-width",
                                          SIT_CSS_PROPERTY_OUTLINE_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_OUTLINE,
                                          parse_border_width,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("outline-offset",
                                          SIT_CSS_PROPERTY_OUTLINE_OFFSET,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_OUTLINE,
                                          outline_parse,
                                          sit_css_number_value_new (0.0, SIT_CSS_PX));
  sit_css_style_property_register        ("background-clip",
                                          SIT_CSS_PROPERTY_BACKGROUND_CLIP,
                                          0,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          parse_css_area,
                                          _sit_css_area_value_new (SIT_CSS_AREA_BORDER_BOX));
  sit_css_style_property_register        ("background-origin",
                                          SIT_CSS_PROPERTY_BACKGROUND_ORIGIN,
                                          0,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          parse_css_area,
                                          _sit_css_area_value_new (SIT_CSS_AREA_PADDING_BOX));
  sit_css_style_property_register        ("background-size",
                                          SIT_CSS_PROPERTY_BACKGROUND_SIZE,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          background_size_parse,
                                          _sit_css_bg_size_value_new (NULL, NULL));
  sit_css_style_property_register        ("background-position",
                                          SIT_CSS_PROPERTY_BACKGROUND_POSITION,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          background_position_parse,
                                          _sit_css_position_value_new (sit_css_number_value_new (0, SIT_CSS_PERCENT),
                                                                       sit_css_number_value_new (0, SIT_CSS_PERCENT)));

  sit_css_style_property_register        ("border-top-color",
                                          SIT_CSS_PROPERTY_BORDER_TOP_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("border-right-color",
                                          SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("border-bottom-color",
                                          SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("border-left-color",
                                          SIT_CSS_PROPERTY_BORDER_LEFT_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("outline-color",
                                          SIT_CSS_PROPERTY_OUTLINE_COLOR,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_OUTLINE,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());

  sit_css_style_property_register        ("background-repeat",
                                          SIT_CSS_PROPERTY_BACKGROUND_REPEAT,
                                          0,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          background_repeat_value_parse,
                                          _sit_css_background_repeat_value_new (SIT_CSS_REPEAT_STYLE_REPEAT,
                                                                                SIT_CSS_REPEAT_STYLE_REPEAT));
  sit_css_style_property_register        ("background-image",
                                          SIT_CSS_PROPERTY_BACKGROUND_IMAGE,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          background_image_value_parse,
                                          _sit_css_image_value_new (NULL));

  sit_css_style_property_register        ("background-blend-mode",
                                          SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE,
                                          0,
                                          SIT_CSS_AFFECTS_BACKGROUND,
                                          blend_mode_value_parse,
                                          _sit_css_blend_mode_value_new (GSK_BLEND_MODE_DEFAULT));

  sit_css_style_property_register        ("border-image-source",
                                          SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_BORDER,
                                          css_image_value_parse,
                                          _sit_css_image_value_new (NULL));
  sit_css_style_property_register        ("border-image-repeat",
                                          SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          border_image_repeat_parse,
                                          _sit_css_border_repeat_value_new (SIT_CSS_REPEAT_STYLE_STRETCH,
                                                                            SIT_CSS_REPEAT_STYLE_STRETCH));

  sit_css_style_property_register        ("border-image-slice",
                                          SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          border_image_slice_parse,
                                          _sit_css_border_value_new (sit_css_number_value_new (100, SIT_CSS_PERCENT),
                                                                     sit_css_number_value_new (100, SIT_CSS_PERCENT),
                                                                     sit_css_number_value_new (100, SIT_CSS_PERCENT),
                                                                     sit_css_number_value_new (100, SIT_CSS_PERCENT)));
  sit_css_style_property_register        ("border-image-width",
                                          SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH,
                                          0,
                                          SIT_CSS_AFFECTS_BORDER,
                                          border_image_width_parse,
                                          _sit_css_border_value_new (sit_css_number_value_new (1, SIT_CSS_NUMBER),
                                                                     sit_css_number_value_new (1, SIT_CSS_NUMBER),
                                                                     sit_css_number_value_new (1, SIT_CSS_NUMBER),
                                                                     sit_css_number_value_new (1, SIT_CSS_NUMBER)));

  sit_css_style_property_register        ("-gtk-icon-source",
                                          SIT_CSS_PROPERTY_ICON_SOURCE,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_ICON_TEXTURE,
                                          css_image_value_parse,
                                          _sit_css_image_value_new (NULL));
  sit_css_style_property_register        ("-gtk-icon-size",
                                          SIT_CSS_PROPERTY_ICON_SIZE,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE | SIT_CSS_AFFECTS_ICON_SIZE,
                                          icon_size_parse,
                                          sit_css_number_value_new (16, SIT_CSS_PX));
  sit_css_style_property_register        ("-gtk-icon-shadow",
                                          SIT_CSS_PROPERTY_ICON_SHADOW,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_ICON_REDRAW,
                                          shadow_value_parse,
                                          sit_css_shadow_value_new_none ());
  sit_css_style_property_register        ("-gtk-icon-style",
                                          SIT_CSS_PROPERTY_ICON_STYLE,
                                          SIT_STYLE_PROPERTY_INHERIT,
                                          SIT_CSS_AFFECTS_ICON_TEXTURE,
                                          icon_style_parse,
                                          _sit_css_icon_style_value_new (SIT_CSS_ICON_STYLE_REQUESTED));
  sit_css_style_property_register        ("-gtk-icon-transform",
                                          SIT_CSS_PROPERTY_ICON_TRANSFORM,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_CONTENT,
                                          transform_value_parse,
                                          _sit_css_transform_value_new_none ());
  sit_css_style_property_register        ("-gtk-icon-filter",
                                          SIT_CSS_PROPERTY_ICON_FILTER,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_CONTENT,
                                          filter_value_parse,
                                          sit_css_filter_value_new_none ());
  sit_css_style_property_register        ("-gtk-icon-weight",
                                          SIT_CSS_PROPERTY_ICON_WEIGHT,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC,
                                          icon_weight_parse,
                                          sit_css_number_value_new (PANGO_WEIGHT_NORMAL, SIT_CSS_NUMBER));
  sit_css_style_property_register        ("border-spacing",
                                          SIT_CSS_PROPERTY_BORDER_SPACING,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          border_spacing_value_parse,
                                          _sit_css_position_value_new (sit_css_number_value_new (0, SIT_CSS_PX),
                                                                       sit_css_number_value_new (0, SIT_CSS_PX)));

  sit_css_style_property_register        ("transform",
                                          SIT_CSS_PROPERTY_TRANSFORM,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TRANSFORM,
                                          transform_value_parse,
                                          _sit_css_transform_value_new_none ());
  sit_css_style_property_register        ("transform-origin",
                                          SIT_CSS_PROPERTY_TRANSFORM_ORIGIN,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TRANSFORM,
                                          transform_origin_parse,
                                          _sit_css_position_value_new (sit_css_number_value_new (50, SIT_CSS_PERCENT),
                                                                       sit_css_number_value_new (50, SIT_CSS_PERCENT)));
  sit_css_style_property_register        ("min-width",
                                          SIT_CSS_PROPERTY_MIN_WIDTH,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          minmax_parse,
                                          sit_css_number_value_new (0, SIT_CSS_PX));
  sit_css_style_property_register        ("min-height",
                                          SIT_CSS_PROPERTY_MIN_HEIGHT,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_SIZE,
                                          minmax_parse,
                                          sit_css_number_value_new (0, SIT_CSS_PX));

  sit_css_style_property_register        ("transition-property",
                                          SIT_CSS_PROPERTY_TRANSITION_PROPERTY,
                                          0,
                                          0,
                                          transition_property_parse,
                                          _sit_css_ident_value_new ("all"));
  sit_css_style_property_register        ("transition-duration",
                                          SIT_CSS_PROPERTY_TRANSITION_DURATION,
                                          0,
                                          0,
                                          transition_time_parse,
                                          sit_css_number_value_new (0, SIT_CSS_S));
  sit_css_style_property_register        ("transition-timing-function",
                                          SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION,
                                          0,
                                          0,
                                          transition_timing_function_parse,
                                          _sit_css_ease_value_new_cubic_bezier (0.25, 0.1, 0.25, 1.0));
  sit_css_style_property_register        ("transition-delay",
                                          SIT_CSS_PROPERTY_TRANSITION_DELAY,
                                          0,
                                          0,
                                          transition_time_parse,
                                          sit_css_number_value_new (0, SIT_CSS_S));

  sit_css_style_property_register        ("animation-name",
                                          SIT_CSS_PROPERTY_ANIMATION_NAME,
                                          0,
                                          0,
                                          transition_property_parse,
                                          _sit_css_ident_value_new ("none"));
  sit_css_style_property_register        ("animation-duration",
                                          SIT_CSS_PROPERTY_ANIMATION_DURATION,
                                          0,
                                          0,
                                          transition_time_parse,
                                          sit_css_number_value_new (0, SIT_CSS_S));
  sit_css_style_property_register        ("animation-timing-function",
                                          SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION,
                                          0,
                                          0,
                                          transition_timing_function_parse,
                                          _sit_css_ease_value_new_cubic_bezier (0.25, 0.1, 0.25, 1.0));
  sit_css_style_property_register        ("animation-iteration-count",
                                          SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT,
                                          0,
                                          0,
                                          iteration_count_parse,
                                          sit_css_number_value_new (1, SIT_CSS_NUMBER));
  sit_css_style_property_register        ("animation-direction",
                                          SIT_CSS_PROPERTY_ANIMATION_DIRECTION,
                                          0,
                                          0,
                                          parse_css_direction,
                                          _sit_css_direction_value_new (SIT_CSS_DIRECTION_NORMAL));
  sit_css_style_property_register        ("animation-play-state",
                                          SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE,
                                          0,
                                          0,
                                          parse_css_play_state,
                                          _sit_css_play_state_value_new (SIT_CSS_PLAY_STATE_RUNNING));
  sit_css_style_property_register        ("animation-delay",
                                          SIT_CSS_PROPERTY_ANIMATION_DELAY,
                                          0,
                                          0,
                                          transition_time_parse,
                                          sit_css_number_value_new (0, SIT_CSS_S));
  sit_css_style_property_register        ("animation-fill-mode",
                                          SIT_CSS_PROPERTY_ANIMATION_FILL_MODE,
                                          0,
                                          0,
                                          parse_css_fill_mode,
                                          _sit_css_fill_mode_value_new (SIT_CSS_FILL_NONE));

  sit_css_style_property_register        ("opacity",
                                          SIT_CSS_PROPERTY_OPACITY,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_POSTEFFECT,
                                          opacity_parse,
                                          sit_css_number_value_new (1, SIT_CSS_NUMBER));
  sit_css_style_property_register        ("backdrop-filter",
                                          SIT_CSS_PROPERTY_BACKDROP_FILTER,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_POSTEFFECT,
                                          filter_value_parse,
                                          sit_css_filter_value_new_none ());
  sit_css_style_property_register        ("filter",
                                          SIT_CSS_PROPERTY_FILTER,
                                          SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_POSTEFFECT,
                                          filter_value_parse,
                                          sit_css_filter_value_new_none ());

  sit_css_style_property_register        ("caret-color",
                                          SIT_CSS_PROPERTY_CARET_COLOR,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_CONTENT,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("-gtk-secondary-caret-color",
                                          SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_CONTENT,
                                          color_parse,
                                          sit_css_color_value_new_current_color ());
  sit_css_style_property_register        ("font-feature-settings",
                                          SIT_CSS_PROPERTY_FONT_FEATURE_SETTINGS,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_font_feature_settings,
                                          sit_css_font_features_value_new_default ());
  sit_css_style_property_register        ("font-variation-settings",
                                          SIT_CSS_PROPERTY_FONT_VARIATION_SETTINGS,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_font_variation_settings,
                                          sit_css_font_variations_value_new_default ());
  sit_css_style_property_register        ("line-height",
                                          SIT_CSS_PROPERTY_LINE_HEIGHT,
                                          SIT_STYLE_PROPERTY_INHERIT | SIT_STYLE_PROPERTY_ANIMATED,
                                          SIT_CSS_AFFECTS_TEXT_ATTRS | SIT_CSS_AFFECTS_TEXT_SIZE,
                                          parse_line_height,
                                          sit_css_value_ref (sit_css_line_height_value_get_default ()));
}
