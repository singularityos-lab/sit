/*
 * Copyright © 2020 Benjamin Otte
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

#include "sitboolfilter.h"

#include "sittypebuiltins.h"

/**
 * SitBoolFilter:
 *
 * Evaluates a boolean expression to determine whether to include items.
 */

struct _SitBoolFilter
{
  SitFilter parent_instance;

  gboolean invert;
  SitExpression *expression;
};

enum {
  PROP_0,
  PROP_EXPRESSION,
  PROP_INVERT,
  NUM_PROPERTIES
};

G_DEFINE_TYPE (SitBoolFilter, sit_bool_filter, SIT_TYPE_FILTER)

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static gboolean
sit_bool_filter_match (SitFilter *filter,
                       gpointer   item)
{
  SitBoolFilter *self = SIT_BOOL_FILTER (filter);
  GValue value = G_VALUE_INIT;
  gboolean result;

  if (self->expression == NULL ||
      !sit_expression_evaluate (self->expression, item, &value))
    return FALSE;
  result = g_value_get_boolean (&value);

  g_value_unset (&value);

  if (self->invert)
    result = !result;

  return result;
}

static SitFilterMatch
sit_bool_filter_get_strictness (SitFilter *filter)
{
  SitBoolFilter *self = SIT_BOOL_FILTER (filter);

  if (self->expression == NULL)
    return SIT_FILTER_MATCH_NONE;

  return SIT_FILTER_MATCH_SOME;
}

static void
sit_bool_filter_set_property (GObject      *object,
                              guint         prop_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitBoolFilter *self = SIT_BOOL_FILTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_bool_filter_set_expression (self, sit_value_get_expression (value));
      break;

    case PROP_INVERT:
      sit_bool_filter_set_invert (self, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void 
sit_bool_filter_get_property (GObject     *object,
                              guint        prop_id,
                              GValue      *value,
                              GParamSpec  *pspec)
{
  SitBoolFilter *self = SIT_BOOL_FILTER (object);

  switch (prop_id)
    {
    case PROP_EXPRESSION:
      sit_value_set_expression (value, self->expression);
      break;

    case PROP_INVERT:
      g_value_set_boolean (value, self->invert);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_bool_filter_dispose (GObject *object)
{
  SitBoolFilter *self = SIT_BOOL_FILTER (object);

  g_clear_pointer (&self->expression, sit_expression_unref);

  G_OBJECT_CLASS (sit_bool_filter_parent_class)->dispose (object);
}

static void
sit_bool_filter_class_init (SitBoolFilterClass *class)
{
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  filter_class->match = sit_bool_filter_match;
  filter_class->get_strictness = sit_bool_filter_get_strictness;

  object_class->get_property = sit_bool_filter_get_property;
  object_class->set_property = sit_bool_filter_set_property;
  object_class->dispose = sit_bool_filter_dispose;

  /**
   * SitBoolFilter:expression: (type SitExpression)
   *
   * The boolean expression to evaluate on each item.
   */
  properties[PROP_EXPRESSION] =
    sit_param_spec_expression ("expression", NULL, NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitBoolFilter:invert:
   *
   * If the expression result should be inverted.
   */
  properties[PROP_INVERT] =
      g_param_spec_boolean ("invert", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);
}

static void
sit_bool_filter_init (SitBoolFilter *self)
{
}

/**
 * sit_bool_filter_new:
 * @expression: (transfer full) (nullable): the expression to evaluate
 *
 * Creates a new bool filter.
 *
 * Returns: a new `SitBoolFilter`
 */
SitBoolFilter *
sit_bool_filter_new (SitExpression *expression)
{
  SitBoolFilter *result;

  result = g_object_new (SIT_TYPE_BOOL_FILTER,
                         "expression", expression,
                         NULL);

  g_clear_pointer (&expression, sit_expression_unref);

  return result;
}

/**
 * sit_bool_filter_get_expression:
 * @self: a bool filter
 *
 * Gets the expression that the filter evaluates for
 * each item.
 *
 * Returns: (transfer none) (nullable): the expression
 */
SitExpression *
sit_bool_filter_get_expression (SitBoolFilter *self)
{
  g_return_val_if_fail (SIT_IS_BOOL_FILTER (self), NULL);

  return self->expression;
}

/**
 * sit_bool_filter_set_expression:
 * @self: a bool filter
 * @expression: (nullable): the expression
 *
 * Sets the expression that the filter uses to check if items
 * should be filtered.
 *
 * The expression must have a value type of `G_TYPE_BOOLEAN`.
 */
void
sit_bool_filter_set_expression (SitBoolFilter *self,
                                SitExpression *expression)
{
  g_return_if_fail (SIT_IS_BOOL_FILTER (self));
  g_return_if_fail (expression == NULL || sit_expression_get_value_type (expression) == G_TYPE_BOOLEAN);

  if (self->expression == expression)
    return;

  g_clear_pointer (&self->expression, sit_expression_unref);
  if (expression)
    self->expression = sit_expression_ref (expression);

  sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_DIFFERENT_REWATCH);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EXPRESSION]);
}

/**
 * sit_bool_filter_get_invert:
 * @self: a bool filter
 *
 * Returns whether the filter inverts the expression.
 *
 * Returns: true if the filter inverts
 */
gboolean
sit_bool_filter_get_invert (SitBoolFilter *self)
{
  g_return_val_if_fail (SIT_IS_BOOL_FILTER (self), TRUE);

  return self->invert;
}

/**
 * sit_bool_filter_set_invert:
 * @self: a bool filter
 * @invert: true to invert
 *
 * Sets whether the filter should invert the expression.
 */
void
sit_bool_filter_set_invert (SitBoolFilter *self,
                            gboolean       invert)
{
  g_return_if_fail (SIT_IS_BOOL_FILTER (self));

  if (self->invert == invert)
    return;

  self->invert = invert;

  sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_DIFFERENT);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_INVERT]);
}

