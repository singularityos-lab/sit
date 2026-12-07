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

#include "sitcsscornervalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssdimensionvalueprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  SitCssValue *x;
  SitCssValue *y;
};

static void
sit_css_value_corner_free (SitCssValue *value)
{
  sit_css_value_unref (value->x);
  sit_css_value_unref (value->y);

  g_free (value);
}

static SitCssValue *
sit_css_value_corner_compute (SitCssValue          *corner,
                              guint                 property_id,
                              SitCssComputeContext *context)
{
  SitCssValue *x, *y;

  x = sit_css_value_compute (corner->x, property_id, context);
  y = sit_css_value_compute (corner->y, property_id, context);
  if (x == corner->x && y == corner->y)
    {
      sit_css_value_unref (x);
      sit_css_value_unref (y);
      return sit_css_value_ref (corner);
    }

  return _sit_css_corner_value_new (x, y);
}

static gboolean
sit_css_value_corner_equal (const SitCssValue *corner1,
                            const SitCssValue *corner2)
{
  return sit_css_value_equal (corner1->x, corner2->x)
      && sit_css_value_equal (corner1->y, corner2->y);
}

static SitCssValue *
sit_css_value_corner_transition (SitCssValue *start,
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

  return _sit_css_corner_value_new (x, y);
}

static void
sit_css_value_corner_print (const SitCssValue *corner,
                            GString           *string)
{
  sit_css_value_print (corner->x, string);
  if (!sit_css_value_equal (corner->x, corner->y))
    {
      g_string_append_c (string, ' ');
      sit_css_value_print (corner->y, string);
    }
}

static const SitCssValueClass SIT_CSS_VALUE_CORNER = {
  "SitCssCornerValue",
  sit_css_value_corner_free,
  sit_css_value_corner_compute,
  NULL,
  sit_css_value_corner_equal,
  sit_css_value_corner_transition,
  NULL,
  NULL,
  sit_css_value_corner_print
};

static SitCssValue corner_singletons[] = {
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
  { &SIT_CSS_VALUE_CORNER, 1, 1, 0, 0, NULL, NULL },
};

static inline void
initialize_corner_singletons (void)
{
  static gboolean initialized = FALSE;

  if (initialized)
    return;

  for (unsigned int i = 0; i < G_N_ELEMENTS (corner_singletons); i++)
    {
      corner_singletons[i].x = sit_css_dimension_value_new (i, SIT_CSS_PX);
      corner_singletons[i].y = sit_css_value_ref (corner_singletons[i].x);
    }

  initialized = TRUE;
}

SitCssValue *
_sit_css_corner_value_new (SitCssValue *x,
                           SitCssValue *y)
{
  SitCssValue *result;

  if (x == y &&
      sit_css_number_value_get_dimension (x) == SIT_CSS_DIMENSION_LENGTH)
    {
      initialize_corner_singletons ();

      for (unsigned int i = 0; i < G_N_ELEMENTS (corner_singletons); i++)
        {
          if (corner_singletons[i].x == x)
            {
              sit_css_value_unref (x);
              sit_css_value_unref (y);

              return sit_css_value_ref (&corner_singletons[i]);
            }
        }
    }

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_CORNER);
  result->x = x;
  result->y = y;

  return result;
}

SitCssValue *
_sit_css_corner_value_parse (SitCssParser *parser)
{
  SitCssValue *x, *y;

  x = sit_css_number_value_parse (parser,
                                  SIT_CSS_POSITIVE_ONLY
                                  | SIT_CSS_PARSE_PERCENT
                                  | SIT_CSS_PARSE_LENGTH);
  if (x == NULL)
    return NULL;

  if (!sit_css_number_value_can_parse (parser))
    y = sit_css_value_ref (x);
  else
    {
      y = sit_css_number_value_parse (parser,
                                      SIT_CSS_POSITIVE_ONLY
                                      | SIT_CSS_PARSE_PERCENT
                                      | SIT_CSS_PARSE_LENGTH);
      if (y == NULL)
        {
          sit_css_value_unref (x);
          return NULL;
        }
    }

  return _sit_css_corner_value_new (x, y);
}

double
_sit_css_corner_value_get_x (const SitCssValue *corner,
                             double             one_hundred_percent)
{
  g_return_val_if_fail (corner != NULL, 0.0);
  g_return_val_if_fail (corner->class == &SIT_CSS_VALUE_CORNER, 0.0);

  return sit_css_number_value_get (corner->x, one_hundred_percent);
}

double
_sit_css_corner_value_get_y (const SitCssValue *corner,
                             double             one_hundred_percent)
{
  g_return_val_if_fail (corner != NULL, 0.0);
  g_return_val_if_fail (corner->class == &SIT_CSS_VALUE_CORNER, 0.0);

  return sit_css_number_value_get (corner->y, one_hundred_percent);
}

gboolean
sit_css_corner_value_is_zero (const SitCssValue *corner)
{
  if (corner->class != &SIT_CSS_VALUE_CORNER)
    return sit_css_dimension_value_is_zero (corner);

  return sit_css_dimension_value_is_zero (corner->x) &&
         sit_css_dimension_value_is_zero (corner->y);
}

