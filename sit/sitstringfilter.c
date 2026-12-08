/*
 * Copyright © 2019 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitstringfilterprivate.h"

#include "sittypebuiltins.h"

/**
 * SitStringFilter:
 *
 * Determines whether to include items by comparing strings to a fixed search term.
 *
 * The strings are obtained from the items by evaluating an expression
 * set with [method@Sit.StringFilter.set_expression], and they are
 * compared against a search term set with [method@Sit.StringFilter.set_search].
 *
 * `SitStringFilter` has several different modes of comparison - it
 * can match the whole string, just a prefix, or any substring. Use
 * [method@Sit.StringFilter.set_match_mode] choose a mode.
 *
 * It is also possible to make case-insensitive comparisons, with
 * [method@Sit.StringFilter.set_ignore_case].
 */

struct _SitStringFilter
{
  SitFilter parent_instance;

  char *search;
  char *search_prepared;

  gboolean ignore_case;
  SitStringFilterMatchMode match_mode;

  SitExpression *expression;
};

enum {
  PROP_0,
  PROP_EXPRESSION,
  PROP_IGNORE_CASE,
  PROP_MATCH_MODE,
  PROP_SEARCH,
  NUM_PROPERTIES
};

G_DEFINE_TYPE (SitStringFilter, sit_string_filter, SIT_TYPE_FILTER)

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static char *
sit_string_filter_prepare (SitStringFilter *self,
                           const char      *s)
{
  char *tmp;
  char *result;

  if (s == NULL || s[0] == '\0')
    return NULL;

  tmp = g_utf8_normalize (s, -1, G_NORMALIZE_ALL);

  if (!self->ignore_case)
    return tmp;

  result = g_utf8_casefold (tmp, -1);
  g_free (tmp);

  return result;
}

/* This is necessary because code just looks at self->search otherwise
 * and that can be the empty string...
 */
static gboolean
sit_string_filter_has_search (SitStringFilter *self)
{
  return self->search_prepared != NULL;
}

char *
sit_string_filter_evaluate (SitStringFilter *self,
                            gpointer         item)
{
  GValue value = G_VALUE_INIT;
  char *string;

  if (self->expression == NULL ||
      !sit_expression_evaluate (self->expression, item, &value))
    return NULL;
  string = g_value_dup_string (&value);
  g_value_unset (&value);

  return string;
}

gboolean
sit_string_filter_match_string (SitStringFilter *self,
                                const char      *string)
{
  char *prepared;
  gboolean result;

  if (!sit_string_filter_has_search (self))
    return TRUE;

  prepared = sit_string_filter_prepare (self, string);
  if (prepared == NULL)
    return FALSE;

  switch (self->match_mode)
    {
    case SIT_STRING_FILTER_MATCH_MODE_EXACT:
      result = strcmp (prepared, self->search_prepared) == 0;
      break;
    case SIT_STRING_FILTER_MATCH_MODE_SUBSTRING:
      result = strstr (prepared, self->search_prepared) != NULL;
      break;
    case SIT_STRING_FILTER_MATCH_MODE_PREFIX:
      result = g_str_has_prefix (prepared, self->search_prepared);
      break;
    default:
      g_assert_not_reached ();
    }

  g_free (prepared);

  return result;
}

static gboolean
sit_string_filter_match (SitFilter *filter,
                         gpointer   item)
{
  SitStringFilter *self = SIT_STRING_FILTER (filter);
  char *string;
  gboolean result;

  if (!sit_string_filter_has_search (self))
    return TRUE;

  string = sit_string_filter_evaluate (self, item);
  if (string == NULL)
    return FALSE;
  result = sit_string_filter_match_string (self, string);
  g_free (string);

  return result;
}

static SitFilterMatch
sit_string_filter_get_strictness (SitFilter *filter)
{
  SitStringFilter *self = SIT_STRING_FILTER (filter);

  if (!sit_string_filter_has_search (self))
    return SIT_FILTER_MATCH_ALL;

  if (self->expression == NULL)
    return SIT_FILTER_MATCH_NONE;

  return SIT_FILTER_MATCH_SOME;
}

static void
sit_string_filter_set_property (GObject      *object,
                                guint         prop_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitStringFilter *self = SIT_STRING_FILTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_string_filter_set_expression (self, sit_value_get_expression (value));
      break;

    case PROP_IGNORE_CASE:
      sit_string_filter_set_ignore_case (self, g_value_get_boolean (value));
      break;

    case PROP_MATCH_MODE:
      sit_string_filter_set_match_mode (self, g_value_get_enum (value));
      break;

    case PROP_SEARCH:
      sit_string_filter_set_search (self, g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void 
sit_string_filter_get_property (GObject     *object,
                                guint        prop_id,
                                GValue      *value,
                                GParamSpec  *pspec)
{
  SitStringFilter *self = SIT_STRING_FILTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_value_set_expression (value, self->expression);
      break;

    case PROP_IGNORE_CASE:
      g_value_set_boolean (value, self->ignore_case);
      break;

    case PROP_MATCH_MODE:
      g_value_set_enum (value, self->match_mode);
      break;

    case PROP_SEARCH:
      g_value_set_string (value, self->search);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_string_filter_dispose (GObject *object)
{
  SitStringFilter *self = SIT_STRING_FILTER (object);

  g_clear_pointer (&self->search, g_free);
  g_clear_pointer (&self->search_prepared, g_free);
  g_clear_pointer (&self->expression, sit_expression_unref);

  G_OBJECT_CLASS (sit_string_filter_parent_class)->dispose (object);
}

static void
sit_string_filter_class_init (SitStringFilterClass *class)
{
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  filter_class->match = sit_string_filter_match;
  filter_class->get_strictness = sit_string_filter_get_strictness;

  object_class->get_property = sit_string_filter_get_property;
  object_class->set_property = sit_string_filter_set_property;
  object_class->dispose = sit_string_filter_dispose;

  /**
   * SitStringFilter:expression: (type SitExpression)
   *
   * The expression to evaluate on each item to get a
   * string to compare with.
   */
  properties[PROP_EXPRESSION] =
    sit_param_spec_expression ("expression", NULL, NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStringFilter:ignore-case:
   *
   * If matching is case sensitive.
   */
  properties[PROP_IGNORE_CASE] =
      g_param_spec_boolean ("ignore-case", NULL, NULL,
                            TRUE,
                            G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStringFilter:match-mode:
   *
   * If exact matches are necessary or if substrings are allowed.
   */
  properties[PROP_MATCH_MODE] =
      g_param_spec_enum ("match-mode", NULL, NULL,
                         SIT_TYPE_STRING_FILTER_MATCH_MODE,
                         SIT_STRING_FILTER_MATCH_MODE_SUBSTRING,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStringFilter:search:
   *
   * The search term.
   */
  properties[PROP_SEARCH] =
      g_param_spec_string ("search", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

}

static void
sit_string_filter_init (SitStringFilter *self)
{
  self->ignore_case = TRUE;
  self->match_mode = SIT_STRING_FILTER_MATCH_MODE_SUBSTRING;
}

/**
 * sit_string_filter_new:
 * @expression: (transfer full) (nullable): the expression to evaluate
 *
 * Creates a new string filter.
 *
 * You will want to set up the filter by providing a string to search for
 * and by providing a property to look up on the item.
 *
 * Returns: a new `SitStringFilter`
 */
SitStringFilter *
sit_string_filter_new (SitExpression *expression)
{
  SitStringFilter *result;

  result = g_object_new (SIT_TYPE_STRING_FILTER,
                         "expression", expression,
                         NULL);

  g_clear_pointer (&expression, sit_expression_unref);

  return result;
}

/**
 * sit_string_filter_get_search:
 * @self: a string filter
 *
 * Gets the search term.
 *
 * Returns: (nullable) (transfer none): the search term
 **/
const char *
sit_string_filter_get_search (SitStringFilter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_FILTER (self), NULL);

  return self->search;
}

/**
 * sit_string_filter_set_search:
 * @self: a string filter
 * @search: (transfer none) (nullable): the string to search for
 *
 * Sets the string to search for.
 */
void
sit_string_filter_set_search (SitStringFilter *self,
                              const char      *search)
{
  SitFilterChange change;

  g_return_if_fail (SIT_IS_STRING_FILTER (self));

  if (g_strcmp0 (self->search, search) == 0)
    return;

  if (search == NULL || search[0] == 0)
    change = SIT_FILTER_CHANGE_LESS_STRICT;
  else if (!sit_string_filter_has_search (self))
    change = SIT_FILTER_CHANGE_MORE_STRICT;
  else if (g_str_has_prefix (search, self->search))
    change = SIT_FILTER_CHANGE_MORE_STRICT;
  else if (g_str_has_prefix (self->search, search))
    change = SIT_FILTER_CHANGE_LESS_STRICT;
  else
    change = SIT_FILTER_CHANGE_DIFFERENT;

  g_free (self->search);
  g_free (self->search_prepared);

  self->search = g_strdup (search);
  self->search_prepared = sit_string_filter_prepare (self, search);

  sit_filter_changed (SIT_FILTER (self), change);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SEARCH]);
}

/**
 * sit_string_filter_get_expression:
 * @self: a string filter
 *
 * Gets the expression that the string filter uses to
 * obtain strings from items.
 *
 * Returns: (transfer none) (nullable): the expression 
 */
SitExpression *
sit_string_filter_get_expression (SitStringFilter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_FILTER (self), NULL);

  return self->expression;
}

/**
 * sit_string_filter_set_expression:
 * @self: a string filter
 * @expression: (nullable): the expression
 *
 * Sets the expression that the string filter uses to
 * obtain strings from items.
 *
 * The expression must have a value type of `G_TYPE_STRING`.
 */
void
sit_string_filter_set_expression (SitStringFilter *self,
                                  SitExpression   *expression)
{
  g_return_if_fail (SIT_IS_STRING_FILTER (self));
  g_return_if_fail (expression == NULL || sit_expression_get_value_type (expression) == G_TYPE_STRING);

  if (self->expression == expression)
    return;

  g_clear_pointer (&self->expression, sit_expression_unref);
  self->expression = sit_expression_ref (expression);

  if (sit_string_filter_has_search (self))
    sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_DIFFERENT_REWATCH);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EXPRESSION]);
}

/**
 * sit_string_filter_get_ignore_case:
 * @self: a string filter
 *
 * Returns whether the filter ignores case differences.
 *
 * Returns: true if the filter ignores case
 */
gboolean
sit_string_filter_get_ignore_case (SitStringFilter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_FILTER (self), TRUE);

  return self->ignore_case;
}

/**
 * sit_string_filter_set_ignore_case:
 * @self: a string filter
 * @ignore_case: true to ignore case
 *
 * Sets whether the filter ignores case differences.
 */
void
sit_string_filter_set_ignore_case (SitStringFilter *self,
                                   gboolean         ignore_case)
{
  g_return_if_fail (SIT_IS_STRING_FILTER (self));

  if (self->ignore_case == ignore_case)
    return;

  self->ignore_case = ignore_case;

  if (self->search)
    {
      g_free (self->search_prepared);
      self->search_prepared = sit_string_filter_prepare (self, self->search);
      sit_filter_changed (SIT_FILTER (self), ignore_case ? SIT_FILTER_CHANGE_LESS_STRICT : SIT_FILTER_CHANGE_MORE_STRICT);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_IGNORE_CASE]);
}

/**
 * sit_string_filter_get_match_mode:
 * @self: a string filter
 *
 * Returns the match mode that the filter is using.
 *
 * Returns: the match mode of the filter
 */
SitStringFilterMatchMode
sit_string_filter_get_match_mode (SitStringFilter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_FILTER (self), SIT_STRING_FILTER_MATCH_MODE_EXACT);

  return self->match_mode;
}

/**
 * sit_string_filter_set_match_mode:
 * @self: a string filter
 * @mode: the new match mode
 *
 * Sets the match mode for the filter.
 */
void
sit_string_filter_set_match_mode (SitStringFilter *self,
                                  SitStringFilterMatchMode mode)
{
  SitStringFilterMatchMode old_mode;

  g_return_if_fail (SIT_IS_STRING_FILTER (self));

  if (self->match_mode == mode)
    return;

  old_mode = self->match_mode;
  self->match_mode = mode;

  if (self->search_prepared && self->expression)
    {
      switch (old_mode)
        {
        case SIT_STRING_FILTER_MATCH_MODE_EXACT:
          sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_LESS_STRICT);
          break;

        case SIT_STRING_FILTER_MATCH_MODE_SUBSTRING:
          sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_MORE_STRICT);
          break;

        case SIT_STRING_FILTER_MATCH_MODE_PREFIX:
          if (mode == SIT_STRING_FILTER_MATCH_MODE_SUBSTRING)
            sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_LESS_STRICT);
          else
            sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_MORE_STRICT);
          break;

        default:
          g_assert_not_reached ();
          break;
        }
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MATCH_MODE]);
}
