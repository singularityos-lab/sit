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

#include "sitcssarrayvalueprivate.h"
#include "sitcssimagevalueprivate.h"
#include "sitcssstylepropertyprivate.h"

#include <string.h>

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  guint         n_values;
  SitCssValue  *values[1];
};

static void
sit_css_value_array_free (SitCssValue *value)
{
  guint i;

  for (i = 0; i < value->n_values; i++)
    sit_css_value_unref (value->values[i]);

  g_free (value);
}

static SitCssValue *
sit_css_value_array_compute (SitCssValue          *value,
                             guint                 property_id,
                             SitCssComputeContext *context)
{
  SitCssValue *result;
  SitCssValue *i_value;
  guint i, j;
  gboolean contains_current_color = FALSE;;

  result = NULL;
  for (i = 0; i < value->n_values; i++)
    {
      i_value =  sit_css_value_compute (value->values[i], property_id, context);
      contains_current_color |= sit_css_value_contains_current_color (i_value);

      if (result == NULL &&
          i_value != value->values[i])
        {
          result = _sit_css_array_value_new_from_array (value->values, value->n_values);
          for (j = 0; j < i; j++)
            sit_css_value_ref (result->values[j]);
        }

      if (result != NULL)
        result->values[i] = i_value;
      else
        sit_css_value_unref (i_value);
    }

  if (result == NULL)
    return sit_css_value_ref (value);

  result->is_computed = TRUE;
  result->contains_current_color = contains_current_color;

  return result;
}

static SitCssValue *
sit_css_value_array_resolve (SitCssValue          *value,
                             SitCssComputeContext *context,
                             SitCssValue          *current)
{
  SitCssValue *result;
  SitCssValue *i_value;
  guint i, j;

  result = NULL;
  for (i = 0; i < value->n_values; i++)
    {
      i_value =  sit_css_value_resolve (value->values[i], context, current);

      if (result == NULL &&
          i_value != value->values[i])
        {
          result = _sit_css_array_value_new_from_array (value->values, value->n_values);
          for (j = 0; j < i; j++)
            sit_css_value_ref (result->values[j]);
        }

      if (result != NULL)
        result->values[i] = i_value;
      else
        sit_css_value_unref (i_value);
    }

  if (result == NULL)
    return sit_css_value_ref (value);

  result->is_computed = TRUE;
  result->contains_current_color = FALSE;

  return result;
}

static gboolean
sit_css_value_array_equal (const SitCssValue *value1,
                           const SitCssValue *value2)
{
  guint i;

  if (value1->n_values != value2->n_values)
    return FALSE;

  for (i = 0; i < value1->n_values; i++)
    {
      if (!sit_css_value_equal (value1->values[i],
                                value2->values[i]))
        return FALSE;
    }

  return TRUE;
}

static inline guint
gcd (guint a, guint b)
{
  while (b != 0)
    {
      guint t = b;
      b = a % b;
      a = t;
    }
  return a;
}

static inline guint
lcm (guint a, guint b)
{
  return a / gcd (a, b) * b;
}

static SitCssValue *
sit_css_value_array_transition_repeat (SitCssValue *start,
                                       SitCssValue *end,
                                       guint        property_id,
                                       double       progress)
{
  SitCssValue **transitions;
  guint i, n;

  n = lcm (start->n_values, end->n_values);
  transitions = g_newa (SitCssValue *, n);

  for (i = 0; i < n; i++)
    {
      transitions[i] = sit_css_value_transition (start->values[i % start->n_values],
                                                 end->values[i % end->n_values],
                                                 property_id,
                                                 progress);
      if (transitions[i] == NULL)
        {
          while (i--)
            sit_css_value_unref (transitions[i]);
          return NULL;
        }
    }

  return _sit_css_array_value_new_from_array (transitions, n);
}

static SitCssValue *
sit_css_array_value_create_default_transition_value (guint property_id)
{
  switch (property_id)
    {
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      return _sit_css_image_value_new (NULL);
    default:
      g_return_val_if_reached (NULL);
    }
}

static SitCssValue *
sit_css_value_array_transition_extend (SitCssValue *start,
                                       SitCssValue *end,
                                       guint        property_id,
                                       double       progress)
{
  SitCssValue **transitions;
  guint i, n;

  n = MAX (start->n_values, end->n_values);
  transitions = g_newa (SitCssValue *, n);

  for (i = 0; i < MIN (start->n_values, end->n_values); i++)
    {
      transitions[i] = sit_css_value_transition (start->values[i],
                                                 end->values[i],
                                                 property_id,
                                                 progress);
      if (transitions[i] == NULL)
        {
          while (i--)
            sit_css_value_unref (transitions[i]);
          return NULL;
        }
    }

  if (start->n_values != end->n_values)
    {
      SitCssValue *default_value;

      default_value = sit_css_array_value_create_default_transition_value (property_id);

      for (; i < start->n_values; i++)
        {
          transitions[i] = sit_css_value_transition (start->values[i],
                                                     default_value,
                                                     property_id,
                                                     progress);
          if (transitions[i] == NULL)
            {
              while (i--)
                sit_css_value_unref (transitions[i]);
              return NULL;
            }
        }

      for (; i < end->n_values; i++)
        {
          transitions[i] = sit_css_value_transition (default_value,
                                                     end->values[i],
                                                     property_id,
                                                     progress);
          if (transitions[i] == NULL)
            {
              while (i--)
                sit_css_value_unref (transitions[i]);
              return NULL;
            }
        }

    }

  g_assert (i == n);

  return _sit_css_array_value_new_from_array (transitions, n);
}

static SitCssValue *
sit_css_value_array_transition (SitCssValue *start,
                                SitCssValue *end,
                                guint        property_id,
                                double       progress)
{
  switch (property_id)
    {
    case SIT_CSS_PROPERTY_BACKGROUND_CLIP:
    case SIT_CSS_PROPERTY_BACKGROUND_ORIGIN:
    case SIT_CSS_PROPERTY_BACKGROUND_SIZE:
    case SIT_CSS_PROPERTY_BACKGROUND_POSITION:
    case SIT_CSS_PROPERTY_BACKGROUND_REPEAT:
      return sit_css_value_array_transition_repeat (start, end, property_id, progress);
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      return sit_css_value_array_transition_extend (start, end, property_id, progress);
    case SIT_CSS_PROPERTY_COLOR:
    case SIT_CSS_PROPERTY_FONT_SIZE:
    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
    case SIT_CSS_PROPERTY_FONT_FAMILY:
    case SIT_CSS_PROPERTY_FONT_STYLE:
    case SIT_CSS_PROPERTY_FONT_WEIGHT:
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
    case SIT_CSS_PROPERTY_ICON_SHADOW:
    case SIT_CSS_PROPERTY_BOX_SHADOW:
    case SIT_CSS_PROPERTY_MARGIN_TOP:
    case SIT_CSS_PROPERTY_MARGIN_LEFT:
    case SIT_CSS_PROPERTY_MARGIN_BOTTOM:
    case SIT_CSS_PROPERTY_MARGIN_RIGHT:
    case SIT_CSS_PROPERTY_PADDING_TOP:
    case SIT_CSS_PROPERTY_PADDING_LEFT:
    case SIT_CSS_PROPERTY_PADDING_BOTTOM:
    case SIT_CSS_PROPERTY_PADDING_RIGHT:
    case SIT_CSS_PROPERTY_BORDER_TOP_STYLE:
    case SIT_CSS_PROPERTY_BORDER_TOP_WIDTH:
    case SIT_CSS_PROPERTY_BORDER_LEFT_STYLE:
    case SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH:
    case SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE:
    case SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH:
    case SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS:
    case SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS:
    case SIT_CSS_PROPERTY_OUTLINE_STYLE:
    case SIT_CSS_PROPERTY_OUTLINE_WIDTH:
    case SIT_CSS_PROPERTY_OUTLINE_OFFSET:
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
    case SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT:
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE:
    case SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH:
    default:
      /* keep all values that are not arrays here, so we get a warning if we ever turn them
       * into arrays and start animating them. */
      g_warning ("Don't know how to transition arrays for property '%s'", 
                 _sit_style_property_get_name (SIT_STYLE_PROPERTY (_sit_css_style_property_lookup_by_id (property_id))));
      return NULL;
    case SIT_CSS_PROPERTY_TRANSITION_PROPERTY:
    case SIT_CSS_PROPERTY_TRANSITION_DURATION:
    case SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION:
    case SIT_CSS_PROPERTY_TRANSITION_DELAY:
      return NULL;
    }
}

static gboolean
sit_css_value_array_is_dynamic (const SitCssValue *value)
{
  guint i;

  for (i = 0; i < value->n_values; i++)
    {
      if (sit_css_value_is_dynamic (value->values[i]))
        return TRUE;
    }

  return FALSE;
}

static SitCssValue *
sit_css_value_array_get_dynamic_value (SitCssValue *value,
                                       gint64       monotonic_time)
{
  SitCssValue *result;
  SitCssValue *i_value;
  guint i, j;

  if (!sit_css_value_is_dynamic (value))
    return sit_css_value_ref (value);

  result = NULL;
  for (i = 0; i < value->n_values; i++)
    {
      i_value = sit_css_value_get_dynamic_value (value->values[i], monotonic_time);

      if (result == NULL &&
	  i_value != value->values[i])
	{
	  result = _sit_css_array_value_new_from_array (value->values, value->n_values);
	  for (j = 0; j < i; j++)
	    sit_css_value_ref (result->values[j]);
	}

      if (result != NULL)
	result->values[i] = i_value;
      else
	sit_css_value_unref (i_value);
    }

  if (result == NULL)
    return sit_css_value_ref (value);

  return result;
}

static void
sit_css_value_array_print (const SitCssValue *value,
                           GString           *string)
{
  guint i;

  if (value->n_values == 0)
    {
      g_string_append (string, "none");
      return;
    }

  for (i = 0; i < value->n_values; i++)
    {
      if (i > 0)
        g_string_append (string, ", ");
      sit_css_value_print (value->values[i], string);
    }
}

static const SitCssValueClass SIT_CSS_VALUE_ARRAY = {
  "SitCssArrayValue",
  sit_css_value_array_free,
  sit_css_value_array_compute,
  sit_css_value_array_resolve,
  sit_css_value_array_equal,
  sit_css_value_array_transition,
  sit_css_value_array_is_dynamic,
  sit_css_value_array_get_dynamic_value,
  sit_css_value_array_print
};

SitCssValue *
_sit_css_array_value_new (SitCssValue *content)
{
  g_return_val_if_fail (content != NULL, NULL);

  return _sit_css_array_value_new_from_array (&content, 1);
}

SitCssValue *
_sit_css_array_value_new_from_array (SitCssValue **values,
                                     guint         n_values)
{
  SitCssValue *result;
  guint i;

  g_return_val_if_fail (values != NULL, NULL);
  g_return_val_if_fail (n_values > 0, NULL);

  if (n_values == 1)
    return values[0];

  result = sit_css_value_alloc (&SIT_CSS_VALUE_ARRAY, sizeof (SitCssValue) + sizeof (SitCssValue *) * (n_values - 1));
  result->n_values = n_values;
  memcpy (&result->values[0], values, sizeof (SitCssValue *) * n_values);

  result->is_computed = TRUE;
  result->contains_variables = FALSE;
  result->contains_current_color = FALSE;
  for (i = 0; i < n_values; i ++)
    {
      if (!sit_css_value_is_computed (values[i]))
        result->is_computed = FALSE;

      if (sit_css_value_contains_variables (values[i]))
        result->contains_variables = TRUE;

      if (sit_css_value_contains_current_color (values[i]))
        result->contains_current_color = TRUE;

      if (!result->is_computed && result->contains_variables && result->contains_current_color)
        break;
    }

  return result;
}

SitCssValue *
_sit_css_array_value_parse (SitCssParser *parser,
                            SitCssValue  *(* parse_func) (SitCssParser *parser))
{
  SitCssValue *value, *result;
  SitCssValue *values[128];
  guint n_values = 0;
  guint i;

  do {
    value = parse_func (parser);

    if (value == NULL)
      {
        for (i = 0; i < n_values; i ++)
          sit_css_value_unref (values[i]);

        return NULL;
      }

    values[n_values] = value;
    n_values ++;
    if (G_UNLIKELY (n_values > G_N_ELEMENTS (values)))
      g_error ("Only %d elements in a css array are allowed", (int)G_N_ELEMENTS (values));
  } while (sit_css_parser_try_token (parser, SIT_CSS_TOKEN_COMMA));

  result = _sit_css_array_value_new_from_array (values, n_values);
  return result;
}

SitCssValue *
_sit_css_array_value_get_nth (SitCssValue *value,
                              guint        i)
{
  if (value->class != &SIT_CSS_VALUE_ARRAY)
      return value;

  g_return_val_if_fail (value != NULL, NULL);
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_ARRAY, NULL);
  g_return_val_if_fail (value->n_values > 0, NULL);

  return value->values[i % value->n_values];
}

guint
_sit_css_array_value_get_n_values (const SitCssValue *value)
{
  if (value->class != &SIT_CSS_VALUE_ARRAY)
    return 1;

  g_return_val_if_fail (value != NULL, 0);
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_ARRAY, 0);

  return value->n_values;
}
