/* gtkconstraintequationprivate.h: Constraint expressions and variables
 * Copyright 2019  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * Author: Emmanuele Bassi
 */

#pragma once

#include "sitconstrainttypesprivate.h"

G_BEGIN_DECLS

SitConstraintVariable *
sit_constraint_variable_new (const char *prefix,
                             const char *name);

SitConstraintVariable *
sit_constraint_variable_new_dummy (const char *name);

SitConstraintVariable *
sit_constraint_variable_new_objective (const char *name);

SitConstraintVariable *
sit_constraint_variable_new_slack (const char *name);

SitConstraintVariable *
sit_constraint_variable_ref (SitConstraintVariable *variable);

void
sit_constraint_variable_unref (SitConstraintVariable *variable);

void
sit_constraint_variable_set_value (SitConstraintVariable *variable,
                                   double value);

double
sit_constraint_variable_get_value (const SitConstraintVariable *variable);

char *
sit_constraint_variable_to_string (const SitConstraintVariable *variable);

gboolean
sit_constraint_variable_is_external (const SitConstraintVariable *variable);

gboolean
sit_constraint_variable_is_pivotable (const SitConstraintVariable *variable);

gboolean
sit_constraint_variable_is_restricted (const SitConstraintVariable *variable);

gboolean
sit_constraint_variable_is_dummy (const SitConstraintVariable *variable);

typedef struct {
  SitConstraintVariable *first;
  SitConstraintVariable *second;
} SitConstraintVariablePair;

SitConstraintVariablePair *
sit_constraint_variable_pair_new (SitConstraintVariable *first,
                                  SitConstraintVariable *second);

void
sit_constraint_variable_pair_free (SitConstraintVariablePair *pair);

typedef struct _SitConstraintVariableSet        SitConstraintVariableSet;

SitConstraintVariableSet *
sit_constraint_variable_set_new (void);

void
sit_constraint_variable_set_free (SitConstraintVariableSet *set);

gboolean
sit_constraint_variable_set_add (SitConstraintVariableSet *set,
                                 SitConstraintVariable *variable);

gboolean
sit_constraint_variable_set_remove (SitConstraintVariableSet *set,
                                    SitConstraintVariable *variable);

gboolean
sit_constraint_variable_set_is_empty (SitConstraintVariableSet *set);

gboolean
sit_constraint_variable_set_is_singleton (SitConstraintVariableSet *set);

int
sit_constraint_variable_set_size (SitConstraintVariableSet *set);

typedef struct {
  /*< private >*/
  gpointer dummy1;
  gpointer dummy2;
  gint64 dummy3;
} SitConstraintVariableSetIter;

void
sit_constraint_variable_set_iter_init (SitConstraintVariableSetIter *iter,
                                       SitConstraintVariableSet *set);

gboolean
sit_constraint_variable_set_iter_next (SitConstraintVariableSetIter *iter,
                                       SitConstraintVariable **variable_p);

SitConstraintExpression *
sit_constraint_expression_new (double constant);

SitConstraintExpression *
sit_constraint_expression_new_from_variable (SitConstraintVariable *variable);

SitConstraintExpression *
sit_constraint_expression_ref (SitConstraintExpression *expression);

void
sit_constraint_expression_unref (SitConstraintExpression *expression);

SitConstraintExpression *
sit_constraint_expression_clone (SitConstraintExpression *expression);

void
sit_constraint_expression_set_constant (SitConstraintExpression *expression,
                                        double constant);
double
sit_constraint_expression_get_constant (const SitConstraintExpression *expression);

gboolean
sit_constraint_expression_is_constant (const SitConstraintExpression *expression);

void
sit_constraint_expression_add_expression (SitConstraintExpression *a_expr,
                                          SitConstraintExpression *b_expr,
                                          double n,
                                          SitConstraintVariable *subject,
                                          SitConstraintSolver *solver);

void
sit_constraint_expression_add_variable (SitConstraintExpression *expression,
                                        SitConstraintVariable *variable,
                                        double coefficient,
                                        SitConstraintVariable *subject,
                                        SitConstraintSolver *solver);

void
sit_constraint_expression_remove_variable (SitConstraintExpression *expression,
                                           SitConstraintVariable *variable);

void
sit_constraint_expression_set_variable (SitConstraintExpression *expression,
                                        SitConstraintVariable *variable,
                                        double coefficient);

double
sit_constraint_expression_get_coefficient (SitConstraintExpression *expression,
                                           SitConstraintVariable *variable);

char *
sit_constraint_expression_to_string (const SitConstraintExpression *expression);

double
sit_constraint_expression_new_subject (SitConstraintExpression *expression,
                                       SitConstraintVariable *subject);

void
sit_constraint_expression_change_subject (SitConstraintExpression *expression,
                                          SitConstraintVariable *old_subject,
                                          SitConstraintVariable *new_subject);

void
sit_constraint_expression_substitute_out (SitConstraintExpression *expression,
                                          SitConstraintVariable *out_var,
                                          SitConstraintExpression *expr,
                                          SitConstraintVariable *subject,
                                          SitConstraintSolver *solver);

SitConstraintVariable *
sit_constraint_expression_get_pivotable_variable (SitConstraintExpression *expression);

SitConstraintExpression *
sit_constraint_expression_plus_constant (SitConstraintExpression *expression,
                                         double constant);

SitConstraintExpression *
sit_constraint_expression_minus_constant (SitConstraintExpression *expression,
                                          double constant);

SitConstraintExpression *
sit_constraint_expression_plus_variable (SitConstraintExpression *expression,
                                         SitConstraintVariable *variable);

SitConstraintExpression *
sit_constraint_expression_minus_variable (SitConstraintExpression *expression,
                                          SitConstraintVariable *variable);

SitConstraintExpression *
sit_constraint_expression_multiply_by (SitConstraintExpression *expression,
                                       double factor);

SitConstraintExpression *
sit_constraint_expression_divide_by (SitConstraintExpression *expression,
                                     double factor);

struct _SitConstraintExpressionBuilder
{
  /*< private >*/
  gpointer dummy1;
  gpointer dummy2;
  int dummy3;
};

void
sit_constraint_expression_builder_init (SitConstraintExpressionBuilder *builder,
                                        SitConstraintSolver *solver);

void
sit_constraint_expression_builder_term (SitConstraintExpressionBuilder *builder,
                                        SitConstraintVariable *term);

void
sit_constraint_expression_builder_plus (SitConstraintExpressionBuilder *builder);

void
sit_constraint_expression_builder_minus (SitConstraintExpressionBuilder *builder);

void
sit_constraint_expression_builder_divide_by (SitConstraintExpressionBuilder *builder);

void
sit_constraint_expression_builder_multiply_by (SitConstraintExpressionBuilder *builder);

void
sit_constraint_expression_builder_constant (SitConstraintExpressionBuilder *builder,
                                            double value);

SitConstraintExpression *
sit_constraint_expression_builder_finish (SitConstraintExpressionBuilder *builder) G_GNUC_WARN_UNUSED_RESULT;

/*< private >
 * SitConstraintExpressionIter:
 *
 * An iterator object for terms inside a `SitConstraintExpression`.
 */
typedef struct {
  /*< private >*/
  gpointer dummy1;
  gpointer dummy2;
  gint64 dummy3;
} SitConstraintExpressionIter;

void
sit_constraint_expression_iter_init (SitConstraintExpressionIter *iter,
                                     SitConstraintExpression *equation);

gboolean
sit_constraint_expression_iter_next (SitConstraintExpressionIter *iter,
                                     SitConstraintVariable **variable,
                                     double *coefficient);

gboolean
sit_constraint_expression_iter_prev (SitConstraintExpressionIter *iter,
                                     SitConstraintVariable **variable,
                                     double *coefficient);

G_END_DECLS
