/* sitconstraint.h: Constraint between two widgets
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

#include <sit/sittypes.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

typedef struct _SitConstraintTarget SitConstraintTarget;

#define SIT_TYPE_CONSTRAINT_TARGET (sit_constraint_target_get_type ())

/**
 * SitConstraintTarget:
 *
 * Makes it possible to use an object as source or target in a
 * [class@Sit.Constraint].
 *
 * Besides `SitWidget`, it is also implemented by `SitConstraintGuide`.
 */

GDK_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitConstraintTarget, sit_constraint_target, SIT, CONSTRAINT_TARGET, GObject)

#define SIT_TYPE_CONSTRAINT (sit_constraint_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitConstraint, sit_constraint, SIT, CONSTRAINT, GObject)

GDK_AVAILABLE_IN_ALL
SitConstraint *         sit_constraint_new                      (gpointer                target,
                                                                 SitConstraintAttribute  target_attribute,
                                                                 SitConstraintRelation   relation,
                                                                 gpointer                source,
                                                                 SitConstraintAttribute  source_attribute,
                                                                 double                  multiplier,
                                                                 double                  constant,
                                                                 int                     strength);
GDK_AVAILABLE_IN_ALL
SitConstraint *         sit_constraint_new_constant             (gpointer                target,
                                                                 SitConstraintAttribute  target_attribute,
                                                                 SitConstraintRelation   relation,
                                                                 double                  constant,
                                                                 int                     strength);

GDK_AVAILABLE_IN_ALL
SitConstraintTarget *   sit_constraint_get_target               (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
SitConstraintAttribute  sit_constraint_get_target_attribute     (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
SitConstraintTarget *   sit_constraint_get_source               (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
SitConstraintAttribute  sit_constraint_get_source_attribute     (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
SitConstraintRelation   sit_constraint_get_relation             (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
double                  sit_constraint_get_multiplier           (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
double                  sit_constraint_get_constant             (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
int                     sit_constraint_get_strength             (SitConstraint          *constraint);

GDK_AVAILABLE_IN_ALL
gboolean                sit_constraint_is_required              (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
gboolean                sit_constraint_is_attached              (SitConstraint          *constraint);
GDK_AVAILABLE_IN_ALL
gboolean                sit_constraint_is_constant              (SitConstraint          *constraint);

G_END_DECLS
