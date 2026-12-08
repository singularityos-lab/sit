/* sitconstraintguideprivate.h: Constraint between two widgets
 * Copyright 2019 Red Hat, Inc.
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
 * Author: Matthias Clasen
 */

#pragma once

#include "sitconstraintguide.h"
#include "sitconstraintlayout.h"
#include "sitconstrainttypesprivate.h"

G_BEGIN_DECLS

void                   sit_constraint_guide_update        (SitConstraintGuide     *guide);
void                   sit_constraint_guide_detach        (SitConstraintGuide     *guide);

SitConstraintVariable *sit_constraint_guide_get_attribute (SitConstraintGuide      *guide,
                                                           SitConstraintAttribute  attr);

SitConstraintLayout   *sit_constraint_guide_get_layout    (SitConstraintGuide     *guide);
void                   sit_constraint_guide_set_layout    (SitConstraintGuide     *guide,
                                                           SitConstraintLayout    *layout);

G_END_DECLS
