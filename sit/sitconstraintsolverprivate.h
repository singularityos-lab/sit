/* sitconstraintsolverprivate.h: Constraint solver based on the Cassowary method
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

#define SIT_TYPE_CONSTRAINT_SOLVER (sit_constraint_solver_get_type())

G_DECLARE_FINAL_TYPE (SitConstraintSolver, sit_constraint_solver, SIT, CONSTRAINT_SOLVER, GObject)

SitConstraintSolver *
sit_constraint_solver_new (void);

void
sit_constraint_solver_freeze (SitConstraintSolver *solver);

void
sit_constraint_solver_thaw (SitConstraintSolver *solver);

void
sit_constraint_solver_resolve (SitConstraintSolver *solver);

SitConstraintVariable *
sit_constraint_solver_create_variable (SitConstraintSolver *solver,
                                       const char          *prefix,
                                       const char          *name,
                                       double               value);

SitConstraintRef *
sit_constraint_solver_add_constraint (SitConstraintSolver     *solver,
                                      SitConstraintVariable   *variable,
                                      SitConstraintRelation    relation,
                                      SitConstraintExpression *expression,
                                      int                      strength);

void
sit_constraint_solver_remove_constraint (SitConstraintSolver *solver,
                                         SitConstraintRef    *reference);

SitConstraintRef *
sit_constraint_solver_add_stay_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable,
                                         int                    strength);

void
sit_constraint_solver_remove_stay_variable (SitConstraintSolver   *solver,
                                            SitConstraintVariable *variable);

gboolean
sit_constraint_solver_has_stay_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable);

SitConstraintRef *
sit_constraint_solver_add_edit_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable,
                                         int                    strength);

void
sit_constraint_solver_remove_edit_variable (SitConstraintSolver   *solver,
                                            SitConstraintVariable *variable);

gboolean
sit_constraint_solver_has_edit_variable (SitConstraintSolver   *solver,
                                         SitConstraintVariable *variable);

void
sit_constraint_solver_suggest_value (SitConstraintSolver   *solver,
                                     SitConstraintVariable *variable,
                                     double                 value);

void
sit_constraint_solver_begin_edit (SitConstraintSolver *solver);

void
sit_constraint_solver_end_edit (SitConstraintSolver *solver);

void
sit_constraint_solver_note_added_variable (SitConstraintSolver *self,
                                           SitConstraintVariable *variable,
                                           SitConstraintVariable *subject);

void
sit_constraint_solver_note_removed_variable (SitConstraintSolver *self,
                                             SitConstraintVariable *variable,
                                             SitConstraintVariable *subject);

void
sit_constraint_solver_remove_unused_variable (SitConstraintSolver   *solver,
                                              SitConstraintVariable *variable);

void
sit_constraint_solver_clear (SitConstraintSolver *solver);

char *
sit_constraint_solver_to_string (SitConstraintSolver *solver);

char *
sit_constraint_solver_statistics (SitConstraintSolver *solver);

G_END_DECLS
