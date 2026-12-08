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

#include "sitcsspositionvalueprivate.h"

#include "sitcssnumbervalueprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  SitCssValue *x;
  SitCssValue *y;
};

static void
sit_css_value_position_free (SitCssValue *value)
{
  sit_css_value_unref (value->x);
  sit_css_value_unref (value->y);
  g_free (value);
}

static SitCssValue *
sit_css_value_position_compute (SitCssValue          *position,
                                guint                 property_id,
                                SitCssComputeContext *context)
{
  SitCssValue *x, *y;

  x = sit_css_value_compute (position->x, property_id, context);
  y = sit_css_value_compute (position->y, property_id, context);
  if (x == position->x && y == position->y)
    {
      sit_css_value_unref (x);
      sit_css_value_unref (y);
      return sit_css_value_ref (position);
    }

  return _sit_css_position_value_new (x, y);
}

static gboolean
sit_css_value_position_equal (const SitCssValue *position1,
                              const SitCssValue *position2)
{
  return sit_css_value_equal (position1->x, position2->x)
      && sit_css_value_equal (position1->y, position2->y);
}

static SitCssValue *
sit_css_value_position_transition (SitCssValue *start,
                                   SitCssValue *end,
                                   guint        property_id,
                                   double       progress)
{
  SitCssValue *x, *y;

  x = sit_css_value_transition (start->x, end->x, property_id, progress);
  if (x == NULL)
    return NULL;
  y = sit_css_value_transition (start->y, end->y, property_id, progress);
  if (y == NULL)
    {
      sit_css_value_unref (x);
      return NULL;
    }

  return _sit_css_position_value_new (x, y);
}

static void
sit_css_value_position_print (const SitCssValue *position,
                              GString           *string)
{
  struct {
    const char *x_name;
    const char *y_name;
    SitCssValue *number;
  } values[] = { 
    { "left",   "top",    sit_css_number_value_new (0, SIT_CSS_PERCENT) },
    { "right",  "bottom", sit_css_number_value_new (100, SIT_CSS_PERCENT) }
  };
  SitCssValue *center = sit_css_number_value_new (50, SIT_CSS_PERCENT);
  guint i;

  if (sit_css_value_equal (position->x, center))
    {
      if (sit_css_value_equal (position->y, center))
        {
          g_string_append (string, "center");
          goto done;
        }
    }
  else
    {
      for (i = 0; i < G_N_ELEMENTS (values); i++)
        {
          if (sit_css_value_equal (position->x, values[i].number))
            {
              g_string_append (string, values[i].x_name);
              break;
            }
        }
      if (i == G_N_ELEMENTS (values))
        sit_css_value_print (position->x, string);

      if (sit_css_value_equal (position->y, center))
        goto done;

      g_string_append_c (string, ' ');
    }

  for (i = 0; i < G_N_ELEMENTS (values); i++)
    {
      if (sit_css_value_equal (position->y, values[i].number))
        {
          g_string_append (string, values[i].y_name);
          goto done;
        }
    }
  if (i == G_N_ELEMENTS (values))
    {
      if (sit_css_value_equal (position->x, center))
        g_string_append (string, "center ");
      sit_css_value_print (position->y, string);
    }

done:
  for (i = 0; i < G_N_ELEMENTS (values); i++)
    sit_css_value_unref (values[i].number);
  sit_css_value_unref (center);
}

static const SitCssValueClass SIT_CSS_VALUE_POSITION = {
  "SitCssPositionValue",
  sit_css_value_position_free,
  sit_css_value_position_compute,
  NULL,
  sit_css_value_position_equal,
  sit_css_value_position_transition,
  NULL,
  NULL,
  sit_css_value_position_print
};

SitCssValue *
_sit_css_position_value_new (SitCssValue *x,
                             SitCssValue *y)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_POSITION);
  result->x = x;
  result->y = y;
  result->is_computed = sit_css_value_is_computed (x) &&
                        sit_css_value_is_computed (y);

  return result;
}

static SitCssValue *
position_value_parse (SitCssParser *parser, gboolean try)
{
  static const struct {
    const char *name;
    guint       percentage;
    gboolean    horizontal;
    gboolean    swap;
  } names[] = {
    { "left",     0, TRUE,  FALSE },
    { "right",  100, TRUE,  FALSE },
    { "center",  50, TRUE,  TRUE  },
    { "top",      0, FALSE, FALSE },
    { "bottom", 100, FALSE, FALSE  },
  };
  SitCssValue *x = NULL, *y = NULL;
  gboolean swap = FALSE;
  guint i;

  for (i = 0; i < G_N_ELEMENTS (names); i++)
    {
      if (sit_css_parser_try_ident (parser, names[i].name))
        {
          if (names[i].horizontal)
	    x = sit_css_number_value_new (names[i].percentage, SIT_CSS_PERCENT);
          else
	    y = sit_css_number_value_new (names[i].percentage, SIT_CSS_PERCENT);
          swap = names[i].swap;
          break;
        }
    }
  if (i == G_N_ELEMENTS (names))
    {
      if (sit_css_number_value_can_parse (parser))
        {
          x = sit_css_number_value_parse (parser,
                                          SIT_CSS_PARSE_PERCENT
                                          | SIT_CSS_PARSE_LENGTH);

          if (x == NULL)
            return NULL;
        }
      else
        {
          if (!try)
            sit_css_parser_error_syntax (parser, "Unrecognized position value");
          return NULL;
        }
    }

  for (i = 0; i < G_N_ELEMENTS (names); i++)
    {
      if (!swap && !names[i].swap)
        {
          if (names[i].horizontal && x != NULL)
            continue;
          if (!names[i].horizontal && y != NULL)
            continue;
        }

      if (sit_css_parser_try_ident (parser, names[i].name))
        {
          if (x)
            {
              if (names[i].horizontal && !names[i].swap)
                {
                  y = x;
	          x = sit_css_number_value_new (names[i].percentage, SIT_CSS_PERCENT);
                }
              else
                {
	          y = sit_css_number_value_new (names[i].percentage, SIT_CSS_PERCENT);
                }
            }
          else
            {
              g_assert (names[i].horizontal || names[i].swap);
	      x = sit_css_number_value_new (names[i].percentage, SIT_CSS_PERCENT);
            }
          break;
        }
    }

  if (i == G_N_ELEMENTS (names))
    {
      if (sit_css_number_value_can_parse (parser))
        {
          if (y != NULL)
            {
              if (!try)
                sit_css_parser_error_syntax (parser, "Invalid combination of values");
              sit_css_value_unref (y);
              return NULL;
            }
          y = sit_css_number_value_parse (parser,
                                          SIT_CSS_PARSE_PERCENT
                                          | SIT_CSS_PARSE_LENGTH);
          if (y == NULL)
            {
              sit_css_value_unref (x);
	      return NULL;
            }
        }
      else
        {
          if (y)
            x = sit_css_number_value_new (50, SIT_CSS_PERCENT);
          else
            y = sit_css_number_value_new (50, SIT_CSS_PERCENT);
        }
    }

  return _sit_css_position_value_new (x, y);
}

SitCssValue *
_sit_css_position_value_parse (SitCssParser *parser)
{
  return position_value_parse (parser, FALSE);
}

SitCssValue *
_sit_css_position_value_try_parse (SitCssParser *parser)
{
  return position_value_parse (parser, TRUE);
}

SitCssValue *
sit_css_position_value_parse_spacing (SitCssParser *parser)
{
  SitCssValue *x, *y;

  x = sit_css_number_value_parse (parser, SIT_CSS_PARSE_LENGTH | SIT_CSS_POSITIVE_ONLY);
  if (x == NULL)
    return NULL;

  if (sit_css_number_value_can_parse (parser))
    {
      y = sit_css_number_value_parse (parser, SIT_CSS_PARSE_LENGTH | SIT_CSS_POSITIVE_ONLY);
      if (y == NULL)
        {
          sit_css_value_unref (x);
          return NULL;
        }
    }
  else
    {
      y = sit_css_value_ref (x);
    }

  return _sit_css_position_value_new (x, y);
}

double
_sit_css_position_value_get_x (const SitCssValue *position,
                               double             one_hundred_percent)
{
  g_return_val_if_fail (position != NULL, 0.0);
  g_return_val_if_fail (position->class == &SIT_CSS_VALUE_POSITION, 0.0);

  return sit_css_number_value_get (position->x, one_hundred_percent);
}

double
_sit_css_position_value_get_y (const SitCssValue *position,
                               double             one_hundred_percent)
{
  g_return_val_if_fail (position != NULL, 0.0);
  g_return_val_if_fail (position->class == &SIT_CSS_VALUE_POSITION, 0.0);

  return sit_css_number_value_get (position->y, one_hundred_percent);
}

