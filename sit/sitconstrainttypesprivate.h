/* sitconstrainttypesprivate.h: Private types for the constraint solver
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

#include <sit/sittypes.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

typedef struct _SitConstraintVariable           SitConstraintVariable;
typedef struct _SitConstraintExpression         SitConstraintExpression;
typedef struct _SitConstraintExpressionBuilder  SitConstraintExpressionBuilder;

/*< private >
 * SitConstraintRef:
 *
 * A reference to a constraint stored inside the solver; while `SitConstraint`
 * represent the public API, a `SitConstraintRef` represents data stored inside
 * the solver. A `SitConstraintRef` is completely opaque, and should only be
 * used to remove a constraint from the solver.
 */
typedef struct _SitConstraintRef                SitConstraintRef;

/*< private >
 * SitConstraintSolver:
 *
 * A simplex solver using the Cassowary constraint solving algorithm.
 */
typedef struct _SitConstraintSolver             SitConstraintSolver;

G_END_DECLS
