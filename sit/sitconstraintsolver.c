/* sitconstraintsolver.c: Constraint solver based on the Cassowary method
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

/*< private >
 *  SitConstraintSolver
 *
 * SitConstraintSolver is an object that encodes constraints into a tableau
 * of linear equations and solves them, using an incremental optimization
 * algorithm known as the "Cassowary Linear Arithmetic Constraint Solving
 * Algorithm" (Badros, Borning & Stuckey 2001).
 *
 * Each constraint is expressed as a linear equation, whose terms are variables
 * containing widget attributes like the width, height, or position; the simplex
 * solver takes all the constraints and incrementally optimizes the tableau to
 * replace known terms; additionally, the algorithm will try to assign a value
 * to all remaining variables in order to satisfy the various constraints.
 *
 * Each constraint is given a "strength", which determines whether satisfying
 * the constraint is required in order to solve the tableau or not.
 *
 * A typical example of SitConstraintSolver use is solving the following
 * system of constraints:
 *
 *  - [required] right = left + 10
 *  - [required] right ≤ 100
 *  - [required] middle = left + right / 2
 *  - [required] left ≥ 0
 *
 * Once we create a SitConstraintSolver instance, we need to create the
 * various variables and expressions that represent the values we want to
 * compute and the constraints we wish to impose on the solutions:
 *
 * |[
 *   SitConstraintSolver *solver = sit_constraint_solver_new ();
 *
 *   // Our variables
 *   SitConstraintVariable *left =
 *     sit_constraint_solver_create_variable (solver, NULL, "left", 0.0);
 *   SitConstraintVariable *middle =
 *     sit_constraint_solver_create_variable (solver, NULL, "middle", 0.0);
 *   SitConstraintVariable *right  =
 *     sit_constraint_solver_create_variable (solver, NULL, "right", 0.0);
 *
 *   // Our constraints
 *   SitConstraintExpressionBuilder builder;
 *   SitConstraintExpression *e;
 *
 *   // right = left + 10
 *   sit_constraint_expression_builder_init (&builder, solver);
 *   sit_constraint_expression_builder_term (&builder, left);
 *   sit_constraint_expression_builder_plus (&builder);
 *   sit_constraint_expression_builder_constant (&builder, 10.0);
 *   e = sit_constraint_expression_builder_finish (&builder);
 *   sit_constraint_solver_add_constraint (solver,
 *                                         right, SIT_CONSTRAINT_RELATION_EQ, e,
 *                                         SIT_CONSTRAINT_STRENGTH_REQUIRED);
 *
 *   // right ≤ 100
 *   sit_constraint_expression_builder_constant (&builder, 100.0);
 *   e = sit_constraint_expression_builder_finish (&builder);
 *   sit_constraint_solver_add_constraint (solver,
 *                                         right, SIT_CONSTRAINT_RELATION_LE, e,
 *                                         SIT_CONSTRAINT_STRENGTH_REQUIRED);
 *
 *   // middle = (left + right) / 2
 *   sit_constraint_expression_builder_term (&builder, left);
 *   sit_constraint_expression_builder_plus (&builder)
 *   sit_constraint_expression_builder_term (&builder, right);
 *   sit_constraint_expression_builder_divide_by (&builder);
 *   sit_constraint_expression_builder_constant (&builder, 2.0);
 *   e = sit_constraint_expression_builder_finish (&builder);
 *   sit_constraint_solver_add_constraint (solver
 *                                         middle, SIT_CONSTRAINT_RELATION_EQ, e,
 *                                         SIT_CONSTRAINT_STRENGTH_REQUIRED);
 *
 *   // left ≥ 0
 *   sit_constraint_expression_builder_constant (&builder, 0.0);
 *   e = sit_constraint_expression_builder_finish (&builder);
 *   sit_constraint_solver_add_constraint (solver,
 *                                         left, SIT_CONSTRAINT_RELATION_GE, e,
 *                                         SIT_CONSTRAINT_STRENGTH_REQUIRED);
 * ]|
 *
 * Now that we have all our constraints in place, suppose we wish to find
 * the values of `left` and `right` if we specify the value of `middle`. In
 * order to do that, we need to add an additional "stay" constraint, i.e.
 * a constraint that tells the solver to optimize for the solution that keeps
 * the variable in place:
 *
 * |[
 *   // Set the value first
 *   sit_constraint_variable_set_value (middle, 45.0);
 *   // and then add the stay constraint, with a weak strength
 *   sit_constraint_solver_add_stay_variable (solver, middle, SIT_CONSTRAINT_STRENGTH_WEAK);
 * ]|
 *
 * SitConstraintSolver incrementally solves the system every time a constraint
 * is added or removed, so it's possible to query the values of the variables
 * immediately afterward:
 *
 * |[
 *   double left_val = sit_constraint_variable_get_value (left);
 *   double right_val = sit_constraint_variable_get_value (right);
 *   double middle_val = sit_constraint_variable_get_value (middle);
 *
 *   // These are the values computed by the solver:
 *   g_assert_cmpfloat_with_epsilon (left_val, 40.0, 0.001);
 *   g_assert_cmpfloat_with_epsilon (middle_val, 45.0, 0.001);
 *   g_assert_cmpfloat_with_epsilon (right_val, 50.0, 0.001);
 * ]|
 *
 * As you can see:
 *
 *  - the middle value hasn't changed
 *  - the left value is ≥ 0
 *  - the right value is ≤ 100
 *  - the right value is left + 10
 *  - the middle value is (left + right) / 2.0
 *
 * For more information about the Cassowary constraint solving algorithm and
 * toolkit, see the following papers:
 *
 *  - Badros G & Borning A, 1998, 'Cassowary Linear Arithmetic Constraint
 *    Solving Algorithm: Interface and Implementation', Technical Report
 *    UW-CSE-98-06-04, June 1998 (revised July 1999)
 *    https://constraints.cs.washington.edu/cassowary/cassowary-tr.pdf
 *  - Badros G, Borning A & Stuckey P, 2001, 'Cassowary Linear Arithmetic
 *    Constraint Solving Algorithm', ACM Transactions on Computer-Human
 *    Interaction, vol. 8 no. 4, December 2001, pages 267-306
 *    https://constraints.cs.washington.edu/solvers/cassowary-tochi.pdf
 *
 * The following implementation is based on these projects:
 *
 *  - the original [C++ implementation](https://sourceforge.net/projects/cassowary/)
 *  - the JavaScript port [Cassowary.js](https://github.com/slightlyoff/cassowary.js)
 *  - the Python port [Cassowary](https://github.com/pybee/cassowary)
 */

#include "config.h"

#include "sitconstraintsolverprivate.h"
#include "sitconstraintexpressionprivate.h"

#include "sitdebug.h"
#include "sitprivate.h"

#include <glib.h>
#include <string.h>
#include <math.h>
#include <float.h>

struct _SitConstraintRef
{
  /* The constraint's normal form inside the solver:
   *
   *   x - (y × coefficient + constant) = 0
   *
   * We only use equalities, and replace inequalities with slack
   * variables.
   */
  SitConstraintExpression *expression;

  /* A constraint variable, only used by stay and edit constraints */
  SitConstraintVariable *variable;

  /* The original relation used when creating the constraint */
  SitConstraintRelation relation;

  /* The strength of the constraint; this value is used to strengthen
   * or weaken a constraint weight in the tableau when coming to a
   * solution
   */
  int strength;

  SitConstraintSolver *solver;

  guint is_edit : 1;
  guint is_stay : 1;
};

typedef struct {
  SitConstraintRef *constraint;

  SitConstraintVariable *eplus;
  SitConstraintVariable *eminus;

  double prev_constant;
} EditInfo;

typedef struct {
  SitConstraintRef *constraint;
} StayInfo;

struct _SitConstraintSolver
{
  GObject parent_instance;

  /* HashTable<Variable, VariableSet>; owns keys and values */
  GHashTable *columns;
  /* HashTable<Variable, Expression>; owns keys and values */
  GHashTable *rows;

  /* Set<Variable>; does not own keys */
  GHashTable *external_rows;
  /* Set<Variable>; does not own keys */
  GHashTable *external_parametric_vars;

  /* Vec<Variable> */
  GPtrArray *infeasible_rows;
  /* Vec<VariablePair>; owns the pair */
  GPtrArray *stay_error_vars;

  /* HashTable<Constraint, VariableSet>; owns the set */
  GHashTable *error_vars;
  /* HashTable<Constraint, Variable> */
  GHashTable *marker_vars;

  /* HashTable<Variable, EditInfo>; does not own keys, but owns values */
  GHashTable *edit_var_map;
  /* HashTable<Variable, StayInfo>; does not own keys, but owns values */
  GHashTable *stay_var_map;

  SitConstraintVariable *objective;

  /* Set<Constraint>; owns the key */
  GHashTable *constraints;

  /* Counters */
  int var_counter;
  int slack_counter;
  int artificial_counter;
  int dummy_counter;
  int optimize_count;
  int freeze_count;

  /* Bitfields; keep at the end */
  guint auto_solve : 1;
  guint needs_solving : 1;
  guint in_edit_phase : 1;
};

static void sit_constraint_ref_free (SitConstraintRef *ref);
static void edit_info_free (gpointer data);

G_DEFINE_TYPE (SitConstraintSolver, sit_constraint_solver, G_TYPE_OBJECT)

static void
sit_constraint_solver_finalize (GObject *gobject)
{
  SitConstraintSolver *self = SIT_CONSTRAINT_SOLVER (gobject);

  g_hash_table_remove_all (self->constraints);
  g_clear_pointer (&self->constraints, g_hash_table_unref);

  g_clear_pointer (&self->stay_error_vars, g_ptr_array_unref);
  g_clear_pointer (&self->infeasible_rows, g_ptr_array_unref);

  g_clear_pointer (&self->external_rows, g_hash_table_unref);
  g_clear_pointer (&self->external_parametric_vars, g_hash_table_unref);
  g_clear_pointer (&self->error_vars, g_hash_table_unref);
  g_clear_pointer (&self->marker_vars, g_hash_table_unref);
  g_clear_pointer (&self->edit_var_map, g_hash_table_unref);
  g_clear_pointer (&self->stay_var_map, g_hash_table_unref);

  g_clear_pointer (&self->rows, g_hash_table_unref);
  g_clear_pointer (&self->columns, g_hash_table_unref);

  G_OBJECT_CLASS (sit_constraint_solver_parent_class)->finalize (gobject);
}

static void
sit_constraint_solver_class_init (SitConstraintSolverClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = sit_constraint_solver_finalize;
}

static void
sit_constraint_solver_init (SitConstraintSolver *self)
{
  self->columns =
    g_hash_table_new_full (NULL, NULL,
                           (GDestroyNotify) sit_constraint_variable_unref,
                           (GDestroyNotify) sit_constraint_variable_set_free);

  self->rows =
    g_hash_table_new_full (NULL, NULL,
                           (GDestroyNotify) sit_constraint_variable_unref,
                           (GDestroyNotify) sit_constraint_expression_unref);

  self->external_rows = g_hash_table_new (NULL, NULL);

  self->external_parametric_vars = g_hash_table_new (NULL, NULL);

  self->infeasible_rows = g_ptr_array_new ();

  self->stay_error_vars =
    g_ptr_array_new_with_free_func ((GDestroyNotify) sit_constraint_variable_pair_free);

  self->error_vars =
    g_hash_table_new_full (NULL, NULL,
                           NULL,
                           (GDestroyNotify) sit_constraint_variable_set_free);

  self->marker_vars = g_hash_table_new (NULL, NULL);

  self->edit_var_map = g_hash_table_new_full (NULL, NULL,
                                              NULL,
                                              edit_info_free);

  self->stay_var_map = g_hash_table_new_full (NULL, NULL,
                                              NULL,
                                              g_free);

  /* The rows table owns the objective variable */
  self->objective = sit_constraint_variable_new_objective ("Z");
  g_hash_table_insert (self->rows,
                       self->objective,
                       sit_constraint_expression_new (0.0));

  self->constraints =
    g_hash_table_new_full (NULL, NULL,
                           (GDestroyNotify) sit_constraint_ref_free,
                           NULL);

  self->slack_counter = 0;
  self->dummy_counter = 0;
  self->artificial_counter = 0;
  self->freeze_count = 0;

  self->needs_solving = FALSE;
  self->auto_solve = TRUE;
}

static void
sit_constraint_ref_free (SitConstraintRef *self)
{
  sit_constraint_solver_remove_constraint (self->solver, self);

  sit_constraint_expression_unref (self->expression);

  if (self->is_edit || self->is_stay)
    {
      g_assert (self->variable != NULL);
      sit_constraint_variable_unref (self->variable);
    }

  g_free (self);
}

static gboolean
sit_constraint_ref_is_inequality (const SitConstraintRef *self)
{
  return self->relation != SIT_CONSTRAINT_RELATION_EQ;
}

static gboolean
sit_constraint_ref_is_required (const SitConstraintRef *self)
{
  return self->strength == SIT_CONSTRAINT_STRENGTH_REQUIRED;
}

static const char *relations[] = {
  "<=",
  "==",
  ">=",
};

static const char *
relation_to_string (SitConstraintRelation r)
{
  return relations[r + 1];
}

static const char *
strength_to_string (int s)
{
  if (s >= SIT_CONSTRAINT_STRENGTH_STRONG)
    return "strong";

  if (s >= SIT_CONSTRAINT_STRENGTH_MEDIUM)
    return "medium";

  return "weak";
}

static char *
sit_constraint_ref_to_string (const SitConstraintRef *self)
{
  GString *buf = g_string_new (NULL);
  char *str;

  if (self->is_stay)
    g_string_append (buf, "[stay]");
  else if (self->is_edit)
    g_string_append (buf, "[edit]");

  str = sit_constraint_expression_to_string (self->expression);
  g_string_append (buf, str);
  g_free (str);

  g_string_append_c (buf, ' ');
  g_string_append (buf, relation_to_string (self->relation));
  g_string_append (buf, " 0.0");

  if (sit_constraint_ref_is_required (self))
    g_string_append (buf, " [strength:required]");
  else
    g_string_append_printf (buf, " [strength:%d (%s)]",
                            self->strength,
                            strength_to_string (self->strength));

  return g_string_free (buf, FALSE);
}

static SitConstraintVariableSet *
sit_constraint_solver_get_column_set (SitConstraintSolver *self,
                                      SitConstraintVariable *param_var)
{
  return g_hash_table_lookup (self->columns, param_var);
}

static gboolean
sit_constraint_solver_column_has_key (SitConstraintSolver *self,
                                      SitConstraintVariable *subject)
{
  return g_hash_table_contains (self->columns, subject);
}

static void
sit_constraint_solver_insert_column_variable (SitConstraintSolver *self,
                                              SitConstraintVariable *param_var,
                                              SitConstraintVariable *row_var)
{
  SitConstraintVariableSet *cset = g_hash_table_lookup (self->columns, param_var);

  if (cset == NULL)
    {
      cset = sit_constraint_variable_set_new ();
      g_hash_table_insert (self->columns, sit_constraint_variable_ref (param_var), cset);
    }

  if (row_var != NULL)
    sit_constraint_variable_set_add (cset, row_var);
}

static void
sit_constraint_solver_insert_error_variable (SitConstraintSolver *self,
                                             SitConstraintRef *constraint,
                                             SitConstraintVariable *variable)
{
  SitConstraintVariableSet *cset = g_hash_table_lookup (self->error_vars, constraint);

  if (cset == NULL)
    {
      cset = sit_constraint_variable_set_new ();
      g_hash_table_insert (self->error_vars, constraint, cset);
    }

  sit_constraint_variable_set_add (cset, variable);
}

static void
sit_constraint_solver_reset_stay_constants (SitConstraintSolver *self)
{
  int i;

  for (i = 0; i < self->stay_error_vars->len; i++)
    {
      SitConstraintVariablePair *pair = g_ptr_array_index (self->stay_error_vars, i);
      SitConstraintExpression *expression;

      expression = g_hash_table_lookup (self->rows, pair->first);

      if (expression == NULL)
        expression = g_hash_table_lookup (self->rows, pair->second);

      if (expression != NULL)
        sit_constraint_expression_set_constant (expression, 0.0);
    }
}

static void
sit_constraint_solver_set_external_variables (SitConstraintSolver *self)
{
  GHashTableIter iter;
  gpointer key_p;

  g_hash_table_iter_init (&iter, self->external_parametric_vars);
  while (g_hash_table_iter_next (&iter, &key_p, NULL))
    {
      SitConstraintVariable *variable = key_p;

      if (g_hash_table_contains (self->rows, variable))
        continue;

      sit_constraint_variable_set_value (variable, 0.0);
    }

  g_hash_table_iter_init (&iter, self->external_rows);
  while (g_hash_table_iter_next (&iter, &key_p, NULL))
    {
      SitConstraintVariable *variable = key_p;
      SitConstraintExpression *expression;
      double constant;

      expression = g_hash_table_lookup (self->rows, variable);
      constant = sit_constraint_expression_get_constant (expression);

      sit_constraint_variable_set_value (variable, constant);
    }

  self->needs_solving = FALSE;
}

static void
sit_constraint_solver_add_row (SitConstraintSolver *self,
                               SitConstraintVariable *variable,
                               SitConstraintExpression *expression)
{
  SitConstraintExpressionIter iter;
  SitConstraintVariable *t_v;
  double t_c;

  g_hash_table_insert (self->rows,
                       sit_constraint_variable_ref (variable),
                       sit_constraint_expression_ref (expression));

  sit_constraint_expression_iter_init (&iter, expression);
  while (sit_constraint_expression_iter_next (&iter, &t_v, &t_c))
    {
      sit_constraint_solver_insert_column_variable (self, t_v, variable);

      if (sit_constraint_variable_is_external (t_v))
        g_hash_table_add (self->external_parametric_vars, t_v);
    }

  if (sit_constraint_variable_is_external (variable))
    g_hash_table_add (self->external_rows, variable);
}

static void
sit_constraint_solver_remove_column (SitConstraintSolver *self,
                                     SitConstraintVariable *variable)
{
  SitConstraintVariable *v;
  SitConstraintVariableSetIter iter;
  SitConstraintVariableSet *cset;

  /* Take a reference on the variable, as we're going to remove it
   * from various maps and we want to guarantee the pointer is
   * valid until we leave this function
   */
  sit_constraint_variable_ref (variable);

  cset = g_hash_table_lookup (self->columns, variable);
  if (cset == NULL)
    goto out;

  sit_constraint_variable_set_iter_init (&iter, cset);
  while (sit_constraint_variable_set_iter_next (&iter, &v))
    {
      SitConstraintExpression *e = g_hash_table_lookup (self->rows, v);

      sit_constraint_expression_remove_variable (e, variable);
    }

  g_hash_table_remove (self->columns, variable);

out:
  if (sit_constraint_variable_is_external (variable))
    {
      g_hash_table_remove (self->external_rows, variable);
      g_hash_table_remove (self->external_parametric_vars, variable);
    }

  sit_constraint_variable_unref (variable);
}

void
sit_constraint_solver_remove_unused_variable (SitConstraintSolver   *self,
                                              SitConstraintVariable *variable)
{
  SitConstraintVariableSet *set;

  if (g_hash_table_contains (self->rows, variable))
    return;

  set = g_hash_table_lookup (self->columns, variable);
  if (set != NULL && !sit_constraint_variable_set_is_empty (set))
    return;

  sit_constraint_solver_remove_column (self, variable);
}

static SitConstraintExpression *
sit_constraint_solver_remove_row (SitConstraintSolver *self,
                                  SitConstraintVariable *variable,
                                  gboolean free_res)
{
  SitConstraintExpression *e;
  SitConstraintExpressionIter iter;
  SitConstraintVariable *t_v;
  double t_c;

  e = g_hash_table_lookup (self->rows, variable);
  g_assert (e != NULL);

  sit_constraint_expression_ref (e);

  sit_constraint_expression_iter_init (&iter, e);
  while (sit_constraint_expression_iter_next (&iter, &t_v, &t_c))
    {
      SitConstraintVariableSet *cset = g_hash_table_lookup (self->columns, t_v);

      if (cset != NULL)
        sit_constraint_variable_set_remove (cset, variable);
    }

  g_ptr_array_remove (self->infeasible_rows, variable);

  if (sit_constraint_variable_is_external (variable))
    g_hash_table_remove (self->external_rows, variable);

  g_hash_table_remove (self->rows, variable);

  if (free_res)
    {
      sit_constraint_expression_unref (e);
      return NULL;
    }

  return e;
}

/*< private >
 * sit_constraint_solver_substitute_out:
 * @self: a `SitConstraintSolver`
 * @old_variable: a `SitConstraintVariable`
 * @expression: a `SitConstraintExpression`
 *
 * Replaces @old_variable in every row of the tableau with @expression.
 */
static void
sit_constraint_solver_substitute_out (SitConstraintSolver *self,
                                      SitConstraintVariable *old_variable,
                                      SitConstraintExpression *expression)
{
  SitConstraintVariableSet *cset = g_hash_table_lookup (self->columns, old_variable);
  if (cset != NULL)
    {
      SitConstraintVariableSetIter iter;
      SitConstraintVariable *v;

      sit_constraint_variable_set_iter_init (&iter, cset);
      while (sit_constraint_variable_set_iter_next (&iter, &v))
        {
          SitConstraintExpression *row = g_hash_table_lookup (self->rows, v);

          sit_constraint_expression_substitute_out (row, old_variable, expression, v, self);

          if (sit_constraint_variable_is_restricted (v) &&
              sit_constraint_expression_get_constant (row) < 0)
            g_ptr_array_add (self->infeasible_rows, v);
        }
    }

  if (sit_constraint_variable_is_external (old_variable))
    {
      g_hash_table_add (self->external_rows, old_variable);
      g_hash_table_remove (self->external_parametric_vars, old_variable);
    }

  g_hash_table_remove (self->columns, old_variable);
}

/*< private >
 * sit_constraint_solver_pivot:
 * @self: a `SitConstraintSolver`
 * @entry_var: a `SitConstraintVariable`
 * @exit_var: a `SitConstraintVariable`
 *
 * Pivots the `SitConstraintSolver`.
 *
 * This function will move @entry_var into the basis of the tableau,
 * making it a basic variable; and move @exit_var out of the basis of
 * the tableau, making it a parametric variable.
 */
static void
sit_constraint_solver_pivot (SitConstraintSolver *self,
                             SitConstraintVariable *entry_var,
                             SitConstraintVariable *exit_var)
{
  SitConstraintExpression *expr;

  if (entry_var != NULL)
    sit_constraint_variable_ref (entry_var);
  else
    g_critical ("INTERNAL: invalid entry variable during pivot");

  if (exit_var != NULL)
    sit_constraint_variable_ref (exit_var);
  else
    g_critical ("INTERNAL: invalid exit variable during pivot");

  /* We keep a reference to the expression */
  expr = sit_constraint_solver_remove_row (self, exit_var, FALSE);

  sit_constraint_expression_change_subject (expr, exit_var, entry_var);
  sit_constraint_solver_substitute_out (self, entry_var, expr);

  if (sit_constraint_variable_is_external (entry_var))
    g_hash_table_remove (self->external_parametric_vars, entry_var);

  sit_constraint_solver_add_row (self, entry_var, expr);

  sit_constraint_variable_unref (entry_var);
  sit_constraint_variable_unref (exit_var);
  sit_constraint_expression_unref (expr);
}

static void
sit_constraint_solver_optimize (SitConstraintSolver *self,
                                SitConstraintVariable *z)
{
  SitConstraintVariable *entry = NULL, *exit = NULL;
  SitConstraintExpression *z_row = g_hash_table_lookup (self->rows, z);
  gint64 start_time = g_get_monotonic_time ();

  g_assert (z_row != NULL);

  self->optimize_count += 1;

  if (SIT_DEBUG_CHECK (CONSTRAINTS))
    {
      char *str = sit_constraint_variable_to_string (z);
      g_message ("optimize: %s", str);
      g_free (str);
    }

  while (TRUE)
    {
      SitConstraintVariableSet *column_vars;
      SitConstraintVariableSetIter viter;
      SitConstraintExpressionIter eiter;
      SitConstraintVariable *t_v, *v;
      double t_c;
      double objective_coefficient = 0.0;
      double min_ratio;

      sit_constraint_expression_iter_init (&eiter, z_row);
      while (sit_constraint_expression_iter_prev (&eiter, &t_v, &t_c))
        {
          if (sit_constraint_variable_is_pivotable (t_v) && t_c < objective_coefficient)
            {
              entry = t_v;
              objective_coefficient = t_c;
              break;
            }
        }

      if (objective_coefficient >= -1e-8)
        break;

      min_ratio = DBL_MAX;

      column_vars = sit_constraint_solver_get_column_set (self, entry);
      sit_constraint_variable_set_iter_init (&viter, column_vars);
      while (sit_constraint_variable_set_iter_next (&viter, &v))
        {
          if (sit_constraint_variable_is_pivotable (v))
            {
              SitConstraintExpression *expr = g_hash_table_lookup (self->rows, v);
              double coeff = sit_constraint_expression_get_coefficient (expr, entry);

              if (coeff < 0.0)
                {
                  double constant = sit_constraint_expression_get_constant (expr);

                  double r = -1.0 * constant / coeff;
                  if (r < min_ratio)
                    {
                      min_ratio = r;
                      exit = v;
                    }
                }
            }
        }

      if (min_ratio == DBL_MAX)
        {
          SIT_DEBUG (CONSTRAINTS, "Unbounded objective variable during optimization");
          break;
        }

      if (SIT_DEBUG_CHECK (CONSTRAINTS))
        {
          char *entry_s = sit_constraint_variable_to_string (entry);
          char *exit_s = sit_constraint_variable_to_string (exit);
          g_message ("pivot(entry: %s, exit: %s)", entry_s, exit_s);
          g_free (entry_s);
          g_free (exit_s);
        }

      sit_constraint_solver_pivot (self, entry, exit);
    }

  SIT_DEBUG (CONSTRAINTS, "solver.optimize.time := %.3f ms (pass: %d)",
                          (float) (g_get_monotonic_time () - start_time) / 1000.f,
                          self->optimize_count);
}

/*< private >
 * sit_constraint_solver_new_expression:
 * @self: a `SitConstraintSolver`
 * @constraint: a `SitConstraintRef`
 * @eplus_p: (out) (optional): the positive error variable
 * @eminus_p: (out) (optional): the negative error variable
 * @prev_constant_p: the constant part of the @constraint's expression
 *
 * Creates a new expression for the @constraint, replacing
 * any basic variable with their expressions, and normalizing
 * the terms to avoid a negative constant.
 *
 * If the @constraint is not required, this function will add
 * error variables with the appropriate weight to the tableau.
 *
 * Returns: (transfer full): the new expression for the constraint
 */
static SitConstraintExpression *
sit_constraint_solver_new_expression (SitConstraintSolver *self,
                                      SitConstraintRef *constraint,
                                      SitConstraintVariable **eplus_p,
                                      SitConstraintVariable **eminus_p,
                                      double *prev_constant_p)
{
  SitConstraintExpression *cn_expr = constraint->expression;
  SitConstraintExpression *expr;
  SitConstraintExpressionIter eiter;
  SitConstraintVariable *t_v;
  double t_c;

  if (eplus_p != NULL)
    *eplus_p = NULL;
  if (eminus_p != NULL)
    *eminus_p = NULL;
  if (prev_constant_p != NULL)
    *prev_constant_p = 0.0;

  expr = sit_constraint_expression_new (sit_constraint_expression_get_constant (cn_expr));

  sit_constraint_expression_iter_init (&eiter, cn_expr);
  while (sit_constraint_expression_iter_next (&eiter, &t_v, &t_c))
    {
      SitConstraintExpression *e = g_hash_table_lookup (self->rows, t_v);

      if (e == NULL)
        sit_constraint_expression_add_variable (expr, t_v, t_c, NULL, self);
      else
        sit_constraint_expression_add_expression (expr, e, t_c, NULL, self);
    }

  if (sit_constraint_ref_is_inequality (constraint))
    {
      SitConstraintVariable *slack_var;

      /* If the constraint is an inequality, we add a slack variable to
       * turn it into an equality, e.g. from
       *
       *   expr ≥ 0
       *
       * to
       *
       *   expr - slack = 0
       *
       * Additionally, if the constraint is not required we add an
       * error variable with the weight of the constraint:
       *
       *   expr - slack + error = 0
       */
      self->slack_counter += 1;

      slack_var = sit_constraint_variable_new_slack ("s");
      sit_constraint_expression_set_variable (expr, slack_var, -1.0);
      sit_constraint_variable_unref (slack_var);

      g_hash_table_insert (self->marker_vars, constraint, slack_var);

      if (!sit_constraint_ref_is_required (constraint))
        {
          SitConstraintExpression *z_row;
          SitConstraintVariable *eminus;

          self->slack_counter += 1;

          eminus = sit_constraint_variable_new_slack ("em");
          sit_constraint_expression_set_variable (expr, eminus, 1.0);

          z_row = g_hash_table_lookup (self->rows, self->objective);
          sit_constraint_expression_set_variable (z_row, eminus, constraint->strength);

          sit_constraint_solver_insert_error_variable (self, constraint, eminus);
          sit_constraint_solver_note_added_variable (self, eminus, self->objective);
          sit_constraint_variable_unref (eminus);
        }
    }
  else
    {
      SitConstraintVariable *dummy_var;

      if (sit_constraint_ref_is_required (constraint))
        {
          /* If the constraint is required, we use a dummy marker variable;
           * the dummy won't be allowed to enter the basis of the tableau
           * when pivoting.
           */
          self->dummy_counter += 1;

          dummy_var = sit_constraint_variable_new_dummy ("dummy");

          if (eplus_p != NULL)
            *eplus_p = dummy_var;
          if (eminus_p != NULL)
            *eminus_p = dummy_var;
          if (prev_constant_p != NULL)
            *prev_constant_p = sit_constraint_expression_get_constant (cn_expr);

          sit_constraint_expression_set_variable (expr, dummy_var, 1.0);
          g_hash_table_insert (self->marker_vars, constraint, dummy_var);

          sit_constraint_variable_unref (dummy_var);
        }
      else
        {
          SitConstraintVariable *eplus, *eminus;
          SitConstraintExpression *z_row;

          /* Since the constraint is a non-required equality, we need to
           * add error variables around it, i.e. turn it from:
           *
           *   expr = 0
           *
           * to:
           *
           *   expr - eplus + eminus = 0
           */
          self->slack_counter += 1;

          eplus = sit_constraint_variable_new_slack ("ep");
          eminus = sit_constraint_variable_new_slack ("em");

          sit_constraint_expression_set_variable (expr, eplus, -1.0);
          sit_constraint_expression_set_variable (expr, eminus, 1.0);

          g_hash_table_insert (self->marker_vars, constraint, eplus);

          z_row = g_hash_table_lookup (self->rows, self->objective);

          sit_constraint_expression_set_variable (z_row, eplus, constraint->strength);
          sit_constraint_expression_set_variable (z_row, eminus, constraint->strength);
          sit_constraint_solver_note_added_variable (self, eplus, self->objective);
          sit_constraint_solver_note_added_variable (self, eminus, self->objective);

          sit_constraint_solver_insert_error_variable (self, constraint, eplus);
          sit_constraint_solver_insert_error_variable (self, constraint, eminus);

          if (constraint->is_stay)
            {
              g_ptr_array_add (self->stay_error_vars, sit_constraint_variable_pair_new (eplus, eminus));
            }
          else if (constraint->is_edit)
            {
              if (eplus_p != NULL)
                *eplus_p = eplus;
              if (eminus_p != NULL)
                *eminus_p = eminus;
              if (prev_constant_p != NULL)
                *prev_constant_p = sit_constraint_expression_get_constant (cn_expr);
            }

          sit_constraint_variable_unref (eplus);
          sit_constraint_variable_unref (eminus);
        }
    }

  if (sit_constraint_expression_get_constant (expr) < 0.0)
    sit_constraint_expression_multiply_by (expr, -1.0);

  return expr;
}

static void
sit_constraint_solver_dual_optimize (SitConstraintSolver *self)
{
  SitConstraintExpression *z_row = g_hash_table_lookup (self->rows, self->objective);
  gint64 start_time = g_get_monotonic_time ();

  /* We iterate until we don't have any more infeasible rows; the pivot()
   * at the end of the loop iteration may add or remove infeasible rows
   * as well
   */
  while (self->infeasible_rows->len != 0)
    {
      SitConstraintVariable *entry_var, *exit_var, *t_v;
      SitConstraintExpressionIter eiter;
      SitConstraintExpression *expr;
      double ratio, t_c;

      /* Pop the last element of the array */
      exit_var = g_ptr_array_index (self->infeasible_rows, self->infeasible_rows->len - 1);
      g_ptr_array_set_size (self->infeasible_rows, self->infeasible_rows->len - 1);

      expr = g_hash_table_lookup (self->rows, exit_var);
      if (expr == NULL)
        continue;

      if (sit_constraint_expression_get_constant (expr) >= 0.0)
        continue;

      ratio = DBL_MAX;
      entry_var = NULL;

      sit_constraint_expression_iter_init (&eiter, expr);
      while (sit_constraint_expression_iter_next (&eiter, &t_v, &t_c))
        {
          if (t_c > 0.0 && sit_constraint_variable_is_pivotable (t_v))
            {
              double zc = sit_constraint_expression_get_coefficient (z_row, t_v);
              double r = zc / t_c;

              if (r < ratio)
                {
                  entry_var = t_v;
                  ratio = r;
                }
            }
        }

      if (ratio == DBL_MAX)
        g_critical ("INTERNAL: ratio == DBL_MAX in dual_optimize");

      sit_constraint_solver_pivot (self, entry_var, exit_var);
    }

  SIT_DEBUG (CONSTRAINTS, "dual_optimize.time := %.3f ms",
                          (float) (g_get_monotonic_time () - start_time) / 1000.f);
}

static void
sit_constraint_solver_delta_edit_constant (SitConstraintSolver *self,
                                           double delta,
                                           SitConstraintVariable *plus_error_var,
                                           SitConstraintVariable *minus_error_var)
{
  SitConstraintExpression *plus_expr, *minus_expr;
  SitConstraintVariable *basic_var;
  SitConstraintVariableSet *column_set;
  SitConstraintVariableSetIter iter;

  plus_expr = g_hash_table_lookup (self->rows, plus_error_var);
  if (plus_expr != NULL)
    {
      double new_constant = sit_constraint_expression_get_constant (plus_expr) + delta;

      sit_constraint_expression_set_constant (plus_expr, new_constant);

      if (new_constant < 0.0)
        g_ptr_array_add (self->infeasible_rows, plus_error_var);

      return;
    }

  minus_expr = g_hash_table_lookup (self->rows, minus_error_var);
  if (minus_expr != NULL)
    {
      double new_constant = sit_constraint_expression_get_constant (minus_expr) - delta;

      sit_constraint_expression_set_constant (minus_expr, new_constant);

      if (new_constant < 0.0)
        g_ptr_array_add (self->infeasible_rows, minus_error_var);

      return;
    }

  column_set = g_hash_table_lookup (self->columns, minus_error_var);
  if (column_set == NULL)
    {
      g_critical ("INTERNAL: Columns are unset during delta edit");
      return;
    }

  sit_constraint_variable_set_iter_init (&iter, column_set);
  while (sit_constraint_variable_set_iter_next (&iter, &basic_var))
    {
      SitConstraintExpression *expr;
      double c, new_constant;

      expr = g_hash_table_lookup (self->rows, basic_var);
      c = sit_constraint_expression_get_coefficient (expr, minus_error_var);

      new_constant = sit_constraint_expression_get_constant (expr) + (c * delta);
      sit_constraint_expression_set_constant (expr, new_constant);

      if (sit_constraint_variable_is_restricted (basic_var) && new_constant < 0.0)
        g_ptr_array_add (self->infeasible_rows, basic_var);
    }
}

static SitConstraintVariable *
sit_constraint_solver_choose_subject (SitConstraintSolver *self,
                                      SitConstraintExpression *expression)
{
  SitConstraintExpressionIter eiter;
  SitConstraintVariable *subject = NULL;
  SitConstraintVariable *retval = NULL;
  SitConstraintVariable *t_v;
  gboolean found_unrestricted = FALSE;
  gboolean found_new_restricted = FALSE;
  gboolean retval_found = FALSE;
  double coeff = 0.0;
  double t_c;

  sit_constraint_expression_iter_init (&eiter, expression);
  while (sit_constraint_expression_iter_prev (&eiter, &t_v, &t_c))
    {
      if (found_unrestricted)
        {
          if (!sit_constraint_variable_is_restricted (t_v))
            {
              if (!g_hash_table_contains (self->columns, t_v))
                {
                  retval_found = TRUE;
                  retval = t_v;
                  break;
                }
            }
        }
      else
        {
          if (sit_constraint_variable_is_restricted (t_v))
            {
              if (!found_new_restricted &&
                  !sit_constraint_variable_is_dummy (t_v) &&
                  t_c < 0.0)
                {
                  SitConstraintVariableSet *cset = g_hash_table_lookup (self->columns, t_v);

                  if (cset == NULL ||
                      (sit_constraint_variable_set_is_singleton (cset) &&
                       g_hash_table_contains (self->columns, self->objective)))
                    {
                      subject = t_v;
                      found_new_restricted = TRUE;
                    }
                }
            }
          else
            {
              subject = t_v;
              found_unrestricted = TRUE;
            }
        }
    }

  if (retval_found)
    return retval;

  if (subject != NULL)
    return subject;

  sit_constraint_expression_iter_init (&eiter, expression);
  while (sit_constraint_expression_iter_prev (&eiter, &t_v, &t_c))
    {
      if (!sit_constraint_variable_is_dummy (t_v))
        return NULL;

      if (!g_hash_table_contains (self->columns, t_v))
        {
          subject = t_v;
          coeff = t_c;
        }
    }

  if (!G_APPROX_VALUE (sit_constraint_expression_get_constant (expression), 0.0, 0.001))
    {
      SIT_DEBUG (CONSTRAINTS,
                 "Unable to satisfy required constraint (choose_subject)");
      return NULL;
    }

  if (coeff > 0)
    sit_constraint_expression_multiply_by (expression, -1.0);

  return subject;
}

static gboolean
sit_constraint_solver_try_adding_directly (SitConstraintSolver *self,
                                           SitConstraintExpression *expression)
{
  SitConstraintVariable *subject;

  subject = sit_constraint_solver_choose_subject (self, expression);
  if (subject == NULL)
    return FALSE;

  sit_constraint_variable_ref (subject);

  sit_constraint_expression_new_subject (expression, subject);
  if (sit_constraint_solver_column_has_key (self, subject))
    sit_constraint_solver_substitute_out (self, subject, expression);

  sit_constraint_solver_add_row (self, subject, expression);

  sit_constraint_variable_unref (subject);

  return TRUE;
}

static void
sit_constraint_solver_add_with_artificial_variable (SitConstraintSolver *self,
                                                    SitConstraintExpression *expression)
{
  SitConstraintVariable *av, *az;
  SitConstraintExpression *az_row;
  SitConstraintExpression *az_tableau_row;
  SitConstraintExpression *e;

  av = sit_constraint_variable_new_slack ("a");
  self->artificial_counter += 1;

  az = sit_constraint_variable_new_objective ("az");

  az_row = sit_constraint_expression_clone (expression);

  sit_constraint_solver_add_row (self, az, az_row);
  sit_constraint_solver_add_row (self, av, expression);

  sit_constraint_expression_unref (az_row);
  sit_constraint_variable_unref (av);
  sit_constraint_variable_unref (az);

  sit_constraint_solver_optimize (self, az);

  az_tableau_row = g_hash_table_lookup (self->rows, az);
  if (!G_APPROX_VALUE (sit_constraint_expression_get_constant (az_tableau_row), 0.0, 0.001))
    {
      sit_constraint_solver_remove_column (self, av);
      sit_constraint_solver_remove_row (self, az, TRUE);

      if (SIT_DEBUG_CHECK (CONSTRAINTS))
        {
          char *str = sit_constraint_expression_to_string (expression);
          g_message ("Unable to satisfy a required constraint (add): %s", str);
          g_free (str);
        }

      return;
    }

  e = g_hash_table_lookup (self->rows, av);
  if (e != NULL)
    {
      SitConstraintVariable *entry_var;

      if (sit_constraint_expression_is_constant (e))
        {
          sit_constraint_solver_remove_row (self, av, TRUE);
          sit_constraint_solver_remove_row (self, az, TRUE);
          return;
        }

      entry_var = sit_constraint_expression_get_pivotable_variable (e);
      if (entry_var == NULL)
        return;

      sit_constraint_solver_pivot (self, entry_var, av);
    }

  g_assert (!g_hash_table_contains (self->rows, av));

  sit_constraint_solver_remove_column (self, av);
  sit_constraint_solver_remove_row (self, az, TRUE);
}

static void
sit_constraint_solver_add_constraint_internal (SitConstraintSolver *self,
                                               SitConstraintRef *constraint)
{
  SitConstraintExpression *expr;
  SitConstraintVariable *eplus;
  SitConstraintVariable *eminus;
  double prev_constant;

  expr = sit_constraint_solver_new_expression (self, constraint,
                                               &eplus,
                                               &eminus,
                                               &prev_constant);

  if (SIT_DEBUG_CHECK (CONSTRAINTS))
    {
      char *expr_s = sit_constraint_expression_to_string (expr);
      char *ref_s = sit_constraint_ref_to_string (constraint);
      g_message ("Adding constraint '%s' (normalized expression: '%s')", ref_s, expr_s);
      g_free (ref_s);
      g_free (expr_s);
    }

  if (constraint->is_stay)
    {
      StayInfo *si = g_new (StayInfo, 1);

      si->constraint = constraint;

      g_hash_table_insert (self->stay_var_map, constraint->variable, si);
    }
  else if (constraint->is_edit)
    {
      EditInfo *ei = g_new (EditInfo, 1);

      ei->constraint = constraint;
      ei->eplus = eplus;
      ei->eminus = eminus;
      ei->prev_constant = prev_constant;

      g_hash_table_insert (self->edit_var_map, constraint->variable, ei);
    }

  if (!sit_constraint_solver_try_adding_directly (self, expr))
    sit_constraint_solver_add_with_artificial_variable (self, expr);

  sit_constraint_expression_unref (expr);

  self->needs_solving = TRUE;

  if (self->auto_solve)
    {
      sit_constraint_solver_optimize (self, self->objective);
      sit_constraint_solver_set_external_variables (self);
    }

  constraint->solver = self;

  g_hash_table_add (self->constraints, constraint);
}

/*< private >
 * sit_constraint_solver_new:
 *
 * Creates a new `SitConstraintSolver` instance.
 *
 * Returns: the newly created `SitConstraintSolver`
 */
SitConstraintSolver *
sit_constraint_solver_new (void)
{
  return g_object_new (SIT_TYPE_CONSTRAINT_SOLVER, NULL);
}

/*< private >
 * sit_constraint_solver_freeze:
 * @solver: a `SitConstraintSolver`
 *
 * Freezes the solver; any constraint addition or removal will not
 * be automatically solved until sit_constraint_solver_thaw() is
 * called.
 */
void
sit_constraint_solver_freeze (SitConstraintSolver *solver)
{
  g_return_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver));

  solver->freeze_count += 1;

  if (solver->freeze_count > 0)
    solver->auto_solve = FALSE;
}

/*< private >
 * sit_constraint_solver_thaw:
 * @solver: a `SitConstraintSolver`
 *
 * Thaws a frozen `SitConstraintSolver`.
 */
void
sit_constraint_solver_thaw (SitConstraintSolver *solver)
{
  g_return_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver));
  g_return_if_fail (solver->freeze_count > 0);

  solver->freeze_count -= 1;

  if (solver->freeze_count == 0)
    {
      solver->auto_solve = TRUE;
      if (solver->needs_solving)
        sit_constraint_solver_optimize (solver, solver->objective);
      sit_constraint_solver_resolve (solver);
    }
}

/*< private >
 * sit_constraint_solver_note_added_variable:
 * @self: a `SitConstraintSolver`
 * @variable: a `SitConstraintVariable`
 * @subject: a `SitConstraintVariable`
 *
 * Adds a new @variable into the tableau of a `SitConstraintSolver`.
 *
 * This function is typically called by `SitConstraintExpression`, and
 * should never be directly called.
 */
void
sit_constraint_solver_note_added_variable (SitConstraintSolver *self,
                                           SitConstraintVariable *variable,
                                           SitConstraintVariable *subject)
{
  if (subject != NULL)
    sit_constraint_solver_insert_column_variable (self, variable, subject);
}

/*< private >
 * sit_constraint_solver_note_removed_variable:
 * @self: a `SitConstraintSolver`
 * @variable: a `SitConstraintVariable`
 * @subject: a `SitConstraintVariable`
 *
 * Removes a @variable from the tableau of a `SitConstraintSolver`.
 *
 * This function is typically called by `SitConstraintExpression`, and
 * should never be directly called.
 */
void
sit_constraint_solver_note_removed_variable (SitConstraintSolver *self,
                                             SitConstraintVariable *variable,
                                             SitConstraintVariable *subject)
{
  SitConstraintVariableSet *set;

  set = g_hash_table_lookup (self->columns, variable);
  if (set != NULL && subject != NULL)
    sit_constraint_variable_set_remove (set, subject);
}

/*< private >
 * sit_constraint_solver_create_variable:
 * @self: a `SitConstraintSolver`
 * @prefix: (nullable): the prefix of the variable
 * @name: (nullable): the name of the variable
 * @value: the initial value of the variable
 *
 * Creates a new variable inside the @solver.
 *
 * Returns: (transfer full): the newly created variable
 */
SitConstraintVariable *
sit_constraint_solver_create_variable (SitConstraintSolver *self,
                                       const char *prefix,
                                       const char *name,
                                       double value)
{
  SitConstraintVariable *res;

  res = sit_constraint_variable_new (prefix, name);
  sit_constraint_variable_set_value (res, value);

  self->var_counter++;

  return res;
}

/*< private >
 * sit_constraint_solver_resolve:
 * @solver: a `SitConstraintSolver`
 *
 * Resolves the constraints currently stored in @solver.
 */
void
sit_constraint_solver_resolve (SitConstraintSolver *solver)
{
  gint64 start_time = g_get_monotonic_time ();

  g_return_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver));

  sit_constraint_solver_dual_optimize (solver);
  sit_constraint_solver_set_external_variables (solver);

  g_ptr_array_set_size (solver->infeasible_rows, 0);

  sit_constraint_solver_reset_stay_constants (solver);

  SIT_DEBUG (CONSTRAINTS, "resolve.time := %.3f ms",
                          (float) (g_get_monotonic_time () - start_time) / 1000.f);

  solver->needs_solving = FALSE;
}

/*< private >
 * sit_constraint_solver_add_constraint:
 * @self: a `SitConstraintSolver`
 * @variable: the subject of the constraint
 * @relation: the relation of the constraint
 * @expression: the expression of the constraint
 * @strength: the strength of the constraint
 *
 * Adds a new constraint in the form of:
 *
 * |[
 *   variable relation expression (strength)
 * |]
 *
 * into the `SitConstraintSolver`.
 *
 * Returns: (transfer none): a reference to the newly created
 *   constraint; you can use the reference to remove the
 *   constraint from the solver
 */
SitConstraintRef *
sit_constraint_solver_add_constraint (SitConstraintSolver *self,
                                      SitConstraintVariable *variable,
                                      SitConstraintRelation relation,
                                      SitConstraintExpression *expression,
                                      int strength)
{
  SitConstraintRef *res = g_new0 (SitConstraintRef, 1);

  res->solver = self;
  res->strength = strength;
  res->is_edit = FALSE;
  res->is_stay = FALSE;
  res->relation = relation;

  if (expression == NULL)
    res->expression = sit_constraint_expression_new_from_variable (variable);
  else
    {
      res->expression = expression;

      if (variable != NULL)
        {
          switch (res->relation)
            {
            case SIT_CONSTRAINT_RELATION_EQ:
              sit_constraint_expression_add_variable (res->expression,
                                                      variable, -1.0,
                                                      NULL,
                                                      self);
              break;

            case SIT_CONSTRAINT_RELATION_LE:
              sit_constraint_expression_add_variable (res->expression,
                                                      variable, -1.0,
                                                      NULL,
                                                      self);
              break;

            case SIT_CONSTRAINT_RELATION_GE:
              sit_constraint_expression_multiply_by (res->expression, -1.0);
              sit_constraint_expression_add_variable (res->expression,
                                                      variable, 1.0,
                                                      NULL,
                                                      self);
              break;

            default:
              g_assert_not_reached ();
            }
        }
    }

  sit_constraint_solver_add_constraint_internal (self, res);

  return res;
}

/*< private >
 * sit_constraint_solver_add_stay_variable:
 * @self: a `SitConstraintSolver`
 * @variable: a stay `SitConstraintVariable`
 * @strength: the strength of the constraint
 *
 * Adds a constraint on a stay @variable with the given @strength.
 *
 * A stay variable is an "anchor" in the system: a variable that is
 * supposed to stay at the same value.
 *
 * Returns: (transfer none): a reference to the newly created
 *   constraint; you can use the reference to remove the
 *   constraint from the solver
 */
SitConstraintRef *
sit_constraint_solver_add_stay_variable (SitConstraintSolver *self,
                                         SitConstraintVariable *variable,
                                         int strength)
{
  SitConstraintRef *res = g_new0 (SitConstraintRef, 1);

  res->solver = self;
  res->variable = sit_constraint_variable_ref (variable);
  res->relation = SIT_CONSTRAINT_RELATION_EQ;
  res->strength = strength;
  res->is_stay = TRUE;
  res->is_edit = FALSE;

  res->expression = sit_constraint_expression_new (sit_constraint_variable_get_value (res->variable));
  sit_constraint_expression_add_variable (res->expression,
                                          res->variable, -1.0,
                                          NULL,
                                          self);

  if (SIT_DEBUG_CHECK (CONSTRAINTS))
    {
      char *str = sit_constraint_expression_to_string (res->expression);
      g_message ("Adding stay variable: %s", str);
      g_free (str);
    }

  sit_constraint_solver_add_constraint_internal (self, res);

  return res;
}

/*< private >
 * sit_constraint_solver_remove_stay_variable:
 * @self: a `SitConstraintSolver`
 * @variable: a stay variable
 *
 * Removes the stay constraint associated to @variable.
 *
 * This is a convenience function for sit_constraint_solver_remove_constraint().
 */
void
sit_constraint_solver_remove_stay_variable (SitConstraintSolver *self,
                                            SitConstraintVariable *variable)
{
  StayInfo *si = g_hash_table_lookup (self->stay_var_map, variable);

  if (si == NULL)
    {
      char *str = sit_constraint_variable_to_string (variable);

      g_critical ("Unknown stay variable '%s'", str);

      g_free (str);

      return;
    }

  sit_constraint_solver_remove_constraint (self, si->constraint);
}

/*< private >
 * sit_constraint_solver_add_edit_variable:
 * @self: a `SitConstraintSolver`
 * @variable: an edit variable
 * @strength: the strength of the constraint
 *
 * Adds an editable constraint to the @solver.
 *
 * Editable constraints can be used to suggest values to a
 * `SitConstraintSolver` inside an edit phase, for instance: if
 * you want to change the value of a variable without necessarily
 * insert a new constraint every time.
 *
 * See also: sit_constraint_solver_suggest_value()
 *
 * Returns: (transfer none): a reference to the newly added constraint
 */
SitConstraintRef *
sit_constraint_solver_add_edit_variable (SitConstraintSolver *self,
                                         SitConstraintVariable *variable,
                                         int strength)
{
  SitConstraintRef *res = g_new0 (SitConstraintRef, 1);

  res->solver = self;
  res->variable = sit_constraint_variable_ref (variable);
  res->relation = SIT_CONSTRAINT_RELATION_EQ;
  res->strength = strength;
  res->is_stay = FALSE;
  res->is_edit = TRUE;

  res->expression = sit_constraint_expression_new (sit_constraint_variable_get_value (variable));
  sit_constraint_expression_add_variable (res->expression,
                                          variable, -1.0,
                                          NULL,
                                          self);

  sit_constraint_solver_add_constraint_internal (self, res);

  return res;
}

/*< private >
 * sit_constraint_solver_remove_edit_variable:
 * @self: a `SitConstraintSolver`
 * @variable: an edit variable
 *
 * Removes the edit constraint associated to @variable.
 *
 * This is a convenience function around sit_constraint_solver_remove_constraint().
 */
void
sit_constraint_solver_remove_edit_variable (SitConstraintSolver *self,
                                            SitConstraintVariable *variable)
{
  EditInfo *ei = g_hash_table_lookup (self->edit_var_map, variable);

  if (ei == NULL)
    {
      char *str = sit_constraint_variable_to_string (variable);

      g_critical ("Unknown edit variable '%s'", str);

      g_free (str);

      return;
    }

  sit_constraint_solver_remove_constraint (self, ei->constraint);
}

/*< private >
 * sit_constraint_solver_remove_constraint:
 * @self: a `SitConstraintSolver`
 * @constraint: a constraint reference
 *
 * Removes a @constraint from the @solver.
 */
void
sit_constraint_solver_remove_constraint (SitConstraintSolver *self,
                                         SitConstraintRef *constraint)
{
  SitConstraintExpression *z_row;
  SitConstraintVariable *marker;
  SitConstraintVariableSet *error_vars;
  SitConstraintVariableSetIter iter;

  if (!g_hash_table_contains (self->constraints, constraint))
    return;

  self->needs_solving = TRUE;

  sit_constraint_solver_reset_stay_constants (self);

  z_row = g_hash_table_lookup (self->rows, self->objective);
  error_vars = g_hash_table_lookup (self->error_vars, constraint);

  if (error_vars != NULL)
    {
      SitConstraintVariable *v;

      sit_constraint_variable_set_iter_init (&iter, error_vars);
      while (sit_constraint_variable_set_iter_next (&iter, &v))
        {
          SitConstraintExpression *e = g_hash_table_lookup (self->rows, v);

          if (e == NULL)
            {
              sit_constraint_expression_add_variable (z_row,
                                                      v,
                                                      -constraint->strength,
                                                      self->objective,
                                                      self);
            }
          else
            {
              sit_constraint_expression_add_expression (z_row,
                                                        e,
                                                        -constraint->strength,
                                                        self->objective,
                                                        self);
            }
        }
    }

  marker = g_hash_table_lookup (self->marker_vars, constraint);
  if (marker == NULL)
    {
      g_critical ("Constraint %p not found", constraint);
      return;
    }

  g_hash_table_remove (self->marker_vars, constraint);

  if (g_hash_table_lookup (self->rows, marker) == NULL)
    {
      SitConstraintVariableSet *set = g_hash_table_lookup (self->columns, marker);
      SitConstraintVariable *exit_var = NULL;
      SitConstraintVariable *v;
      double min_ratio = 0;

      if (set == NULL)
        goto no_columns;

      sit_constraint_variable_set_iter_init (&iter, set);
      while (sit_constraint_variable_set_iter_next (&iter, &v))
        {
          if (sit_constraint_variable_is_restricted (v))
            {
              SitConstraintExpression *e = g_hash_table_lookup (self->rows, v);
              double coeff = sit_constraint_expression_get_coefficient (e, marker);

              if (coeff < 0.0)
                {
                  double r = -sit_constraint_expression_get_constant (e) / coeff;

                  if (exit_var == NULL ||
                      r < min_ratio ||
                      G_APPROX_VALUE (r, min_ratio, 0.0001))
                    {
                      min_ratio = r;
                      exit_var = v;
                    }
                }
            }
        }

      if (exit_var == NULL)
        {
          sit_constraint_variable_set_iter_init (&iter, set);
          while (sit_constraint_variable_set_iter_next (&iter, &v))
            {
              if (sit_constraint_variable_is_restricted (v))
                {
                  SitConstraintExpression *e = g_hash_table_lookup (self->rows, v);
                  double coeff = sit_constraint_expression_get_coefficient (e, marker);
                  double r = 0.0;

                  if (!G_APPROX_VALUE (coeff, 0.0, 0.0001))
                    r = sit_constraint_expression_get_constant (e) / coeff;

                  if (exit_var == NULL || r < min_ratio)
                    {
                      min_ratio = r;
                      exit_var = v;
                    }
                }
            }
        }

      if (exit_var == NULL)
        {
          if (sit_constraint_variable_set_is_empty (set))
            sit_constraint_solver_remove_column (self, marker);
          else
            {
              sit_constraint_variable_set_iter_init (&iter, set);
              while (sit_constraint_variable_set_iter_next (&iter, &v))
                {
                  if (v != self->objective)
                    {
                      exit_var = v;
                      break;
                    }
                }
            }
        }

      if (exit_var != NULL)
        sit_constraint_solver_pivot (self, marker, exit_var);
    }

no_columns:
  if (g_hash_table_lookup (self->rows, marker) != NULL)
    sit_constraint_solver_remove_row (self, marker, TRUE);
  else
    sit_constraint_variable_unref (marker);

  if (error_vars != NULL)
    {
      SitConstraintVariable *v;

      sit_constraint_variable_set_iter_init (&iter, error_vars);
      while (sit_constraint_variable_set_iter_next (&iter, &v))
        {
          if (v != marker)
            sit_constraint_solver_remove_column (self, v);
        }
    }

  if (constraint->is_stay)
    {
      if (error_vars != NULL)
        {
          GPtrArray *remaining =
            g_ptr_array_new_with_free_func ((GDestroyNotify) sit_constraint_variable_pair_free);

          int i = 0;

          for (i = 0; i < self->stay_error_vars->len; i++)
            {
              SitConstraintVariablePair *pair = g_ptr_array_index (self->stay_error_vars, i);
              gboolean found = FALSE;

              if (sit_constraint_variable_set_remove (error_vars, pair->first))
                found = TRUE;

              if (sit_constraint_variable_set_remove (error_vars, pair->second))
                found = TRUE;

              if (!found)
                g_ptr_array_add (remaining, sit_constraint_variable_pair_new (pair->first, pair->second));
            }

          g_clear_pointer (&self->stay_error_vars, g_ptr_array_unref);
          self->stay_error_vars = remaining;
        }

      g_hash_table_remove (self->stay_var_map, constraint->variable);
    }
  else if (constraint->is_edit)
    {
      EditInfo *ei = g_hash_table_lookup (self->edit_var_map, constraint->variable);

      sit_constraint_solver_remove_column (self, ei->eminus);

      g_hash_table_remove (self->edit_var_map, constraint->variable);
    }

  if (error_vars != NULL)
    g_hash_table_remove (self->error_vars, constraint);

  if (self->auto_solve)
    {
      sit_constraint_solver_optimize (self, self->objective);
      sit_constraint_solver_set_external_variables (self);
    }

  g_hash_table_remove (self->constraints, constraint);
}

/*< private >
 * sit_constraint_solver_suggest_value:
 * @self: a `SitConstraintSolver`
 * @variable: a `SitConstraintVariable`
 * @value: the suggested value for @variable
 *
 * Suggests a new @value for an edit @variable.
 *
 * The @variable must be an edit variable, and the solver must be
 * in an edit phase.
 */
void
sit_constraint_solver_suggest_value (SitConstraintSolver *self,
                                     SitConstraintVariable *variable,
                                     double value)
{
  EditInfo *ei = g_hash_table_lookup (self->edit_var_map, variable);
  double delta;
  if (ei == NULL)
    {
      g_critical ("Suggesting value '%g' but variable %p is not editable",
                  value, variable);
      return;
    }

  if (!self->in_edit_phase)
    {
      g_critical ("Suggesting value '%g' for variable '%p' but solver is "
                  "not in an edit phase",
                  value, variable);
      return;
    }

  delta = value - ei->prev_constant;
  ei->prev_constant = value;

  sit_constraint_solver_delta_edit_constant (self, delta, ei->eplus, ei->eminus);
}

/*< private >
 * sit_constraint_solver_has_stay_variable:
 * @solver: a `SitConstraintSolver`
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether @variable is a stay variable.
 *
 * Returns: %TRUE if the variable is a stay variable
 */
gboolean
sit_constraint_solver_has_stay_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable)
{
  g_return_val_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver), FALSE);
  g_return_val_if_fail (variable != NULL, FALSE);

  return g_hash_table_contains (solver->stay_var_map, variable);
}

/*< private >
 * sit_constraint_solver_has_edit_variable:
 * @solver: a `SitConstraintSolver`
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether @variable is an edit variable.
 *
 * Returns: %TRUE if the variable is an edit variable
 */
gboolean
sit_constraint_solver_has_edit_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable)
{
  g_return_val_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver), FALSE);
  g_return_val_if_fail (variable != NULL, FALSE);

  return g_hash_table_contains (solver->edit_var_map, variable);
}

/*< private >
 * sit_constraint_solver_begin_edit:
 * @solver: a `SitConstraintSolver`
 *
 * Begins the edit phase for a constraint system.
 *
 * Typically, you need to add new edit constraints for a variable to the
 * system, using sit_constraint_solver_add_edit_variable(); then you
 * call this function and suggest values for the edit variables, using
 * sit_constraint_solver_suggest_value(). After you suggested a value
 * for all the variables you need to edit, you will need to call
 * sit_constraint_solver_resolve() to solve the system, and get the value
 * of the various variables that you're interested in.
 *
 * Once you completed the edit phase, call sit_constraint_solver_end_edit()
 * to remove all the edit variables.
 */
void
sit_constraint_solver_begin_edit (SitConstraintSolver *solver)
{
  g_return_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver));

  if (g_hash_table_size (solver->edit_var_map) == 0)
    {
      g_critical ("Solver %p does not have editable variables.", solver);
      return;
    }

  g_ptr_array_set_size (solver->infeasible_rows, 0);
  sit_constraint_solver_reset_stay_constants (solver);

  solver->in_edit_phase = TRUE;
}

static void
edit_info_free (gpointer data)
{
  g_free (data);
}

/*< private >
 * sit_constraint_solver_end_edit:
 * @solver: a `SitConstraintSolver`
 *
 * Ends the edit phase for a constraint system, and clears
 * all the edit variables introduced.
 */
void
sit_constraint_solver_end_edit (SitConstraintSolver *solver)
{
  solver->in_edit_phase = FALSE;

  sit_constraint_solver_resolve (solver);

  g_hash_table_remove_all (solver->edit_var_map);
}

void
sit_constraint_solver_clear (SitConstraintSolver *solver)
{
  g_return_if_fail (SIT_IS_CONSTRAINT_SOLVER (solver));

  g_hash_table_remove_all (solver->constraints);
  g_hash_table_remove_all (solver->external_rows);
  g_hash_table_remove_all (solver->external_parametric_vars);
  g_hash_table_remove_all (solver->error_vars);
  g_hash_table_remove_all (solver->marker_vars);
  g_hash_table_remove_all (solver->edit_var_map);
  g_hash_table_remove_all (solver->stay_var_map);

  g_ptr_array_set_size (solver->infeasible_rows, 0);
  g_ptr_array_set_size (solver->stay_error_vars, 0);

  g_hash_table_remove_all (solver->rows);
  g_hash_table_remove_all (solver->columns);

  /* The rows table owns the objective variable */
  solver->objective = sit_constraint_variable_new_objective ("Z");
  g_hash_table_insert (solver->rows,
                       solver->objective,
                       sit_constraint_expression_new (0.0));

  solver->slack_counter = 0;
  solver->dummy_counter = 0;
  solver->artificial_counter = 0;
  solver->freeze_count = 0;

  solver->needs_solving = FALSE;
  solver->auto_solve = TRUE;
}

char *
sit_constraint_solver_to_string (SitConstraintSolver *solver)
{
  GString *buf = g_string_new (NULL);

  g_string_append (buf, "Tableau info:\n");
  g_string_append_printf (buf, "Rows: %d (= %d constraints)\n",
                          g_hash_table_size (solver->rows),
                          g_hash_table_size (solver->rows) - 1);
  g_string_append_printf (buf, "Columns: %d\n",
                          g_hash_table_size (solver->columns));
  g_string_append_printf (buf, "Infeasible rows: %d\n",
                          solver->infeasible_rows->len);
  g_string_append_printf (buf, "External basic variables: %d\n",
                          g_hash_table_size (solver->external_rows));
  g_string_append_printf (buf, "External parametric variables: %d\n",
                          g_hash_table_size (solver->external_parametric_vars));

  g_string_append (buf, "Constraints:");
  if (g_hash_table_size (solver->constraints) == 0)
    g_string_append (buf, " <empty>\n");
  else
    {
      GHashTableIter iter;
      gpointer key_p;

      g_string_append (buf, "\n");

      g_hash_table_iter_init (&iter, solver->constraints);
      while (g_hash_table_iter_next (&iter, &key_p, NULL))
        {
          char *ref = sit_constraint_ref_to_string (key_p);

          g_string_append_printf (buf, "  %s\n", ref);

          g_free (ref);
        }
    }

  g_string_append (buf, "Stay error vars:");
  if (solver->stay_error_vars->len == 0)
    g_string_append (buf, " <empty>\n");
  else
    {
      g_string_append (buf, "\n");

      for (int i = 0; i < solver->stay_error_vars->len; i++)
        {
          const SitConstraintVariablePair *pair = g_ptr_array_index (solver->stay_error_vars, i);
          char *first_s = sit_constraint_variable_to_string (pair->first);
          char *second_s = sit_constraint_variable_to_string (pair->second);

          g_string_append_printf (buf, "  (%s, %s)\n", first_s, second_s);

          g_free (first_s);
          g_free (second_s);
        }
    }

  g_string_append (buf, "Edit var map:");
  if (g_hash_table_size (solver->edit_var_map) == 0)
    g_string_append (buf, " <empty>\n");
  else
    {
      GHashTableIter iter;
      gpointer key_p, value_p;

      g_string_append (buf, "\n");

      g_hash_table_iter_init (&iter, solver->edit_var_map);
      while (g_hash_table_iter_next (&iter, &key_p, &value_p))
        {
          char *var = sit_constraint_variable_to_string (key_p);
          const EditInfo *ei = value_p;
          char *c = sit_constraint_ref_to_string (ei->constraint);

          g_string_append_printf (buf, "  %s => %s\n", var, c);

          g_free (var);
          g_free (c);
        }
    }

  return g_string_free (buf, FALSE);
}

char *
sit_constraint_solver_statistics (SitConstraintSolver *solver)
{
  GString *buf = g_string_new (NULL);

  g_string_append_printf (buf, "Variables: %d\n", solver->var_counter);
  g_string_append_printf (buf, "Slack vars: %d\n", solver->slack_counter);
  g_string_append_printf (buf, "Artificial vars: %d\n", solver->artificial_counter);
  g_string_append_printf (buf, "Dummy vars: %d\n", solver->dummy_counter);
  g_string_append_printf (buf, "Stay vars: %d\n", g_hash_table_size (solver->stay_var_map));
  g_string_append_printf (buf, "Optimize count: %d\n", solver->optimize_count);
  g_string_append_printf (buf, "Rows: %d\n", g_hash_table_size (solver->rows));
  g_string_append_printf (buf, "Columns: %d\n", g_hash_table_size (solver->columns));

  if (g_hash_table_size (solver->columns) > 0)
    {
      GHashTableIter iter;
      gpointer val;
      double sum = 0;

      g_hash_table_iter_init (&iter, solver->columns);
      while (g_hash_table_iter_next (&iter, NULL, &val))
        {
          SitConstraintVariableSet *set = val;
          sum += sit_constraint_variable_set_size (set);
        }
      g_string_append_printf (buf, "Avg column size: %g\n", sum / g_hash_table_size (solver->columns));
    }

  g_string_append_printf (buf, "Infeasible rows: %d\n", solver->infeasible_rows->len);
  g_string_append_printf (buf, "External basic variables: %d\n", g_hash_table_size (solver->external_rows));
  g_string_append_printf (buf, "External parametric variables: %d\n", g_hash_table_size (solver->external_parametric_vars));

  return g_string_free (buf, FALSE);
}
