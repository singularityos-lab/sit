/* sitconstraintprivate.h: Constraint between two widgets
 * Copyright 2019  GNOME Foundation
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

#include "sitconstraint.h"
#include "sitconstrainttypesprivate.h"

G_BEGIN_DECLS

struct _SitConstraint
{
  GObject parent_instance;

  SitConstraintAttribute target_attribute;
  SitConstraintAttribute source_attribute;

  SitConstraintTarget *target;
  SitConstraintTarget *source;

  SitConstraintRelation relation;

  double multiplier;
  double constant;

  int strength;

  /* A reference to the real constraint inside the
   * SitConstraintSolver, so we can remove it when
   * finalizing the SitConstraint instance
   */
  SitConstraintRef *constraint_ref;

  SitConstraintSolver *solver;

  guint active : 1;
};

void    sit_constraint_attach           (SitConstraint       *constraint,
                                         SitConstraintSolver *solver,
                                         SitConstraintRef    *ref);
void    sit_constraint_detach           (SitConstraint       *constraint);

G_END_DECLS
