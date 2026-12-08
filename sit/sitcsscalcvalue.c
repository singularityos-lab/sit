/* GTK - The GIMP Toolkit
 * Copyright © 2016 Benjamin Otte <otte@gnome.org>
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

#include "sitcsscalcvalueprivate.h"

#include <string.h>

SitCssValue * sit_css_calc_value_parse_sum (SitCssParser             *parser,
                                            SitCssNumberParseFlags    flags,
                                            SitCssNumberParseContext *ctx);

static SitCssValue *
sit_css_calc_value_parse_value (SitCssParser             *parser,
                                SitCssNumberParseFlags    flags,
                                SitCssNumberParseContext *ctx)
{
  if (sit_css_parser_has_token (parser, SIT_CSS_TOKEN_OPEN_PARENS))
    {
      SitCssValue *result;

      sit_css_parser_start_block (parser);

      result = sit_css_calc_value_parse_sum (parser, flags, ctx);
      if (result == NULL)
        {
          sit_css_parser_end_block (parser);
          return NULL;
        }

      if (!sit_css_parser_has_token (parser, SIT_CSS_TOKEN_EOF))
        {
          SitCssLocation start = *sit_css_parser_get_start_location (parser);
          sit_css_parser_skip_until (parser, SIT_CSS_TOKEN_EOF);
          sit_css_parser_error (parser,
                                SIT_CSS_PARSER_ERROR_SYNTAX,
                                &start,
                                sit_css_parser_get_start_location (parser),
                                "Expected closing ')' in calc() subterm");
          sit_css_value_unref (result);
          sit_css_parser_end_block (parser);
          return NULL;
        }

      sit_css_parser_end_block (parser);

      return result;
    }

  return sit_css_number_value_parse_with_context (parser, flags, ctx);
}

static gboolean
is_number (SitCssValue *value)
{
  return sit_css_number_value_get_dimension (value) == SIT_CSS_DIMENSION_NUMBER
      && !sit_css_number_value_has_percent (value);
}

static SitCssValue *
sit_css_calc_value_parse_product (SitCssParser             *parser,
                                  SitCssNumberParseFlags    flags,
                                  SitCssNumberParseContext *ctx)
{
  SitCssValue *result, *value, *temp;
  SitCssNumberParseFlags actual_flags;
  SitCssLocation start;

  actual_flags = flags | SIT_CSS_PARSE_NUMBER;
  sit_css_parser_get_token (parser);
  start = *sit_css_parser_get_start_location (parser);
  result = sit_css_calc_value_parse_value (parser, actual_flags, ctx);
  if (result == NULL)
    return NULL;

  while (TRUE)
    {
      if (actual_flags != SIT_CSS_PARSE_NUMBER && !is_number (result))
        actual_flags = SIT_CSS_PARSE_NUMBER;

      if (sit_css_parser_try_delim (parser, '*'))
        {
          value = sit_css_calc_value_parse_product (parser, actual_flags, ctx);
          if (value == NULL)
            goto fail;
          if (is_number (value))
            temp = sit_css_number_value_multiply (result, sit_css_number_value_get (value, 100));
          else
            temp = sit_css_number_value_multiply (value, sit_css_number_value_get (result, 100));
          sit_css_value_unref (value);
          sit_css_value_unref (result);
          result = temp;
        }
      else if (sit_css_parser_try_delim (parser, '/'))
        {
          value = sit_css_calc_value_parse_product (parser, SIT_CSS_PARSE_NUMBER, ctx);
          if (value == NULL)
            goto fail;
          temp = sit_css_number_value_multiply (result, 1.0 / sit_css_number_value_get (value, 100));
          sit_css_value_unref (value);
          sit_css_value_unref (result);
          result = temp;
        }
      else
        {
          break;
        }
    }

  if (is_number (result) && !(flags & SIT_CSS_PARSE_NUMBER))
    {
      sit_css_parser_error (parser,
                            SIT_CSS_PARSER_ERROR_SYNTAX,
                            &start,
                            sit_css_parser_get_start_location (parser),
                            "calc() product term has no units");
      goto fail;
    }

  return result;

fail:
  sit_css_value_unref (result);
  return NULL;
}

SitCssValue *
sit_css_calc_value_parse_sum (SitCssParser             *parser,
                              SitCssNumberParseFlags    flags,
                              SitCssNumberParseContext *ctx)
{
  SitCssValue *result;

  result = sit_css_calc_value_parse_product (parser, flags, ctx);
  if (result == NULL)
    return NULL;

  while (TRUE)
    {
      SitCssValue *next, *temp;

      if (sit_css_parser_try_delim (parser, '+'))
        {
          next = sit_css_calc_value_parse_product (parser, flags, ctx);
          if (next == NULL)
            goto fail;
        }
      else if (sit_css_parser_try_delim (parser, '-'))
        {
          temp = sit_css_calc_value_parse_product (parser, flags, ctx);
          if (temp == NULL)
            goto fail;
          next = sit_css_number_value_multiply (temp, -1);
          sit_css_value_unref (temp);
        }
      else
        {
          if (sit_css_parser_has_token (parser, SIT_CSS_TOKEN_SIGNED_INTEGER) ||
              sit_css_parser_has_token (parser, SIT_CSS_TOKEN_SIGNED_NUMBER) ||
              sit_css_parser_has_token (parser, SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION) ||
              sit_css_parser_has_token (parser, SIT_CSS_TOKEN_SIGNED_DIMENSION))
            {
              sit_css_parser_error_syntax (parser, "Unexpected signed number, did you forget a space between sign and number?");
              sit_css_parser_consume_token (parser);
            }
          break;
        }

      temp = sit_css_number_value_add (result, next);
      sit_css_value_unref (result);
      sit_css_value_unref (next);
      result = temp;
    }

  return result;

fail:
  sit_css_value_unref (result);
  return NULL;
}

typedef struct
{
  SitCssNumberParseFlags flags;
  SitCssNumberParseContext *ctx;
  SitCssValue *value;
} ParseCalcData;

static guint
sit_css_calc_value_parse_arg (SitCssParser *parser,
                              guint         arg,
                              gpointer      data_)
{
  ParseCalcData *data = data_;

  data->value = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);
  if (data->value == NULL)
    return 0;

  return 1;
}

SitCssValue *
sit_css_calc_value_parse (SitCssParser             *parser,
                          SitCssNumberParseFlags    flags,
                          SitCssNumberParseContext *ctx)
{
  ParseCalcData data;

  /* This can only be handled at compute time, we allow '-' after all */
  data.flags = flags & ~SIT_CSS_POSITIVE_ONLY;
  data.value = NULL;
  data.ctx = ctx;

  if (!sit_css_parser_has_function (parser, "calc"))
    {
      sit_css_parser_error_syntax (parser, "Expected 'calc('");
      return NULL;
    }

  if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_calc_value_parse_arg, &data))
    return NULL;

  return data.value;
}

typedef struct
{
  SitCssNumberParseFlags flags;
  SitCssNumberParseContext *ctx;
  GPtrArray *values;
} ParseArgnData;

static guint
sit_css_argn_value_parse_arg (SitCssParser *parser,
                              guint         arg,
                              gpointer      data_)
{
  ParseArgnData *data = data_;
  SitCssValue *value;

  value = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);
  if (value == NULL)
    return 0;

  g_ptr_array_add (data->values, value);

  return 1;
}

typedef struct
{
  SitCssNumberParseFlags flags;
  SitCssNumberParseContext *ctx;
  SitCssValue *values[3];
} ParseClampData;

static guint
sit_css_clamp_value_parse_arg (SitCssParser *parser,
                               guint         arg,
                               gpointer      data_)
{
  ParseClampData *data = data_;

  if ((arg == 0 || arg == 2))
    {
      if (sit_css_parser_try_ident (parser, "none"))
        {
          data->values[arg] = NULL;
          return 1;
        }
    }

  data->values[arg] = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);
  if (data->values[arg] == NULL)
    return 0;

  return 1;
}

SitCssValue *
sit_css_clamp_value_parse (SitCssParser             *parser,
                           SitCssNumberParseFlags    flags,
                           SitCssNumberParseContext *ctx,
                           guint                     type)
{
  ParseClampData data;
  SitCssValue *result = NULL;

  if (!sit_css_parser_has_function (parser, "clamp"))
    {
      sit_css_parser_error_syntax (parser, "Expected 'clamp('");
      return NULL;
    }

  /* This can only be handled at compute time, we allow '-' after all */
  data.flags = flags & ~SIT_CSS_POSITIVE_ONLY;
  data.ctx = ctx;
  data.values[0] = NULL;
  data.values[1] = NULL;
  data.values[2] = NULL;

  if (sit_css_parser_consume_function (parser, 3, 3, sit_css_clamp_value_parse_arg, &data))
    {
      SitCssDimension dim = sit_css_number_value_get_dimension (data.values[1]);
      if ((data.values[0] && sit_css_number_value_get_dimension (data.values[0]) != dim) ||
          (data.values[2] && sit_css_number_value_get_dimension (data.values[2]) != dim))
        sit_css_parser_error_syntax (parser, "Inconsistent types in 'clamp('");
      else
        result = sit_css_math_value_new (type, 0, data.values, 3);
    }

  if (result == NULL)
    {
      g_clear_pointer (&data.values[0], sit_css_value_unref);
      g_clear_pointer (&data.values[1], sit_css_value_unref);
      g_clear_pointer (&data.values[2], sit_css_value_unref);
    }

  return result;
}

typedef struct {
  SitCssNumberParseFlags flags;
  SitCssNumberParseContext *ctx;
  guint mode;
  gboolean has_mode;
  SitCssValue *values[2];
} ParseRoundData;

static guint
sit_css_round_value_parse_arg (SitCssParser *parser,
                               guint         arg,
                               gpointer      data_)
{
  ParseRoundData *data = data_;

  if (arg == 0)
    {
      const char *modes[] = { "nearest", "up", "down", "to-zero" };

      for (guint i = 0; i < G_N_ELEMENTS (modes); i++)
        {
          if (sit_css_parser_try_ident (parser, modes[i]))
            {
              data->mode = i;
              data->has_mode = TRUE;
              return 1;
            }
        }

      data->values[0] = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);
      if (data->values[0] == NULL)
        return 0;
    }
  else if (arg == 1)
    {
      SitCssValue *value = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);

      if (value == NULL)
        return 0;

      if (data->has_mode)
        data->values[0] = value;
      else
        data->values[1] = value;
    }
  else
    {
      if (!data->has_mode)
        {
          sit_css_parser_error_syntax (parser, "Too many argument for 'round'");
          return 0;
        }

      data->values[1] = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);

      if (data->values[1] == NULL)
        return 0;
    }

  return 1;
}

SitCssValue *
sit_css_round_value_parse (SitCssParser             *parser,
                           SitCssNumberParseFlags    flags,
                           SitCssNumberParseContext *ctx,
                           guint                     type)
{
  ParseRoundData data;
  SitCssValue *result = NULL;

  if (!sit_css_parser_has_function (parser, "round"))
    {
      sit_css_parser_error_syntax (parser, "Expected 'round('");
      return NULL;
    }

  data.flags = flags & ~SIT_CSS_POSITIVE_ONLY;
  data.ctx = ctx;
  data.mode = ROUND_NEAREST;
  data.has_mode = FALSE;
  data.values[0] = NULL;
  data.values[1] = NULL;

  if (sit_css_parser_consume_function (parser, 1, 3, sit_css_round_value_parse_arg, &data) &&
      data.values[0] != NULL)
    {
      if (data.values[1] != NULL &&
          sit_css_number_value_get_dimension (data.values[0]) !=
          sit_css_number_value_get_dimension (data.values[1]))
        sit_css_parser_error_syntax (parser, "Inconsistent types in 'round('");
      else if (data.values[1] == NULL &&
               sit_css_number_value_get_dimension (data.values[0]) != SIT_CSS_DIMENSION_NUMBER)
        sit_css_parser_error_syntax (parser, "Can't omit second argument to 'round(' here");
      else
        result = sit_css_math_value_new (type, data.mode, data.values, data.values[1] != NULL ? 2 : 1);
    }

  if (result == NULL)
    {
      g_clear_pointer (&data.values[0], sit_css_value_unref);
      g_clear_pointer (&data.values[1], sit_css_value_unref);
    }

  return result;
}

typedef struct {
  SitCssNumberParseFlags flags;
  SitCssNumberParseContext *ctx;
  SitCssValue *values[2];
} ParseArg2Data;

static guint
sit_css_arg2_value_parse_arg (SitCssParser *parser,
                              guint         arg,
                              gpointer      data_)
{
  ParseArg2Data *data = data_;

  data->values[arg] = sit_css_calc_value_parse_sum (parser, data->flags, data->ctx);
  if (data->values[arg] == NULL)
    return 0;

  return 1;
}

SitCssValue *
sit_css_arg2_value_parse (SitCssParser             *parser,
                          SitCssNumberParseFlags    flags,
                          SitCssNumberParseContext *ctx,
                          guint                     min_args,
                          guint                     max_args,
                          const char               *function,
                          guint                     type)
{
  ParseArg2Data data;
  SitCssValue *result = NULL;

  g_assert (1 <= min_args && min_args <= max_args && max_args <= 2);

  if (!sit_css_parser_has_function (parser, function))
    {
      sit_css_parser_error_syntax (parser, "Expected '%s('", function);
      return NULL;
    }

  data.flags = flags & ~SIT_CSS_POSITIVE_ONLY;
  data.ctx = ctx;
  data.values[0] = NULL;
  data.values[1] = NULL;

  if (sit_css_parser_consume_function (parser, min_args, max_args, sit_css_arg2_value_parse_arg, &data))
    {
      if (data.values[1] != NULL &&
          sit_css_number_value_get_dimension (data.values[0]) !=
          sit_css_number_value_get_dimension (data.values[1]))
        sit_css_parser_error_syntax (parser, "Inconsistent types in '%s('", function);
      else
        result = sit_css_math_value_new (type, 0, data.values, data.values[1] != NULL ? 2 : 1);
    }

  if (result == NULL)
    {
      g_clear_pointer (&data.values[0], sit_css_value_unref);
      g_clear_pointer (&data.values[1], sit_css_value_unref);
    }

  return result;
}

SitCssValue *
sit_css_argn_value_parse (SitCssParser             *parser,
                          SitCssNumberParseFlags    flags,
                          SitCssNumberParseContext *ctx,
                          const char               *function,
                          guint                     type)
{
  ParseArgnData data;
  SitCssValue *result = NULL;

  if (!sit_css_parser_has_function (parser, function))
    {
      sit_css_parser_error_syntax (parser, "Expected '%s('", function);
      return NULL;
    }

  /* This can only be handled at compute time, we allow '-' after all */
  data.flags = flags & ~SIT_CSS_POSITIVE_ONLY;
  data.values = g_ptr_array_new ();
  data.ctx = ctx;

  if (sit_css_parser_consume_function (parser, 1, G_MAXUINT, sit_css_argn_value_parse_arg, &data))
    {
      SitCssValue *val = (SitCssValue *) g_ptr_array_index (data.values, 0);
      SitCssDimension dim = sit_css_number_value_get_dimension (val);
      guint i;
      for (i = 1; i < data.values->len; i++)
        {
          val = (SitCssValue *) g_ptr_array_index (data.values, i);
          if (sit_css_number_value_get_dimension (val) != dim)
            break;
        }
      if (i < data.values->len)
        sit_css_parser_error_syntax (parser, "Inconsistent types in '%s('", function);
      else
        result = sit_css_math_value_new (type, 0, (SitCssValue **)data.values->pdata, data.values->len);
    }

  if (result == NULL)
    {
      for (guint i = 0; i < data.values->len; i++)
        sit_css_value_unref ((SitCssValue *)g_ptr_array_index (data.values, i));
    }

  g_ptr_array_unref (data.values);

  return result;
}
