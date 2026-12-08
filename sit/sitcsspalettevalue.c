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

#include "sitcsspalettevalueprivate.h"

#include "sitcsscolorvalueprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  guint n_colors;
  char **color_names;
  SitCssValue **color_values;
};

static SitCssValue *default_palette;

static SitCssValue *sit_css_palette_value_new_empty (void);
static SitCssValue *sit_css_palette_value_new_sized (guint size);

static void
sit_css_palette_value_set_color (SitCssValue *value,
                                 guint        i,
                                 char        *name,
                                 SitCssValue *color)
{
  value->color_names[i] = name; /* No strdup */
  value->color_values[i] = color;
}

static void
sit_css_palette_value_sort_colors (SitCssValue *value)
{
  guint i, j;

  /* Bubble sort. We're mostly talking about 3 elements here. */
  for (i = 0; i < value->n_colors; i ++)
    for (j = 0; j < value->n_colors; j ++)
      {
        if (strcmp (value->color_names[i], value->color_names[j]) < 0)
          {
            char *tmp_name;
            SitCssValue *tmp_value;

            tmp_name = value->color_names[i];
            tmp_value = value->color_values[i];

            value->color_names[i] = value->color_names[j];
            value->color_values[i] = value->color_values[j];

            value->color_names[j] = tmp_name;
            value->color_values[j] = tmp_value;
          }
      }
}

static SitCssValue *
sit_css_palette_value_find_color (SitCssValue *value,
                                  const char  *color_name)
{
  guint i;

  for (i = 0; i < value->n_colors; i ++)
    {
      if (strcmp (value->color_names[i], color_name) == 0)
        return value->color_values[i];
    }

  return NULL;
}

static void
sit_css_value_palette_free (SitCssValue *value)
{
  guint i;

  for (i = 0; i < value->n_colors; i ++)
    {
      g_free (value->color_names[i]);
      sit_css_value_unref (value->color_values[i]);
    }

  g_free (value->color_names);
  g_free (value->color_values);
  g_free (value);
}

static SitCssValue *
sit_css_value_palette_compute (SitCssValue          *specified,
                               guint                 property_id,
                               SitCssComputeContext *context)
{
  SitCssValue *computed_color;
  SitCssValue *result;
  gboolean changes = FALSE;
  guint i;

  result = sit_css_palette_value_new_sized (specified->n_colors);

  for (i = 0; i < specified->n_colors; i ++)
    {
      SitCssValue *value = specified->color_values[i];

      computed_color = sit_css_value_compute (value, property_id, context);
      result->color_names[i] = g_strdup (specified->color_names[i]);
      result->color_values[i] = computed_color;

      changes |= computed_color != value;
    }

  if (!changes)
    {
      sit_css_value_unref (result);
      result = sit_css_value_ref (specified);
    }

  return result;
}

static SitCssValue *
sit_css_value_palette_resolve (SitCssValue          *value,
                               SitCssComputeContext *context,
                               SitCssValue          *current_color)
{
  SitCssValue *result;

  if (!sit_css_value_contains_current_color (value))
    return sit_css_value_ref (value);

  result = sit_css_palette_value_new_sized (value->n_colors);
  for (guint i = 0; i < value->n_colors; i++)
    {
      result->color_names[i] = g_strdup (value->color_names[i]);
      result->color_values[i] = sit_css_value_resolve (value->color_values[i], context, current_color);
    }

  return result;
}

static gboolean
sit_css_value_palette_equal (const SitCssValue *value1,
                             const SitCssValue *value2)
{
  guint i;

  if (value1->n_colors != value2->n_colors)
    return FALSE;

  for (i = 0; i < value1->n_colors; i ++)
    {
      if (strcmp (value1->color_names[i], value2->color_names[i]) != 0)
        return FALSE;

      if (!sit_css_value_equal (value1->color_values[i], value2->color_values[i]))
        return FALSE;
    }

  return TRUE;
}

static SitCssValue *
sit_css_value_palette_transition (SitCssValue *start,
                                  SitCssValue *end,
                                  guint        property_id,
                                  double       progress)
{
  SitCssValue *result, *transition;
  SitCssValue *start_color, *end_color;
  const char *name;
  guint i;
  GPtrArray *new_names;
  GPtrArray *new_values;

  /* XXX: For colors that are only in start or end but not both,
   * we don't transition but just keep the value.
   * That causes an abrupt transition to currentColor at the end.
   */

  result = sit_css_palette_value_new_empty ();
  new_names = g_ptr_array_new ();
  new_values = g_ptr_array_new ();

  for (i = 0; i < start->n_colors; i ++)
    {
      name = start->color_names[i];
      start_color = start->color_values[i];
      end_color = sit_css_palette_value_find_color (end, name);

      if (end_color == NULL)
        transition = sit_css_value_ref (start_color);
      else
        transition = sit_css_value_transition (start_color, end_color, property_id, progress);

      g_ptr_array_add (new_names, g_strdup (name));
      g_ptr_array_add (new_values, transition);
    }

  for (i = 0; i < end->n_colors; i ++)
    {
      name = end->color_names[i];
      end_color = end->color_values[i];
      start_color = sit_css_palette_value_find_color (start, name);

      if (start_color != NULL)
        continue;

      g_ptr_array_add (new_names, g_strdup (name));
      g_ptr_array_add (new_values, sit_css_value_ref (end_color));
    }

  result->n_colors = new_names->len;
  result->color_names = (char **)g_ptr_array_free (new_names, FALSE);
  result->color_values = (SitCssValue **)g_ptr_array_free (new_values, FALSE);
  sit_css_palette_value_sort_colors (result);

  return result;
}

static void
sit_css_value_palette_print (const SitCssValue *value,
                             GString           *string)
{
  gboolean first = TRUE;
  guint i;

  if (value == default_palette)
    {
      g_string_append (string, "default");
      return;
    }

  for (i = 0; i < value->n_colors; i ++)
    {
      if (first)
        first = FALSE;
      else
        g_string_append (string, ", ");

      g_string_append (string, value->color_names[i]);
      g_string_append_c (string, ' ');
      sit_css_value_print (value->color_values[i], string);
    }
}

static const SitCssValueClass SIT_CSS_VALUE_PALETTE = {
  "SitCssPaletteValue",
  sit_css_value_palette_free,
  sit_css_value_palette_compute,
  sit_css_value_palette_resolve,
  sit_css_value_palette_equal,
  sit_css_value_palette_transition,
  NULL,
  NULL,
  sit_css_value_palette_print
};

static SitCssValue *
sit_css_palette_value_new_empty (void)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_PALETTE);

  return result;
}

static SitCssValue *
sit_css_palette_value_new_sized (guint size)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_PALETTE);
  result->n_colors = size;
  result->color_names = g_malloc (sizeof (char *) * size);
  result->color_values = g_malloc (sizeof (SitCssValue *) * size);

  return result;
}

SitCssValue *
sit_css_palette_value_new_default (void)
{
  if (default_palette == NULL)
    {
      default_palette = sit_css_palette_value_new_sized (4);
      sit_css_palette_value_set_color (default_palette, 0, g_strdup ("error"),
                                       sit_css_color_value_new_name ("error_color"));
      sit_css_palette_value_set_color (default_palette, 1, g_strdup ("success"),
                                       sit_css_color_value_new_name ("success_color"));
      sit_css_palette_value_set_color (default_palette, 2, g_strdup ("warning"),
                                       sit_css_color_value_new_name ("warning_color"));
      sit_css_palette_value_set_color (default_palette, 3, g_strdup ("accent"),
                                       sit_css_color_value_new_name ("accent_color"));
      /* Above is already sorted */
    }

  return sit_css_value_ref (default_palette);
}

SitCssValue *
sit_css_palette_value_parse (SitCssParser *parser)
{
  SitCssValue *result, *color;
  GPtrArray *names;
  GPtrArray *colors;
  char *ident;

  if (sit_css_parser_try_ident (parser, "default"))
    return sit_css_palette_value_new_default ();

  result = sit_css_palette_value_new_empty ();
  names = g_ptr_array_new ();
  colors = g_ptr_array_new ();

  do {
    ident = sit_css_parser_consume_ident (parser);
    if (ident == NULL)
      {
        sit_css_value_unref (result);
        return NULL;
      }

    color = sit_css_color_value_parse (parser);
    if (color == NULL)
      {
        g_free (ident);
        sit_css_value_unref (result);
        return NULL;
      }

    result->is_computed = result->is_computed && sit_css_value_is_computed (color);
    result->contains_current_color = result->contains_current_color || sit_css_value_contains_current_color (color);

    g_ptr_array_add (names, ident);
    g_ptr_array_add (colors, color);
  } while (sit_css_parser_try_token (parser, SIT_CSS_TOKEN_COMMA));

  result->n_colors = names->len;
  result->color_names = (char **)g_ptr_array_free (names, FALSE);
  result->color_values = (SitCssValue **) g_ptr_array_free (colors, FALSE);
  sit_css_palette_value_sort_colors (result);

  return result;
}

SitCssValue *
sit_css_palette_value_get_color (SitCssValue *value,
                                 const char  *name)
{
  guint i;

  sit_internal_return_val_if_fail (value->class == &SIT_CSS_VALUE_PALETTE, NULL);

  for (i = 0; i < value->n_colors; i ++)
    {
      if (strcmp (value->color_names[i], name) == 0)
        return value->color_values[i];
    }

  return NULL;
}
