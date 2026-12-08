/*
 * Copyright © 2019 Matthias Clasen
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitstringsorter.h"

#include "sitsorterprivate.h"
#include "sittypebuiltins.h"

/**
 * SitStringSorter:
 *
 * Sorts items by comparing strings.
 *
 * To obtain the strings to compare, this sorter evaluates a
 * [class@Sit.Expression].
 *
 * It does the comparison in a linguistically correct way using the
 * current locale by normalizing Unicode strings and possibly case-folding
 * them before performing the comparison.
 */

struct _SitStringSorter
{
  SitSorter parent_instance;

  gboolean ignore_case;
  SitCollation collation;

  SitExpression *expression;
};

enum {
  PROP_0,
  PROP_EXPRESSION,
  PROP_IGNORE_CASE,
  PROP_COLLATION,
  NUM_PROPERTIES
};

G_DEFINE_TYPE (SitStringSorter, sit_string_sorter, SIT_TYPE_SORTER)

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static char *
sit_string_sorter_get_key (SitExpression *expression,
                           gboolean       ignore_case,
                           SitCollation   collation,
                           gpointer       item1)
{
  GValue value = G_VALUE_INIT;
  const char *string;
  char *s;
  char *key;

  if (expression == NULL)
    return NULL;

  if (!sit_expression_evaluate (expression, item1, &value))
    return NULL;

  string = g_value_get_string (&value);
  if (string == NULL)
    {
      g_value_unset (&value);
      return NULL;
    }

  if (ignore_case)
    s = g_utf8_casefold (string, -1);
  else
    s = (char *) string;

  switch (collation)
    {
    case SIT_COLLATION_NONE:
      if (ignore_case)
        key = g_steal_pointer (&s);
      else
        key = g_strdup (s);
      break;

    case SIT_COLLATION_UNICODE:
      key = g_utf8_collate_key (s, -1);
      break;

    case SIT_COLLATION_FILENAME:
      key = g_utf8_collate_key_for_filename (s, -1);
      break;

    default:
      g_assert_not_reached ();
      break;
    }

  if (s != string)
    g_free (s);

  g_value_unset (&value);

  return key;
}

static SitOrdering
sit_string_sorter_compare (SitSorter *sorter,
                           gpointer   item1,
                           gpointer   item2)
{
  SitStringSorter *self = SIT_STRING_SORTER (sorter);
  char *s1, *s2;
  SitOrdering result;

  if (self->expression == NULL)
    return SIT_ORDERING_EQUAL;

  s1 = sit_string_sorter_get_key (self->expression, self->ignore_case, self->collation, item1);
  s2 = sit_string_sorter_get_key (self->expression, self->ignore_case, self->collation, item2);

  result = sit_ordering_from_cmpfunc (g_strcmp0 (s1, s2));

  g_free (s1);
  g_free (s2);

  return result;
}

static SitSorterOrder
sit_string_sorter_get_order (SitSorter *sorter)
{
  SitStringSorter *self = SIT_STRING_SORTER (sorter);

  if (self->expression == NULL)
    return SIT_SORTER_ORDER_NONE;

  return SIT_SORTER_ORDER_PARTIAL;
}

typedef struct _SitStringSortKeys SitStringSortKeys;
struct _SitStringSortKeys
{
  SitSortKeys keys;

  SitExpression *expression;
  gboolean ignore_case;
  SitCollation collation;
};

static void
sit_string_sort_keys_free (SitSortKeys *keys)
{
  SitStringSortKeys *self = (SitStringSortKeys *) keys;

  sit_expression_unref (self->expression);
  g_free (self);
}

static int
sit_string_sort_keys_compare (gconstpointer a,
                              gconstpointer b,
                              gpointer      unused)
{
  const char *sa = *(const char **) a;
  const char *sb = *(const char **) b;

  if (sa == NULL)
    return sb == NULL ? SIT_ORDERING_EQUAL : SIT_ORDERING_LARGER;
  else if (sb == NULL)
    return SIT_ORDERING_SMALLER;

  return sit_ordering_from_cmpfunc (strcmp (sa, sb));
}

static gboolean
sit_string_sort_keys_is_compatible (SitSortKeys *keys,
                                    SitSortKeys *other)
{
  return FALSE;
}

static void
sit_string_sort_keys_init_key (SitSortKeys *keys,
                               gpointer     item,
                               gpointer     key_memory)
{
  SitStringSortKeys *self = (SitStringSortKeys *) keys;
  char **key = (char **) key_memory;

  *key = sit_string_sorter_get_key (self->expression, self->ignore_case, self->collation, item);
}

static void
sit_string_sort_keys_clear_key (SitSortKeys *keys,
                                gpointer     key_memory)
{
  char **key = (char **) key_memory;

  g_free (*key);
}

static const SitSortKeysClass SIT_STRING_SORT_KEYS_CLASS =
{
  sit_string_sort_keys_free,
  sit_string_sort_keys_compare,
  sit_string_sort_keys_is_compatible,
  sit_string_sort_keys_init_key,
  sit_string_sort_keys_clear_key,
  TRUE
};

static SitSortKeys *
sit_string_sort_keys_new (SitStringSorter *self)
{
  SitStringSortKeys *result;

  if (self->expression == NULL)
    return sit_sort_keys_new_equal ();

  result = sit_sort_keys_new (SitStringSortKeys,
                              &SIT_STRING_SORT_KEYS_CLASS,
                              sizeof (char *),
                              G_ALIGNOF (char *));

  result->expression = sit_expression_ref (self->expression);
  result->ignore_case = self->ignore_case;
  result->collation = self->collation;

  return (SitSortKeys *) result;
}

static void
sit_string_sorter_set_property (GObject      *object,
                                guint         prop_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  SitStringSorter *self = SIT_STRING_SORTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_string_sorter_set_expression (self, sit_value_get_expression (value));
      break;

    case PROP_IGNORE_CASE:
      sit_string_sorter_set_ignore_case (self, g_value_get_boolean (value));
      break;

    case PROP_COLLATION:
      sit_string_sorter_set_collation (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_string_sorter_get_property (GObject     *object,
                                guint        prop_id,
                                GValue      *value,
                                GParamSpec  *pspec)
{
  SitStringSorter *self = SIT_STRING_SORTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_value_set_expression (value, self->expression);
      break;

    case PROP_IGNORE_CASE:
      g_value_set_boolean (value, self->ignore_case);
      break;

    case PROP_COLLATION:
      g_value_set_enum (value, self->collation);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_string_sorter_dispose (GObject *object)
{
  SitStringSorter *self = SIT_STRING_SORTER (object);

  g_clear_pointer (&self->expression, sit_expression_unref);

  G_OBJECT_CLASS (sit_string_sorter_parent_class)->dispose (object);
}

static void
sit_string_sorter_class_init (SitStringSorterClass *class)
{
  SitSorterClass *sorter_class = SIT_SORTER_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  sorter_class->compare = sit_string_sorter_compare;
  sorter_class->get_order = sit_string_sorter_get_order;

  object_class->get_property = sit_string_sorter_get_property;
  object_class->set_property = sit_string_sorter_set_property;
  object_class->dispose = sit_string_sorter_dispose;

  /**
   * SitStringSorter:expression: (type SitExpression)
   *
   * The expression to evaluate on item to get a string to compare with.
   */
  properties[PROP_EXPRESSION] =
    sit_param_spec_expression ("expression", NULL, NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStringSorter:ignore-case:
   *
   * If sorting is case sensitive.
   */
  properties[PROP_IGNORE_CASE] =
      g_param_spec_boolean ("ignore-case", NULL, NULL,
                            TRUE,
                            G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitStringSorter:collation:
   *
   * The collation method to use for sorting.
   *
   * The `SIT_COLLATION_NONE` value is useful when the expression already
   * returns collation keys, or strings that need to be compared byte-by-byte.
   *
   * The default value, `SIT_COLLATION_UNICODE`, compares strings according
   * to the [Unicode collation algorithm](https://www.unicode.org/reports/tr10/).
   *
   * Since: 4.10
   */
  properties[PROP_COLLATION] =
      g_param_spec_enum ("collation", NULL, NULL,
                         SIT_TYPE_COLLATION,
                         SIT_COLLATION_UNICODE,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

}

static void
sit_string_sorter_init (SitStringSorter *self)
{
  self->ignore_case = TRUE;
  self->collation = SIT_COLLATION_UNICODE;

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_DIFFERENT,
                                sit_string_sort_keys_new (self));
}

/**
 * sit_string_sorter_new:
 * @expression: (transfer full) (nullable): The expression to evaluate
 *
 * Creates a new string sorter that compares items using the given
 * @expression.
 *
 * Unless an expression is set on it, this sorter will always
 * compare items as invalid.
 *
 * Returns: a new `SitStringSorter`
 */
SitStringSorter *
sit_string_sorter_new (SitExpression *expression)
{
  SitStringSorter *result;

  result = g_object_new (SIT_TYPE_STRING_SORTER,
                         "expression", expression,
                         NULL);

  g_clear_pointer (&expression, sit_expression_unref);

  return result;
}

/**
 * sit_string_sorter_get_expression:
 * @self: a `SitStringSorter`
 *
 * Gets the expression that is evaluated to obtain strings from items.
 *
 * Returns: (transfer none) (nullable): a `SitExpression`
 */
SitExpression *
sit_string_sorter_get_expression (SitStringSorter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_SORTER (self), NULL);

  return self->expression;
}

/**
 * sit_string_sorter_set_expression:
 * @self: a `SitStringSorter`
 * @expression: (nullable) (transfer none): a `SitExpression`
 *
 * Sets the expression that is evaluated to obtain strings from items.
 *
 * The expression must have the type %G_TYPE_STRING.
 */
void
sit_string_sorter_set_expression (SitStringSorter *self,
                                  SitExpression   *expression)
{
  g_return_if_fail (SIT_IS_STRING_SORTER (self));
  g_return_if_fail (expression == NULL || sit_expression_get_value_type (expression) == G_TYPE_STRING);

  if (self->expression == expression)
    return;

  g_clear_pointer (&self->expression, sit_expression_unref);
  if (expression)
    self->expression = sit_expression_ref (expression);

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_DIFFERENT,
                                sit_string_sort_keys_new (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EXPRESSION]);
}

/**
 * sit_string_sorter_get_ignore_case:
 * @self: a `SitStringSorter`
 *
 * Gets whether the sorter ignores case differences.
 *
 * Returns: %TRUE if @self is ignoring case differences
 */
gboolean
sit_string_sorter_get_ignore_case (SitStringSorter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_SORTER (self), TRUE);

  return self->ignore_case;
}

/**
 * sit_string_sorter_set_ignore_case:
 * @self: a `SitStringSorter`
 * @ignore_case: %TRUE to ignore case differences
 *
 * Sets whether the sorter will ignore case differences.
 */
void
sit_string_sorter_set_ignore_case (SitStringSorter *self,
                                   gboolean         ignore_case)
{
  g_return_if_fail (SIT_IS_STRING_SORTER (self));

  if (self->ignore_case == ignore_case)
    return;

  self->ignore_case = ignore_case;

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                ignore_case ? SIT_SORTER_CHANGE_LESS_STRICT : SIT_SORTER_CHANGE_MORE_STRICT,
                                sit_string_sort_keys_new (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_IGNORE_CASE]);
}

/**
 * sit_string_sorter_get_collation:
 * @self: a `SitStringSorter`
 *
 * Gets which collation method the sorter uses.
 *
 * Returns: The collation method
 *
 * Since: 4.10
 */
SitCollation
sit_string_sorter_get_collation (SitStringSorter *self)
{
  g_return_val_if_fail (SIT_IS_STRING_SORTER (self), SIT_COLLATION_UNICODE);

  return self->collation;
}

/**
 * sit_string_sorter_set_collation:
 * @self: a `SitStringSorter`
 * @collation: the collation method
 *
 * Sets the collation method to use for sorting.
 *
 * Since: 4.10
 */
void
sit_string_sorter_set_collation (SitStringSorter *self,
                                 SitCollation     collation)
{
  g_return_if_fail (SIT_IS_STRING_SORTER (self));

  if (self->collation == collation)
    return;

  self->collation = collation;

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_DIFFERENT,
                                sit_string_sort_keys_new (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_COLLATION]);
}
