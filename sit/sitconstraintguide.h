/* sitconstraintguide.h: Flexible space for constraints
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

#include <sit/sittypes.h>
#include <sit/sitenums.h>
#include <sit/sittypebuiltins.h>

G_BEGIN_DECLS

#define SIT_TYPE_CONSTRAINT_GUIDE (sit_constraint_guide_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitConstraintGuide, sit_constraint_guide, SIT, CONSTRAINT_GUIDE, GObject)

GDK_AVAILABLE_IN_ALL
SitConstraintGuide *    sit_constraint_guide_new                (void);

GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_set_min_size       (SitConstraintGuide *guide,
                                                                 int                 width,
                                                                 int                 height);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_get_min_size       (SitConstraintGuide *guide,
                                                                 int                *width,
                                                                 int                *height);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_set_nat_size       (SitConstraintGuide *guide,
                                                                 int                 width,
                                                                 int                 height);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_get_nat_size       (SitConstraintGuide *guide,
                                                                 int                *width,
                                                                 int                *height);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_set_max_size       (SitConstraintGuide *guide,
                                                                 int                 width,
                                                                 int                 height);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_get_max_size       (SitConstraintGuide *guide,
                                                                 int                *width,
                                                                 int                *height);

GDK_AVAILABLE_IN_ALL
SitConstraintStrength   sit_constraint_guide_get_strength       (SitConstraintGuide *guide);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_set_strength       (SitConstraintGuide    *guide,
                                                                 SitConstraintStrength  strength);

GDK_AVAILABLE_IN_ALL
void                    sit_constraint_guide_set_name           (SitConstraintGuide *guide,
                                                                 const char         *name);
GDK_AVAILABLE_IN_ALL
const char *            sit_constraint_guide_get_name           (SitConstraintGuide *guide);

G_END_DECLS
