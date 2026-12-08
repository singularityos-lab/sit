/* sitconstraintexpression.c: Constraint expressions and variables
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

#include "config.h"

#include "sitconstraintexpressionprivate.h"
#include "sitconstraintsolverprivate.h"

/* {{{ Variables */

typedef enum {
  SIT_CONSTRAINT_SYMBOL_DUMMY         = 'd',
  SIT_CONSTRAINT_SYMBOL_OBJECTIVE     = 'o',
  SIT_CONSTRAINT_SYMBOL_SLACK         = 'S',
  SIT_CONSTRAINT_SYMBOL_REGULAR       = 'v'
} SitConstraintSymbolType;

struct _SitConstraintVariable
{
  guint64 _id;

  SitConstraintSymbolType _type;

  /* Interned strings */
  const char *name;
  const char *prefix;

  double value;

  guint is_external : 1;
  guint is_pivotable : 1;
  guint is_restricted : 1;
};

/* Variables are sorted by a monotonic id */
static guint64 sit_constraint_variable_next_id;

static void
sit_constraint_variable_init (SitConstraintVariable *variable,
                              const char *prefix,
                              const char *name)
{
  variable->_id = sit_constraint_variable_next_id++;

  variable->prefix = g_intern_string (prefix);
  variable->name = g_intern_string (name);
  variable->prefix = NULL;
  variable->value = 0.0;
}

/*< private >
 * sit_constraint_variable_new_dummy:
 * @name: the name of the variable
 *
 * Allocates and initializes a new `SitConstraintVariable` for a "dummy"
 * symbol. Dummy symbols are typically used as markers inside a solver,
 * and will not be factored in the solution when pivoting the tableau
 * of the constraint equations.
 *
 * Only `SitConstraintSolver` should use this function.
 *
 * Returns: a newly allocated `SitConstraintVariable`
 */
SitConstraintVariable *
sit_constraint_variable_new_dummy (const char *name)
{
  SitConstraintVariable *res = g_rc_box_new (SitConstraintVariable);

  sit_constraint_variable_init (res, NULL, name);

  res->_type = SIT_CONSTRAINT_SYMBOL_DUMMY;
  res->is_external = FALSE;
  res->is_pivotable = FALSE;
  res->is_restricted = TRUE;

  return res;
}

/*< private >
 * sit_constraint_variable_new_objective:
 * @name: the name of the variable
 *
 * Allocates and initializes a new `SitConstraintVariable` for an objective
 * symbol. This is the constant value we wish to find as the result of the
 * simplex optimization.
 *
 * Only `SitConstraintSolver` should use this function.
 *
 * Returns: a newly allocated `SitConstraintVariable`
 */
SitConstraintVariable *
sit_constraint_variable_new_objective (const char *name)
{
  SitConstraintVariable *res = g_rc_box_new (SitConstraintVariable);

  sit_constraint_variable_init (res, NULL, name);

  res->_type = SIT_CONSTRAINT_SYMBOL_OBJECTIVE;
  res->is_external = FALSE;
  res->is_pivotable = FALSE;
  res->is_restricted = FALSE;

  return res;
}

/*< private >
 * sit_constraint_variable_new_slack:
 * @name: the name of the variable
 *
 * Allocates and initializes a new `SitConstraintVariable` for a "slack"
 * symbol. Slack variables are introduced inside the tableau to turn
 * inequalities, like:
 *
 * |[
 *   expr ≥ 0
 * ]|
 *
 * Into equalities, like:
 *
 * |[
 *   expr - slack = 0
 * ]|
 *
 * Only `SitConstraintSolver` should use this function.
 *
 * Returns: a newly allocated `SitConstraintVariable`
 */
SitConstraintVariable *
sit_constraint_variable_new_slack (const char *name)
{
  SitConstraintVariable *res = g_rc_box_new (SitConstraintVariable);

  sit_constraint_variable_init (res, NULL, name);

  res->_type = SIT_CONSTRAINT_SYMBOL_SLACK;
  res->is_external = FALSE;
  res->is_pivotable = TRUE;
  res->is_restricted = TRUE;

  return res;
}

/*< private >
 * sit_constraint_variable_new:
 * @prefix: (nullable): an optional prefix string for @name
 * @name: (nullable): an optional name for the variable
 *
 * Allocates and initializes a new `SitConstraintVariable` for a regular
 * symbol. All variables introduced by constraints are regular variables.
 *
 * Only `SitConstraintSolver` should use this function; a constraint layout
 * manager should ask the `SitConstraintSolver` to create a variable, using
 * sit_constraint_solver_create_variable(), which will insert the variable
 * in the solver's tableau.
 *
 * Returns: a newly allocated `SitConstraintVariable`
 */
SitConstraintVariable *
sit_constraint_variable_new (const char *prefix,
                             const char *name)
{
  SitConstraintVariable *res = g_rc_box_new (SitConstraintVariable);

  sit_constraint_variable_init (res, prefix, name);

  res->_type = SIT_CONSTRAINT_SYMBOL_REGULAR;
  res->is_external = TRUE;
  res->is_pivotable = FALSE;
  res->is_restricted = FALSE;

  return res;
}

/*< private >
 * sit_constraint_variable_ref:
 * @variable: a `SitConstraintVariable`
 *
 * Acquires a reference to @variable.
 *
 * Returns: (transfer full): the given `SitConstraintVariable`, with its reference
 *   count increased
 */
SitConstraintVariable *
sit_constraint_variable_ref (SitConstraintVariable *variable)
{
  g_return_val_if_fail (variable != NULL, NULL);

  return g_rc_box_acquire (variable);
}

/*< private >
 * sit_constraint_variable_unref:
 * @variable: (transfer full): a `SitConstraintVariable`
 *
 * Releases a reference to @variable.
 */
void
sit_constraint_variable_unref (SitConstraintVariable *variable)
{
  g_return_if_fail (variable != NULL);

  g_rc_box_release (variable);
}

/*< private >
 * sit_constraint_variable_set_value:
 * @variable: a `SitConstraintVariable`
 *
 * Sets the current value of a `SitConstraintVariable`.
 */
void
sit_constraint_variable_set_value (SitConstraintVariable *variable,
                                   double value)
{
  variable->value = value;
}

/*< private >
 * sit_constraint_variable_get_value:
 * @variable: a `SitConstraintVariable`
 *
 * Retrieves the current value of a `SitConstraintVariable`
 *
 * Returns: the value of the variable
 */
double
sit_constraint_variable_get_value (const SitConstraintVariable *variable)
{
  return variable->value;
}

/*< private >
 * sit_constraint_variable_to_string:
 * @variable: a `SitConstraintVariable`
 *
 * Turns @variable into a string, for debugging purposes.
 *
 * Returns: (transfer full): a string with the contents of @variable
 */
char *
sit_constraint_variable_to_string (const SitConstraintVariable *variable)
{
  GString *buf = g_string_new (NULL);

  if (variable == NULL)
    g_string_append (buf, "<null>");
  else
    {
      switch (variable->_type)
        {
        case SIT_CONSTRAINT_SYMBOL_DUMMY:
          g_string_append (buf, "(d)");
          break;
        case SIT_CONSTRAINT_SYMBOL_OBJECTIVE:
          g_string_append (buf, "(O)");
          break;
        case SIT_CONSTRAINT_SYMBOL_SLACK:
          g_string_append (buf, "(S)");
          break;
        case SIT_CONSTRAINT_SYMBOL_REGULAR:
          break;

        default:
          g_assert_not_reached ();
        }

      g_string_append_c (buf, '[');

      if (variable->prefix != NULL)
        {
          g_string_append (buf, variable->prefix);
          g_string_append_c (buf, '.');
        }

      if (variable->name != NULL)
        g_string_append (buf, variable->name);

      if (variable->_type == SIT_CONSTRAINT_SYMBOL_REGULAR)
        {
          char dbl_buf[G_ASCII_DTOSTR_BUF_SIZE];

          g_ascii_dtostr (dbl_buf, G_ASCII_DTOSTR_BUF_SIZE, variable->value);

          g_string_append_c (buf, ':');
          g_string_append (buf, dbl_buf);
        }

      g_string_append_c (buf, ']');
    }

  return g_string_free (buf, FALSE);
}

/*< private >
 * sit_constraint_variable_is_external:
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether the @variable was introduced from outside the solver.
 *
 * Returns: %TRUE if the variable is external
 */
gboolean
sit_constraint_variable_is_external (const SitConstraintVariable *variable)
{
  return variable->is_external;
}

/*< private >
 * sit_constraint_variable_is_pivotable:
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether the @variable can be used as a pivot.
 *
 * Returns: %TRUE if the variable is pivotable
 */
gboolean
sit_constraint_variable_is_pivotable (const SitConstraintVariable *variable)
{
  return variable->is_pivotable;
}

/*< private >
 * sit_constraint_variable_is_restricted:
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether the @variable's use is restricted.
 *
 * Returns: %TRUE if the variable is restricted
 */
gboolean
sit_constraint_variable_is_restricted (const SitConstraintVariable *variable)
{
  return variable->is_restricted;
}

/*< private >
 * sit_constraint_variable_is_dummy:
 * @variable: a `SitConstraintVariable`
 *
 * Checks whether the @variable is a dummy symbol.
 *
 * Returns: %TRUE if the variable is a dummy symbol
 */
gboolean
sit_constraint_variable_is_dummy (const SitConstraintVariable *variable)
{
  return variable->_type == SIT_CONSTRAINT_SYMBOL_DUMMY;
}

/*< private >
 * SitConstraintVariableSet:
 *
 * A set of variables.
 */
struct _SitConstraintVariableSet {
  /* List<Variable>, owns a reference */
  GSequence *set;

  /* Age of the set, to guard against mutations while iterating */
  gint64 age;
};

/*< private >
 * sit_constraint_variable_set_free:
 * @set: a `SitConstraintVariable`Set
 *
 * Frees the resources associated to a `SitConstraintVariable`Set/
 */
void
sit_constraint_variable_set_free (SitConstraintVariableSet *set)
{
  g_return_if_fail (set != NULL);

  g_sequence_free (set->set);

  g_free (set);
}

/*< private >
 * sit_constraint_variable_set_new:
 *
 * Creates a new `SitConstraintVariable`Set.
 *
 * Returns: the newly created variable set
 */
SitConstraintVariableSet *
sit_constraint_variable_set_new (void)
{
  SitConstraintVariableSet *res = g_new (SitConstraintVariableSet, 1);

  res->set = g_sequence_new ((GDestroyNotify) sit_constraint_variable_unref);

  res->age = 0;

  return res;
}

static int
sort_by_variable_id (gconstpointer a,
                     gconstpointer b,
                     gpointer      data)
{
  const SitConstraintVariable *va = a, *vb = b;

  if (va == vb)
    return 0;

  return va->_id - vb->_id;
}

/*< private >
 * sit_constraint_variable_set_add:
 * @set: a `SitConstraintVariable`Set
 * @variable: a `SitConstraintVariable`
 *
 * Adds @variable to the given @set, if the @variable is not already
 * in it.
 *
 * The @set will acquire a reference on the @variable, and will release
 * it after calling sit_constraint_variable_set_remove(), or when the @set
 * is freed.
 *
 * Returns: %TRUE if the variable was added to the set, and %FALSE otherwise
 */
gboolean
sit_constraint_variable_set_add (SitConstraintVariableSet *set,
                                 SitConstraintVariable *variable)
{
  GSequenceIter *iter;

  iter = g_sequence_search (set->set, variable, sort_by_variable_id, NULL);
  if (!g_sequence_iter_is_end (iter))
    {
      SitConstraintVariable *v = g_sequence_get (iter);
      if (v->_id == variable->_id)
        return FALSE;
    }

  g_sequence_insert_before (iter, sit_constraint_variable_ref (variable));

  set->age += 1;

  return TRUE;
}

/*< private >
 * sit_constraint_variable_set_remove:
 * @set: a `SitConstraintVariable`Set
 * @variable: a `SitConstraintVariable`
 *
 * Removes @variable from the @set.
 *
 * This function will release the reference on @variable held by the @set.
 *
 * Returns: %TRUE if the variable was removed from the set, and %FALSE
 *   otherwise
 */
gboolean
sit_constraint_variable_set_remove (SitConstraintVariableSet *set,
                                    SitConstraintVariable *variable)
{
  GSequenceIter *iter;

  iter = g_sequence_lookup (set->set, variable, sort_by_variable_id, NULL);
  if (iter != NULL)
    {
      g_sequence_remove (iter);
      set->age += 1;

      return TRUE;
    }

  return FALSE;
}

/*< private >
 * sit_constraint_variable_set_size:
 * @set: a `SitConstraintVariable`Set
 *
 * Retrieves the size of the @set.
 *
 * Returns: the number of variables in the set
 */
int
sit_constraint_variable_set_size (SitConstraintVariableSet *set)
{
  return g_sequence_get_length (set->set);
}

gboolean
sit_constraint_variable_set_is_empty (SitConstraintVariableSet *set)
{
  return g_sequence_is_empty (set->set);
}

gboolean
sit_constraint_variable_set_is_singleton (SitConstraintVariableSet *set)
{
  return g_sequence_iter_next (g_sequence_get_begin_iter (set->set)) == g_sequence_get_end_iter (set->set);
}

/*< private >
 * SitConstraintVariableSetIter:
 *
 * An iterator type for `SitConstraintVariable`Set.
 */
/* Keep in sync with SitConstraintVariableSetIter */
typedef struct {
  SitConstraintVariableSet *set;
  GSequenceIter *iter;
  gint64 age;
} RealVariableSetIter;

#define REAL_VARIABLE_SET_ITER(i)       ((RealVariableSetIter *) (i))

/*< private >
 * sit_constraint_variable_set_iter_init:
 * @iter: a `SitConstraintVariable`SetIter
 * @set: the `SitConstraintVariable`Set to iterate
 *
 * Initializes @iter for iterating over @set.
 */
void
sit_constraint_variable_set_iter_init (SitConstraintVariableSetIter *iter,
                                       SitConstraintVariableSet *set)
{
  RealVariableSetIter *riter = REAL_VARIABLE_SET_ITER (iter);

  g_return_if_fail (iter != NULL);
  g_return_if_fail (set != NULL);

  riter->set = set;
  riter->iter = g_sequence_get_begin_iter (set->set);
  riter->age = set->age;
}

/*< private >
 * sit_constraint_variable_set_iter_next:
 * @iter: a `SitConstraintVariable`SetIter
 * @variable_p: (out): the next variable in the set
 *
 * Advances the @iter to the next variable in the `SitConstraintVariable`Set.
 *
 * Returns: %TRUE if the iterator was advanced, and %FALSE otherwise
 */
gboolean
sit_constraint_variable_set_iter_next (SitConstraintVariableSetIter *iter,
                                       SitConstraintVariable **variable_p)
{
  RealVariableSetIter *riter = REAL_VARIABLE_SET_ITER (iter);

  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (variable_p != NULL, FALSE);

  g_assert (riter->age == riter->set->age);

  if (g_sequence_iter_is_end (riter->iter))
    return FALSE;

  *variable_p = g_sequence_get (riter->iter);
  riter->iter = g_sequence_iter_next (riter->iter);

  return TRUE;
}

/*< private >
 * sit_constraint_variable_pair_new:
 * @first: a `SitConstraintVariable`
 * @second: a `SitConstraintVariable`
 *
 * Creates a new `SitConstraintVariable`Pair, containing @first and @second.
 *
 * The `SitConstraintVariable`Pair acquires a reference over the two
 * given `SitConstraintVariable`s.
 *
 * Returns: a new `SitConstraintVariable`Pair
 */
SitConstraintVariablePair *
sit_constraint_variable_pair_new (SitConstraintVariable *first,
                                  SitConstraintVariable *second)
{
  SitConstraintVariablePair *res = g_new (SitConstraintVariablePair, 1);

  res->first = sit_constraint_variable_ref (first);
  res->second = sit_constraint_variable_ref (second);

  return res;
}

/*< private >
 * sit_constraint_variable_pair_free:
 * @pair: a `SitConstraintVariable`Pair
 *
 * Frees the resources associated by @pair.
 */
void
sit_constraint_variable_pair_free (SitConstraintVariablePair *pair)
{
  g_clear_pointer (&pair->first, sit_constraint_variable_unref);
  g_clear_pointer (&pair->second, sit_constraint_variable_unref);

  g_free (pair);
}

/* }}} */

/* {{{ Expressions */

/*< private >
 * Term:
 * @variable: a `SitConstraintVariable`
 * @coefficient: the coefficient applied to the @variable
 * @next: the next term in the expression
 * @prev: the previous term in the expression;
 *
 * A tuple of (@variable, @coefficient) in an equation.
 *
 * The term acquires a reference on the variable.
 */
typedef struct _Term Term;

struct _Term {
  SitConstraintVariable *variable;
  double coefficient;

  Term *next;
  Term *prev;
};

static Term *
term_new (SitConstraintVariable *variable,
          double coefficient)
{
  Term *res = g_new (Term, 1);

  res->variable = sit_constraint_variable_ref (variable);
  res->coefficient = coefficient;
  res->next = res->prev = NULL;

  return res;
}

static void
term_free (gpointer data)
{
  Term *term = data;

  if (term == NULL)
    return;

  sit_constraint_variable_unref (term->variable);

  g_free (term);
}

struct _SitConstraintExpression
{
  double constant;

  /* HashTable<Variable, Term>; the key is the term's variable,
   * and the value is owned by the hash table
   */
  GHashTable *terms;

  /* List of terms, in insertion order */
  Term *first_term;
  Term *last_term;

  /* Used by SitConstraintExpressionIter to guard against changes
   * in the expression while iterating
   */
  gint64 age;
};

/*< private >
 * sit_constraint_expression_add_term:
 * @self: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 * @coefficient: a coefficient for @variable
 *
 * Adds a new term formed by (@variable, @coefficient) into a
 * `SitConstraintExpression`.
 *
 * The @expression acquires a reference on @variable.
 */
static void
sit_constraint_expression_add_term (SitConstraintExpression *self,
                                    SitConstraintVariable *variable,
                                    double coefficient)
{
  Term *term;

  if (self->terms == NULL)
    {
      g_assert (self->first_term == NULL && self->last_term == NULL);
      self->terms = g_hash_table_new_full (NULL, NULL,
                                           NULL,
                                           term_free);
    }

  term = term_new (variable, coefficient);

  g_hash_table_insert (self->terms, term->variable, term);

  if (self->first_term == NULL)
    self->first_term = term;

  term->prev = self->last_term;

  if (self->last_term != NULL)
    self->last_term->next = term;

  self->last_term = term;

  /* Increase the age of the expression, so that we can catch
   * mutations from within an iteration over the terms
   */
  self->age += 1;
}

static void
sit_constraint_expression_remove_term (SitConstraintExpression *self,
                                       SitConstraintVariable *variable)
{
  Term *term, *iter;

  if (self->terms == NULL)
    return;

  term = g_hash_table_lookup (self->terms, variable);
  if (term == NULL)
    return;

  /* Keep the variable alive for the duration of the function */
  sit_constraint_variable_ref (variable);

  iter = self->first_term;
  while (iter != NULL)
    {
      Term *next = iter->next;
      Term *prev = iter->prev;

      if (iter == term)
        {
          if (prev != NULL)
            prev->next = next;
          if (next != NULL)
            next->prev = prev;

          if (iter == self->first_term)
            self->first_term = next;
          if (iter == self->last_term)
            self->last_term = prev;

          iter->next = NULL;
          iter->prev = NULL;

          break;
        }

      iter = next;
    }

  g_hash_table_remove (self->terms, variable);

  sit_constraint_variable_unref (variable);

  self->age += 1;
}

/*< private >
 * sit_constraint_expression_new:
 * @constant: a constant for the expression
 *
 * Creates a new `SitConstraintExpression` with the given @constant.
 *
 * Returns: (transfer full): the newly created expression
 */
SitConstraintExpression *
sit_constraint_expression_new (double constant)
{
  SitConstraintExpression *res = g_rc_box_new (SitConstraintExpression);

  res->age = 0;
  res->terms = NULL;
  res->first_term = NULL;
  res->last_term = NULL;
  res->constant = constant;

  return res;
}

/*< private >
 * sit_constraint_expression_new_from_variable:
 * @variable: a `SitConstraintVariable`
 *
 * Creates a new `SitConstraintExpression` with the given @variable.
 *
 * Returns: (transfer full): the newly created expression
 */
SitConstraintExpression *
sit_constraint_expression_new_from_variable (SitConstraintVariable *variable)
{
  SitConstraintExpression *res = sit_constraint_expression_new (0.0);

  sit_constraint_expression_add_term (res, variable, 1.0);

  return res;
}

/*< private >
 * sit_constraint_expression_ref:
 * @expression: a `SitConstraintExpression`
 *
 * Acquires a reference on @expression.
 *
 * Returns: (transfer full): the @expression, with its reference
 *   count increased
 */
SitConstraintExpression *
sit_constraint_expression_ref (SitConstraintExpression *expression)
{
  g_return_val_if_fail (expression != NULL, NULL);

  return g_rc_box_acquire (expression);
}

static void
sit_constraint_expression_clear (gpointer data)
{
  SitConstraintExpression *self = data;

  g_clear_pointer (&self->terms, g_hash_table_unref);

  self->age = 0;
  self->constant = 0.0;
  self->first_term = NULL;
  self->last_term = NULL;
}

/*< private >
 * sit_constraint_expression_unref:
 * @expression: (transfer full): a `SitConstraintExpression`
 *
 * Releases a reference on @expression.
 */
void
sit_constraint_expression_unref (SitConstraintExpression *expression)
{
  g_rc_box_release_full (expression, sit_constraint_expression_clear);
}

/*< private >
 * sit_constraint_expression_is_constant:
 * @expression: a `SitConstraintExpression`
 *
 * Checks whether @expression is a constant value, with no variable terms.
 *
 * Returns: %TRUE if the @expression is a constant
 */
gboolean
sit_constraint_expression_is_constant (const SitConstraintExpression *expression)
{
  return expression->terms == NULL;
}

/*< private >
 * sit_constraint_expression_set_constant:
 * @expression: a `SitConstraintExpression`
 * @constant: the value of the constant
 *
 * Sets the value of the constant part of @expression.
 */
void
sit_constraint_expression_set_constant (SitConstraintExpression *expression,
                                        double constant)
{
  g_return_if_fail (expression != NULL);

  expression->constant = constant;
}

/*< private >
 * sit_constraint_expression_get_constant:
 * @expression: a `SitConstraintExpression`
 *
 * Retrieves the constant value of @expression.
 *
 * Returns: the constant of @expression
 */
double
sit_constraint_expression_get_constant (const SitConstraintExpression *expression)
{
  g_return_val_if_fail (expression != NULL, 0.0);

  return expression->constant;
}

SitConstraintExpression *
sit_constraint_expression_clone (SitConstraintExpression *expression)
{
  SitConstraintExpression *res;
  Term *iter;

  res = sit_constraint_expression_new (expression->constant);

  iter = expression->first_term;
  while (iter != NULL)
    {
      sit_constraint_expression_add_term (res, iter->variable, iter->coefficient);

      iter = iter->next;
    }

  return res;
}

/*< private >
 * sit_constraint_expression_add_variable:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable` to add to @expression
 * @coefficient: the coefficient of @variable
 * @subject: (nullable): a `SitConstraintVariable`
 * @solver: (nullable): a `SitConstraintSolver`
 *
 * Adds a `(@coefficient × @variable)` term to @expression.
 *
 * If @expression already contains a term for @variable, this function will
 * update its coefficient.
 *
 * If @coefficient is 0 and @expression already contains a term for @variable,
 * the term for @variable will be removed.
 *
 * This function will notify @solver if @variable is added or removed from
 * the @expression.
 */
void
sit_constraint_expression_add_variable (SitConstraintExpression *expression,
                                        SitConstraintVariable *variable,
                                        double coefficient,
                                        SitConstraintVariable *subject,
                                        SitConstraintSolver *solver)
{
  /* If the expression already contains the variable, update the coefficient */
  if (expression->terms != NULL)
    {
      Term *t = g_hash_table_lookup (expression->terms, variable);

      if (t != NULL)
        {
          double new_coefficient = t->coefficient + coefficient;

          /* Setting the coefficient to 0 will remove the variable */
          if (G_APPROX_VALUE (new_coefficient, 0.0, 0.001))
            {
              /* Update the tableau if needed */
              if (solver != NULL)
                sit_constraint_solver_note_removed_variable (solver, variable, subject);

              sit_constraint_expression_remove_term (expression, variable);
            }
          else
            {
              t->coefficient = new_coefficient;
            }

          return;
        }
    }

  /* Otherwise, add the variable if the coefficient is non-zero */
  if (!G_APPROX_VALUE (coefficient, 0.0, 0.001))
    {
      sit_constraint_expression_add_term (expression, variable, coefficient);

      if (solver != NULL)
        sit_constraint_solver_note_added_variable (solver, variable, subject);
    }
}

/*< private >
 * sit_constraint_expression_remove_variable:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 *
 * Removes @variable from @expression.
 */
void
sit_constraint_expression_remove_variable (SitConstraintExpression *expression,
                                           SitConstraintVariable *variable)
{
  g_return_if_fail (expression != NULL);
  g_return_if_fail (variable != NULL);

  sit_constraint_expression_remove_term (expression, variable);
}

/*< private >
 * sit_constraint_expression_set_variable:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 * @coefficient: a coefficient for @variable
 *
 * Sets the @coefficient for @variable inside an @expression.
 *
 * If the @expression does not contain a term for @variable, a new
 * one will be added.
 */
void
sit_constraint_expression_set_variable (SitConstraintExpression *expression,
                                        SitConstraintVariable *variable,
                                        double coefficient)
{
  if (expression->terms != NULL)
    {
      Term *t = g_hash_table_lookup (expression->terms, variable);

      if (t != NULL)
        {
          t->coefficient = coefficient;
          return;
        }
    }

  sit_constraint_expression_add_term (expression, variable, coefficient);
}

/*< private >
 * sit_constraint_expression_add_expression:
 * @a_expr: first operand
 * @b_expr: second operand
 * @n: the multiplication factor for @b_expr
 * @subject: (nullable): a `SitConstraintVariable`
 * @solver: (nullable): a `SitConstraintSolver`
 *
 * Adds `(@n × @b_expr)` to @a_expr.
 *
 * Typically, this function is used to turn two expressions in the
 * form:
 *
 * |[
 *   a.x + a.width = b.x + b.width
 * ]|
 *
 * into a single expression:
 *
 * |[
 *   a.x + a.width - b.x - b.width = 0
 * ]|
 *
 * If @solver is not %NULL, this function will notify a `SitConstraintSolver`
 * of every variable that was added or removed from @a_expr.
 */
void
sit_constraint_expression_add_expression (SitConstraintExpression *a_expr,
                                          SitConstraintExpression *b_expr,
                                          double n,
                                          SitConstraintVariable *subject,
                                          SitConstraintSolver *solver)
{
  Term *iter;

  a_expr->constant += (n * b_expr->constant);

  iter = b_expr->last_term;
  while (iter != NULL)
    {
      Term *next = iter->prev;

      sit_constraint_expression_add_variable (a_expr,
                                              iter->variable, n * iter->coefficient,
                                              subject,
                                              solver);

      iter = next;
    }
}

/*< private >
 * sit_constraint_expression_plus_constant:
 * @expression: a `SitConstraintExpression`
 * @constant: a constant value
 *
 * Adds a @constant value to the @expression.
 *
 * This is the equivalent of creating a new `SitConstraintExpression` for
 * the @constant and calling sit_constraint_expression_add_expression().
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_plus_constant (SitConstraintExpression *expression,
                                         double constant)
{
  SitConstraintExpression *e;

  e = sit_constraint_expression_new (constant);
  sit_constraint_expression_add_expression (expression, e, 1.0, NULL, NULL);
  sit_constraint_expression_unref (e);

  return expression;
}

/*< private >
 * sit_constraint_expression_minus_constant:
 * @expression: a `SitConstraintExpression`
 * @constant: a constant value
 *
 * Removes a @constant value from the @expression.
 *
 * This is the equivalent of creating a new `SitConstraintExpression` for
 * the inverse of @constant and calling sit_constraint_expression_add_expression().
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_minus_constant (SitConstraintExpression *expression,
                                          double constant)
{
  return sit_constraint_expression_plus_constant (expression, constant * -1.0);
}

/*< private >
 * sit_constraint_expression_plus_variable:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 *
 * Adds a @variable to the @expression.
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_plus_variable (SitConstraintExpression *expression,
                                         SitConstraintVariable *variable)
{
  SitConstraintExpression *e;

  e = sit_constraint_expression_new_from_variable (variable);
  sit_constraint_expression_add_expression (expression, e, 1.0, NULL, NULL);
  sit_constraint_expression_unref (e);

  return expression;
}

/*< private >
 * sit_constraint_expression_minus_variable:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 *
 * Subtracts a @variable from the @expression.
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_minus_variable (SitConstraintExpression *expression,
                                          SitConstraintVariable *variable)
{
  SitConstraintExpression *e;

  e = sit_constraint_expression_new_from_variable (variable);
  sit_constraint_expression_add_expression (expression, e, -1.0, NULL, NULL);
  sit_constraint_expression_unref (e);

  return expression;
}

/*< private >
 * sit_constraint_expression_multiply_by:
 * @expression: a `SitConstraintExpression`
 * @factor: the multiplication factor
 *
 * Multiplies the constant part and the coefficient of all terms
 * in @expression with the given @factor.
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_multiply_by (SitConstraintExpression *expression,
                                       double factor)
{
  GHashTableIter iter;
  gpointer value_p;

  expression->constant *= factor;

  if (expression->terms == NULL)
    return expression;

  g_hash_table_iter_init (&iter, expression->terms);
  while (g_hash_table_iter_next (&iter, NULL, &value_p))
    {
      Term *t = value_p;

      t->coefficient *= factor;
    }

  return expression;
}

/*< private >
 * sit_constraint_expression_divide_by:
 * @expression: a `SitConstraintExpression`
 * @factor: the division factor
 *
 * Divides the constant part and the coefficient of all terms
 * in @expression by the given @factor.
 *
 * Returns: the @expression
 */
SitConstraintExpression *
sit_constraint_expression_divide_by (SitConstraintExpression *expression,
                                     double factor)
{
  if (G_APPROX_VALUE (factor, 0.0, 0.001))
    return expression;

  return sit_constraint_expression_multiply_by (expression, 1.0 / factor);
}

/*< private >
 * sit_constraint_expression_new_subject:
 * @expression: a `SitConstraintExpression`
 * @subject: a `SitConstraintVariable` part of @expression
 *
 * Modifies @expression to have a new @subject.
 *
 * A `SitConstraintExpression` is a linear expression in the form of
 * `@expression = 0`. If @expression contains @subject, for instance:
 *
 * |[
 *   c + (a × @subject) + (a1 × v1) + … + (an × vn) = 0
 * ]|
 *
 * this function will make @subject the new subject of the expression:
 *
 * |[
 *   subject = - (c / a) - ((a1 / a) × v1) - … - ((an / a) × vn) = 0
 * ]|
 *
 * The term @subject is removed from the @expression.
 *
 * Returns: the reciprocal of the coefficient of @subject, so we
 *   can use this function in sit_constraint_expression_change_subject()
 */
double
sit_constraint_expression_new_subject (SitConstraintExpression *expression,
                                       SitConstraintVariable *subject)
{
  double reciprocal = 1.0;
  Term *term;

  g_assert (!sit_constraint_expression_is_constant (expression));

  term = g_hash_table_lookup (expression->terms, subject);
  g_assert (term != NULL);
  g_assert (!G_APPROX_VALUE (term->coefficient, 0.0, 0.001));

  reciprocal = 1.0 / term->coefficient;

  sit_constraint_expression_remove_term (expression, subject);
  sit_constraint_expression_multiply_by (expression, -reciprocal);

  return reciprocal;
}

/*< private >
 * sit_constraint_expression_change_subject:
 * @expression: a `SitConstraintExpression`
 * @old_subject: the old subject `SitConstraintVariable` of @expression
 * @new_subject: the new subject `SitConstraintVariable` of @expression
 *
 * Turns an @expression in the form of:
 *
 * |[
 *   old_subject = c + (a × new_subject) + (a1 × v1) + … + (an × vn)
 * ]|
 *
 * into the form of:
 *
 * |[
 *   new_subject = -c / a + old_subject / a - ((a1 / a) × v1) - … - ((an / a) × vn)
 * ]|
 *
 * Which means resolving @expression for @new_subject.
 */
void
sit_constraint_expression_change_subject (SitConstraintExpression *expression,
                                          SitConstraintVariable *old_subject,
                                          SitConstraintVariable *new_subject)
{
  double reciprocal;

  g_return_if_fail (expression != NULL);
  g_return_if_fail (old_subject != NULL);
  g_return_if_fail (new_subject != NULL);

  reciprocal = sit_constraint_expression_new_subject (expression, new_subject);
  sit_constraint_expression_set_variable (expression, old_subject, reciprocal);
}

/*< private >
 * sit_constraint_expression_get_coefficient:
 * @expression: a `SitConstraintExpression`
 * @variable: a `SitConstraintVariable`
 *
 * Retrieves the coefficient of the term for @variable inside @expression.
 *
 * Returns: the coefficient of @variable
 */
double
sit_constraint_expression_get_coefficient (SitConstraintExpression *expression,
                                           SitConstraintVariable *variable)
{
  const Term *term;

  g_return_val_if_fail (expression != NULL, 0.0);
  g_return_val_if_fail (variable != NULL, 0.0);

  if (expression->terms == NULL)
    return 0.0;

  term = g_hash_table_lookup (expression->terms, variable);
  if (term == NULL)
    return 0.0;

  return term->coefficient;
}

/*< private >
 * sit_constraint_expression_substitute_out:
 * @expression: a `SitConstraintExpression`
 * @out_var: the variable to replace
 * @expr: the expression used to replace @out_var
 * @subject: (nullable): a `SitConstraintVariable`
 * @solver: (nullable): a `SitConstraintSolver`
 *
 * Replaces every term containing @out_var inside @expression with @expr.
 *
 * If @solver is not %NULL, this function will notify the `SitConstraintSolver`
 * for every variable added to or removed from @expression.
 */
void
sit_constraint_expression_substitute_out (SitConstraintExpression *expression,
                                          SitConstraintVariable *out_var,
                                          SitConstraintExpression *expr,
                                          SitConstraintVariable *subject,
                                          SitConstraintSolver *solver)
{
  double multiplier;
  Term *iter;

  if (expression->terms == NULL)
    return;

  multiplier = sit_constraint_expression_get_coefficient (expression, out_var);
  sit_constraint_expression_remove_term (expression, out_var);

  expression->constant = expression->constant + multiplier * expr->constant;

  iter = expr->first_term;
  while (iter != NULL)
    {
      SitConstraintVariable *clv = iter->variable;
      double coeff = iter->coefficient;
      Term *next = iter->next;

      if (expression->terms != NULL &&
          g_hash_table_contains (expression->terms, clv))
        {
          double old_coefficient = sit_constraint_expression_get_coefficient (expression, clv);
          double new_coefficient = old_coefficient + multiplier * coeff;

          if (G_APPROX_VALUE (new_coefficient, 0.0, 0.001))
            {
              if (solver != NULL)
                sit_constraint_solver_note_removed_variable (solver, clv, subject);

              sit_constraint_expression_remove_term (expression, clv);
            }
          else
            sit_constraint_expression_set_variable (expression, clv, new_coefficient);
        }
      else
        {
          sit_constraint_expression_set_variable (expression, clv, multiplier * coeff);

          if (solver != NULL)
            sit_constraint_solver_note_added_variable (solver, clv, subject);
        }

      iter = next;
    }
}

/*< private >
 * sit_constraint_expression_get_pivotable_variable:
 * @expression: a `SitConstraintExpression`
 *
 * Retrieves the first `SitConstraintVariable` in @expression that
 * is marked as pivotable.
 *
 * Returns: (transfer none) (nullable): a `SitConstraintVariable`
 */
SitConstraintVariable *
sit_constraint_expression_get_pivotable_variable (SitConstraintExpression *expression)
{
  Term *iter;

  if (expression->terms == NULL)
    {
      g_critical ("Expression %p is a constant", expression);
      return NULL;
    }

  iter = expression->first_term;
  while (iter != NULL)
    {
      Term *next = iter->next;

      if (sit_constraint_variable_is_pivotable (iter->variable))
        return iter->variable;

      iter = next;
    }

  return NULL;
}

/*< private >
 * sit_constraint_expression_to_string:
 * @expression: a `SitConstraintExpression`
 *
 * Creates a string containing @expression.
 *
 * This function is only useful for debugging.
 *
 * Returns: (transfer full): a string containing the given expression
 */
char *
sit_constraint_expression_to_string (const SitConstraintExpression *expression)
{
  gboolean needs_plus = FALSE;
  GString *buf;
  Term *iter;

  if (expression == NULL)
    return g_strdup ("<null>");

  buf = g_string_new (NULL);

  if (!G_APPROX_VALUE (expression->constant, 0.0, 0.001))
    {
      g_string_append_printf (buf, "%g", expression->constant);

      if (expression->terms != NULL)
        needs_plus = TRUE;
    }

  if (expression->terms == NULL)
    return g_string_free (buf, FALSE);

  iter = expression->first_term;
  while (iter != NULL)
    {
      char *str = sit_constraint_variable_to_string (iter->variable);
      Term *next = iter->next;

      if (needs_plus)
        g_string_append (buf, " + ");

      if (G_APPROX_VALUE (iter->coefficient, 1.0, 0.001))
        g_string_append_printf (buf, "%s", str);
      else
        g_string_append_printf (buf, "(%g * %s)", iter->coefficient, str);

      g_free (str);

      if (!needs_plus)
        needs_plus = TRUE;

      iter = next;
    }

  return g_string_free (buf, FALSE);
}

/* Keep in sync with SitConstraintExpressionIter */
typedef struct {
  SitConstraintExpression *expression;
  Term *current;
  gint64 age;
} RealExpressionIter;

#define REAL_EXPRESSION_ITER(i) ((RealExpressionIter *) (i))

/*< private >
 * sit_constraint_expression_iter_init:
 * @iter: a `SitConstraintExpression`Iter
 * @expression: a `SitConstraintExpression`
 *
 * Initializes an iterator over @expression.
 */
void
sit_constraint_expression_iter_init (SitConstraintExpressionIter *iter,
                                     SitConstraintExpression *expression)
{
  RealExpressionIter *riter = REAL_EXPRESSION_ITER (iter);

  riter->expression = expression;
  riter->current = NULL;
  riter->age = expression->age;
}

/*< private >
 * sit_constraint_expression_iter_next:
 * @iter: a valid `SitConstraintExpression`Iter
 * @variable: (out): the variable of the next term
 * @coefficient: (out): the coefficient of the next term
 *
 * Moves the given `SitConstraintExpression`Iter forwards to the next
 * term in the expression, starting from the first term.
 *
 * Returns: %TRUE if the iterator was moved, and %FALSE if the iterator
 *   has reached the end of the terms of the expression
 */
gboolean
sit_constraint_expression_iter_next (SitConstraintExpressionIter *iter,
                                     SitConstraintVariable **variable,
                                     double *coefficient)
{
  RealExpressionIter *riter = REAL_EXPRESSION_ITER (iter);

  g_assert (riter->age == riter->expression->age);

  if (riter->current == NULL)
    riter->current = riter->expression->first_term;
  else
    riter->current = riter->current->next;

  if (riter->current != NULL)
    {
      *coefficient = riter->current->coefficient;
      *variable = riter->current->variable;
    }

  return riter->current != NULL;
}

/*< private >
 * sit_constraint_expression_iter_prev:
 * @iter: a valid `SitConstraintExpression`Iter
 * @variable: (out): the variable of the previous term
 * @coefficient: (out): the coefficient of the previous term
 *
 * Moves the given `SitConstraintExpression`Iter backwards to the previous
 * term in the expression, starting from the last term.
 *
 * Returns: %TRUE if the iterator was moved, and %FALSE if the iterator
 *   has reached the beginning of the terms of the expression
 */
gboolean
sit_constraint_expression_iter_prev (SitConstraintExpressionIter *iter,
                                     SitConstraintVariable **variable,
                                     double *coefficient)
{
  RealExpressionIter *riter = REAL_EXPRESSION_ITER (iter);

  g_assert (riter->age == riter->expression->age);

  if (riter->current == NULL)
    riter->current = riter->expression->last_term;
  else
    riter->current = riter->current->prev;

  if (riter->current != NULL)
    {
      *coefficient = riter->current->coefficient;
      *variable = riter->current->variable;
    }

  return riter->current != NULL;
}

typedef enum {
  BUILDER_OP_NONE,
  BUILDER_OP_PLUS,
  BUILDER_OP_MINUS,
  BUILDER_OP_MULTIPLY,
  BUILDER_OP_DIVIDE
} BuilderOpType;

typedef struct
{
  SitConstraintExpression *expression;
  SitConstraintSolver *solver;
  int op;
} RealExpressionBuilder;

#define REAL_EXPRESSION_BUILDER(b) ((RealExpressionBuilder *) (b))

/*< private >
 * sit_constraint_expression_builder_init:
 * @builder: a `SitConstraintExpression`Builder
 * @solver: a `SitConstraintSolver`
 *
 * Initializes the given `SitConstraintExpression`Builder for the
 * given `SitConstraintSolver`.
 *
 * You can use the @builder to construct expressions to be added to the
 * @solver, in the form of constraints.
 *
 * A typical use is:
 *
 * ```c
 *   SitConstraintExpressionBuilder builder;
 *
 *   // "solver" is set in another part of the code
 *   sit_constraint_expression_builder_init (&builder, solver);
 *
 *   // "width" is set in another part of the code
 *   sit_constraint_expression_builder_term (&builder, width);
 *   sit_constraint_expression_builder_divide_by (&builder);
 *   sit_constraint_expression_builder_constant (&builder, 2.0);
 *
 *   // "left" is set in another part of the code
 *   sit_constraint_expression_builder_plus (&builder);
 *   sit_constraint_expression_builder_term (&builder, left);
 *
 *   // "expr" now contains the following expression:
 *   //     width / 2.0 + left
 *   SitConstraintExpression *expr =
 *     sit_constraint_expression_builder_finish (&builder);
 *
 *   // The builder is inert, and can be re-used by calling
 *   // sit_constraint_expression_builder_init() again.
 * ```
 */
void
sit_constraint_expression_builder_init (SitConstraintExpressionBuilder *builder,
                                        SitConstraintSolver *solver)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->solver = solver;
  rbuilder->expression = sit_constraint_expression_new (0);
  rbuilder->op = BUILDER_OP_NONE;
}

/*< private >
 * sit_constraint_expression_builder_term:
 * @builder: a `SitConstraintExpression`Builder
 * @term: a `SitConstraintVariable`
 *
 * Adds a variable @term to the @builder.
 */
void
sit_constraint_expression_builder_term (SitConstraintExpressionBuilder *builder,
                                        SitConstraintVariable *term)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);
  SitConstraintExpression *expr;

  expr = sit_constraint_expression_new_from_variable (term);

  switch (rbuilder->op)
    {
    case BUILDER_OP_NONE:
      g_clear_pointer (&rbuilder->expression, sit_constraint_expression_unref);
      rbuilder->expression = g_steal_pointer (&expr);
      break;

    case BUILDER_OP_PLUS:
      sit_constraint_expression_add_expression (rbuilder->expression,
                                                expr, 1.0,
                                                NULL,
                                                NULL);
      sit_constraint_expression_unref (expr);
      break;

    case BUILDER_OP_MINUS:
      sit_constraint_expression_add_expression (rbuilder->expression,
                                                expr, -1.0,
                                                NULL,
                                                NULL);
      sit_constraint_expression_unref (expr);
      break;

    default:
      break;
    }

  rbuilder->op = BUILDER_OP_NONE;
}

/*< private >
 * sit_constraint_expression_builder_plus:
 * @builder: a `SitConstraintExpression`Builder
 *
 * Adds a plus operator to the @builder.
 */
void
sit_constraint_expression_builder_plus (SitConstraintExpressionBuilder *builder)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->op = BUILDER_OP_PLUS;
}

/*< private >
 * sit_constraint_expression_builder_minus:
 * @builder: a `SitConstraintExpression`Builder
 *
 * Adds a minus operator to the @builder.
 */
void
sit_constraint_expression_builder_minus (SitConstraintExpressionBuilder *builder)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->op = BUILDER_OP_MINUS;
}

/*< private >
 * sit_constraint_expression_builder_divide_by:
 * @builder: a `SitConstraintExpression`Builder
 *
 * Adds a division operator to the @builder.
 */
void
sit_constraint_expression_builder_divide_by (SitConstraintExpressionBuilder *builder)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->op = BUILDER_OP_DIVIDE;
}

/*< private >
 * sit_constraint_expression_builder_multiply_by:
 * @builder: a `SitConstraintExpression`Builder
 *
 * Adds a multiplication operator to the @builder.
 */
void
sit_constraint_expression_builder_multiply_by (SitConstraintExpressionBuilder *builder)

{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->op = BUILDER_OP_MULTIPLY;
}

/*< private >
 * sit_constraint_expression_builder_constant:
 * @builder: a `SitConstraintExpression`Builder
 * @value: a constant value
 *
 * Adds a constant value to the @builder.
 */
void
sit_constraint_expression_builder_constant (SitConstraintExpressionBuilder *builder,
                                            double value)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  switch (rbuilder->op)
    {
    case BUILDER_OP_NONE:
      sit_constraint_expression_set_constant (rbuilder->expression, value);
      break;

    case BUILDER_OP_PLUS:
      sit_constraint_expression_plus_constant (rbuilder->expression, value);
      break;

    case BUILDER_OP_MINUS:
      sit_constraint_expression_minus_constant (rbuilder->expression, value);
      break;

    case BUILDER_OP_MULTIPLY:
      sit_constraint_expression_multiply_by (rbuilder->expression, value);
      break;

    case BUILDER_OP_DIVIDE:
      sit_constraint_expression_divide_by (rbuilder->expression, value);
      break;

    default:
      break;
    }

  rbuilder->op = BUILDER_OP_NONE;
}

/*< private >
 * sit_constraint_expression_builder_finish:
 * @builder: a `SitConstraintExpression`Builder
 *
 * Closes the given expression builder, and returns the expression.
 *
 * You can only call this function once.
 *
 * Returns: (transfer full): the built expression
 */
SitConstraintExpression *
sit_constraint_expression_builder_finish (SitConstraintExpressionBuilder *builder)
{
  RealExpressionBuilder *rbuilder = REAL_EXPRESSION_BUILDER (builder);

  rbuilder->solver = NULL;
  rbuilder->op = BUILDER_OP_NONE;

  return g_steal_pointer (&rbuilder->expression);
}

/* }}} */
