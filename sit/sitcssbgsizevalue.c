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

#include "sitcssbgsizevalueprivate.h"

#include "sitcssnumbervalueprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  guint cover :1;
  guint contain :1;
  SitCssValue *x;
  SitCssValue *y;
};

static void
sit_css_value_bg_size_free (SitCssValue *value)
{
  if (value->x)
    sit_css_value_unref (value->x);
  if (value->y)
    sit_css_value_unref (value->y);

  g_free (value);
}

static SitCssValue *
sit_css_value_bg_size_compute (SitCssValue          *value,
                               guint                 property_id,
                               SitCssComputeContext *context)
{
  SitCssValue *x, *y;

  if (value->x == NULL && value->y == NULL)
    return sit_css_value_ref (value);

  x = y = NULL;

  if (value->x)
    x = sit_css_value_compute (value->x, property_id, context);

  if (value->y)
    y = sit_css_value_compute (value->y, property_id, context);

  if (x == value->x && y == value->y)
    {
      if (x)
        sit_css_value_unref (x);
      if (y)
        sit_css_value_unref (y);

      return sit_css_value_ref (value);
    }

  return _sit_css_bg_size_value_new (value->x ? x : NULL,
                                     value->y ? y : NULL);
}

static gboolean
sit_css_value_bg_size_equal (const SitCssValue *value1,
                             const SitCssValue *value2)
{
  return value1->cover == value2->cover &&
         value1->contain == value2->contain &&
         (value1->x == value2->x ||
          (value1->x != NULL && value2->x != NULL &&
           sit_css_value_equal (value1->x, value2->x))) &&
         (value1->y == value2->y ||
          (value1->y != NULL && value2->y != NULL &&
           sit_css_value_equal (value1->y, value2->y)));
}

static SitCssValue *
sit_css_value_bg_size_transition (SitCssValue *start,
                                  SitCssValue *end,
                                  guint        property_id,
                                  double       progress)
{
  SitCssValue *x, *y;

  if (start->cover)
    return end->cover ? sit_css_value_ref (end) : NULL;
  if (start->contain)
    return end->contain ? sit_css_value_ref (end) : NULL;

  if ((start->x != NULL) ^ (end->x != NULL) ||
      (start->y != NULL) ^ (end->y != NULL))
    return NULL;

  if (start->x)
    {
      x = sit_css_value_transition (start->x, end->x, property_id, progress);
      if (x == NULL)
        return NULL;
    }
  else
    x = NULL;

  if (start->y)
    {
      y = sit_css_value_transition (start->y, end->y, property_id, progress);
      if (y == NULL)
        {
          sit_css_value_unref (x);
          return NULL;
        }
    }
  else
    y = NULL;

  return _sit_css_bg_size_value_new (x, y);
}

static void
sit_css_value_bg_size_print (const SitCssValue *value,
                             GString           *string)
{
  if (value->cover)
    g_string_append (string, "cover");
  else if (value->contain)
    g_string_append (string, "contain");
  else
    {
      if (value->x == NULL)
        g_string_append (string, "auto");
      else
        sit_css_value_print (value->x, string);

      if (value->y)
        {
          g_string_append_c (string, ' ');
          sit_css_value_print (value->y, string);
        }
    }
}

static const SitCssValueClass SIT_CSS_VALUE_BG_SIZE = {
  "SitCssBgSizeValue",
  sit_css_value_bg_size_free,
  sit_css_value_bg_size_compute,
  NULL,
  sit_css_value_bg_size_equal,
  sit_css_value_bg_size_transition,
  NULL,
  NULL,
  sit_css_value_bg_size_print
};

static SitCssValue auto_singleton = { &SIT_CSS_VALUE_BG_SIZE, 1, 1, 0, 0, FALSE, FALSE, NULL, NULL };
static SitCssValue cover_singleton = { &SIT_CSS_VALUE_BG_SIZE, 1, 1, 0, 0, TRUE, FALSE, NULL, NULL };
static SitCssValue contain_singleton = { &SIT_CSS_VALUE_BG_SIZE, 1, 1, 0, 0, FALSE, TRUE, NULL, NULL };

SitCssValue *
_sit_css_bg_size_value_new (SitCssValue *x,
                            SitCssValue *y)
{
  SitCssValue *result;

  if (x == NULL && y == NULL)
    return sit_css_value_ref (&auto_singleton);

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_BG_SIZE);
  result->x = x;
  result->y = y;
  result->is_computed = (!x || sit_css_value_is_computed (x)) &&
                        (!y || sit_css_value_is_computed (y));

  return result;
}

SitCssValue *
_sit_css_bg_size_value_parse (SitCssParser *parser)
{
  SitCssValue *x, *y;

  if (sit_css_parser_try_ident (parser, "cover"))
    return sit_css_value_ref (&cover_singleton);
  else if (sit_css_parser_try_ident (parser, "contain"))
    return sit_css_value_ref (&contain_singleton);

  if (sit_css_parser_try_ident (parser, "auto"))
    x = NULL;
  else
    {
      x = sit_css_number_value_parse (parser,
                                      SIT_CSS_POSITIVE_ONLY
                                      | SIT_CSS_PARSE_PERCENT
                                      | SIT_CSS_PARSE_LENGTH);
      if (x == NULL)
        return NULL;
    }

  if (sit_css_parser_try_ident (parser, "auto"))
    y = NULL;
  else if (!sit_css_number_value_can_parse (parser))
    y = NULL;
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

  return _sit_css_bg_size_value_new (x, y);
}

static void
sit_css_bg_size_compute_size_for_cover_contain (gboolean     cover,
                                                SitCssImage *image,
                                                double       width,
                                                double       height,
                                                double      *concrete_width,
                                                double      *concrete_height)
{
  double aspect, image_aspect;
  
  image_aspect = _sit_css_image_get_aspect_ratio (image);
  if (image_aspect == 0.0)
    {
      *concrete_width = width;
      *concrete_height = height;
      return;
    }

  aspect = width / height;

  if ((aspect >= image_aspect && cover) ||
      (aspect < image_aspect && !cover))
    {
      *concrete_width = width;
      *concrete_height = width / image_aspect;
    }
  else
    {
      *concrete_height = height;
      *concrete_width = height * image_aspect;
    }
}

void
_sit_css_bg_size_value_compute_size (const SitCssValue *value,
                                     SitCssImage       *image,
                                     double             area_width,
                                     double             area_height,
                                     double            *out_width,
                                     double            *out_height)
{
  g_return_if_fail (value->class == &SIT_CSS_VALUE_BG_SIZE);

  if (value->contain || value->cover)
    {
      sit_css_bg_size_compute_size_for_cover_contain (value->cover,
                                                      image,
                                                      area_width, area_height,
                                                      out_width, out_height);
    }
  else
    {
      double x, y;

      /* note: 0 does the right thing later for 'auto' */
      x = value->x ? sit_css_number_value_get (value->x, area_width) : 0;
      y = value->y ? sit_css_number_value_get (value->y, area_height) : 0;

      if ((x <= 0 && value->x) ||
          (y <= 0 && value->y))
        {
          *out_width = 0;
          *out_height = 0;
        }
      else
        {
          _sit_css_image_get_concrete_size (image,
                                            x, y,
                                            area_width, area_height,
                                            out_width, out_height);
        }
    }
}

