/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#include "sitcssdimensionvalueprivate.h"

SitCssValue *
sit_css_dimension_value_parse (SitCssParser           *parser,
                               SitCssNumberParseFlags  flags)
{
  static const struct {
    const char *name;
    SitCssUnit unit;
    SitCssNumberParseFlags required_flags;
  } units[] = {
    { "px",   SIT_CSS_PX,      SIT_CSS_PARSE_LENGTH },
    { "pt",   SIT_CSS_PT,      SIT_CSS_PARSE_LENGTH },
    { "em",   SIT_CSS_EM,      SIT_CSS_PARSE_LENGTH },
    { "ex",   SIT_CSS_EX,      SIT_CSS_PARSE_LENGTH },
    { "rem",  SIT_CSS_REM,     SIT_CSS_PARSE_LENGTH },
    { "pc",   SIT_CSS_PC,      SIT_CSS_PARSE_LENGTH },
    { "in",   SIT_CSS_IN,      SIT_CSS_PARSE_LENGTH },
    { "cm",   SIT_CSS_CM,      SIT_CSS_PARSE_LENGTH },
    { "mm",   SIT_CSS_MM,      SIT_CSS_PARSE_LENGTH },
    { "rad",  SIT_CSS_RAD,     SIT_CSS_PARSE_ANGLE  },
    { "deg",  SIT_CSS_DEG,     SIT_CSS_PARSE_ANGLE  },
    { "grad", SIT_CSS_GRAD,    SIT_CSS_PARSE_ANGLE  },
    { "turn", SIT_CSS_TURN,    SIT_CSS_PARSE_ANGLE  },
    { "s",    SIT_CSS_S,       SIT_CSS_PARSE_TIME   },
    { "ms",   SIT_CSS_MS,      SIT_CSS_PARSE_TIME   }
  };
  const SitCssToken *token;
  SitCssValue *result;
  SitCssUnit unit;
  double number;

  token = sit_css_parser_get_token (parser);

  /* Handle percentages first */
  if (sit_css_token_is (token, SIT_CSS_TOKEN_PERCENTAGE))
    {
      if (!(flags & SIT_CSS_PARSE_PERCENT))
        {
          sit_css_parser_error_value (parser, "Percentages are not allowed here");
          return NULL;
        }
      number = token->number.number;
      unit = SIT_CSS_PERCENT;
    }
  else if (sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_INTEGER) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_INTEGER) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_NUMBER) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_NUMBER))
    {
      number = token->number.number;
      if (number == 0.0)
        {
          if (flags & SIT_CSS_PARSE_NUMBER)
            unit = SIT_CSS_NUMBER;
          else if (flags & SIT_CSS_PARSE_LENGTH)
            unit = SIT_CSS_PX;
          else if (flags & SIT_CSS_PARSE_ANGLE)
            unit = SIT_CSS_DEG;
          else if (flags & SIT_CSS_PARSE_TIME)
            unit = SIT_CSS_S;
          else
            unit = SIT_CSS_PERCENT;
        }
      else if (flags & SIT_CSS_PARSE_NUMBER)
        {
          unit = SIT_CSS_NUMBER;
        }
      else
        {
          sit_css_parser_error_syntax (parser, "Unit is missing.");
          return NULL;
        }
    }
  else if (sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_DIMENSION) ||
           sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_DIMENSION))
    {
      guint i;

      for (i = 0; i < G_N_ELEMENTS (units); i++)
        {
          if (flags & units[i].required_flags &&
              g_ascii_strcasecmp (token->dimension.dimension, units[i].name) == 0)
            break;
        }

      if (i >= G_N_ELEMENTS (units))
        {
          sit_css_parser_error_syntax (parser, "'%s' is not a valid unit", token->dimension.dimension);
          return NULL;
        }

      unit = units[i].unit;
      number = token->dimension.value;
    }
  else
    {
      sit_css_parser_error_syntax (parser, "Expected a number");
      return NULL;
    }

  if (flags & SIT_CSS_POSITIVE_ONLY &&
      number < 0)
    {
      sit_css_parser_error_value (parser, "Negative values are not allowed");
      return NULL;
    }

  result = sit_css_dimension_value_new (number, unit);
  sit_css_parser_consume_token (parser);

  return result;
}
