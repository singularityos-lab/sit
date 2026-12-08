/* GTK - The GIMP Toolkit
 * Copyright (C) 2021 Red Hat, Inc.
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

#include "sitcsslineheightvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssstyleprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  SitCssValue *height;
};

static SitCssValue *default_line_height;

static SitCssValue *sit_css_value_line_height_new_empty (void);
static SitCssValue *sit_css_value_line_height_new       (SitCssValue *height);

static void
sit_css_value_line_height_free (SitCssValue *value)
{
  sit_css_value_unref (value->height);
  g_free (value);
}

static SitCssValue *
sit_css_value_line_height_compute (SitCssValue          *value,
                                   guint                 property_id,
                                   SitCssComputeContext *context)
{
  SitCssValue *height;

  height = sit_css_value_compute (value->height, property_id, context);

  if (sit_css_number_value_get_dimension (height) == SIT_CSS_DIMENSION_PERCENTAGE)
    {
      double factor;
      SitCssValue *computed;

      factor = sit_css_number_value_get (height, 1);
      computed = sit_css_number_value_multiply (context->style->core->font_size, factor);

      sit_css_value_unref (height);

      return computed;
    }
  else
    {
      return height;
    }
}

static gboolean
sit_css_value_line_height_equal (const SitCssValue *value1,
                                 const SitCssValue *value2)
{
  if (value1->height == NULL || value2->height == NULL)
    return FALSE;

  return sit_css_value_equal (value1->height, value2->height);
}

static SitCssValue *
sit_css_value_line_height_transition (SitCssValue *start,
                                      SitCssValue *end,
                                      guint        property_id,
                                      double       progress)
{
  SitCssValue *height;

  if (start->height == NULL || end->height == NULL)
    return NULL;

  height = sit_css_value_transition (start->height, end->height, property_id, progress);
  if (height == NULL)
    return NULL;

  return sit_css_value_line_height_new (height);
}

static void
sit_css_value_line_height_print (const SitCssValue *value,
                                 GString           *string)
{
  if (value->height == NULL)
    g_string_append (string, "normal");
  else
    sit_css_value_print (value->height, string);
}

static const SitCssValueClass SIT_CSS_VALUE_LINE_HEIGHT = {
  "SitCssLineHeightValue",
  sit_css_value_line_height_free,
  sit_css_value_line_height_compute,
  NULL,
  sit_css_value_line_height_equal,
  sit_css_value_line_height_transition,
  NULL,
  NULL,
  sit_css_value_line_height_print
};

static SitCssValue *
sit_css_value_line_height_new_empty (void)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_LINE_HEIGHT);
  result->height = NULL;
  result->is_computed = TRUE;

  return result;
}

static SitCssValue *
sit_css_value_line_height_new (SitCssValue *height)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_LINE_HEIGHT);
  result->height = height;

  return result;
}

SitCssValue *
sit_css_line_height_value_get_default (void)
{
  if (default_line_height == NULL)
    default_line_height = sit_css_value_line_height_new_empty ();

  return default_line_height;
}

SitCssValue *
sit_css_line_height_value_parse (SitCssParser *parser)
{
  SitCssValue *height;

  if (sit_css_parser_try_ident (parser, "normal"))
    return sit_css_value_ref (sit_css_line_height_value_get_default ());

  height = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER |
                                               SIT_CSS_PARSE_PERCENT |
                                               SIT_CSS_PARSE_LENGTH |
                                               SIT_CSS_POSITIVE_ONLY);
  if (!height)
    return NULL;

  return sit_css_value_line_height_new (height);
}

double
sit_css_line_height_value_get (const SitCssValue *value)
{
  if (value->class == &SIT_CSS_VALUE_LINE_HEIGHT)
    return 0.0;

  return sit_css_number_value_get (value, 1);
}
