/* sitconstraintlayout.h: Layout manager using constraints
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

#include <sit/sitlayoutmanager.h>
#include <sit/sitconstraint.h>
#include <sit/sitconstraintguide.h>

G_BEGIN_DECLS

#define SIT_TYPE_CONSTRAINT_LAYOUT (sit_constraint_layout_get_type ())
#define SIT_TYPE_CONSTRAINT_LAYOUT_CHILD (sit_constraint_layout_child_get_type ())
#define SIT_CONSTRAINT_VFL_PARSER_ERROR (sit_constraint_vfl_parser_error_quark ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitConstraintLayoutChild, sit_constraint_layout_child, SIT, CONSTRAINT_LAYOUT_CHILD, SitLayoutChild)

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitConstraintLayout, sit_constraint_layout, SIT, CONSTRAINT_LAYOUT, SitLayoutManager)

GDK_AVAILABLE_IN_ALL
GQuark                  sit_constraint_vfl_parser_error_quark   (void);

GDK_AVAILABLE_IN_ALL
SitLayoutManager *      sit_constraint_layout_new               (void);

GDK_AVAILABLE_IN_ALL
void                    sit_constraint_layout_add_constraint    (SitConstraintLayout *layout,
                                                                 SitConstraint       *constraint);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_layout_remove_constraint (SitConstraintLayout *layout,
                                                                 SitConstraint       *constraint);

GDK_AVAILABLE_IN_ALL
void                    sit_constraint_layout_add_guide         (SitConstraintLayout *layout,
                                                                 SitConstraintGuide  *guide);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_layout_remove_guide      (SitConstraintLayout *layout,
                                                                 SitConstraintGuide  *guide);
GDK_AVAILABLE_IN_ALL
void                    sit_constraint_layout_remove_all_constraints            (SitConstraintLayout *layout);

GDK_AVAILABLE_IN_ALL
GList *                 sit_constraint_layout_add_constraints_from_description  (SitConstraintLayout *layout,
                                                                                 const char * const   lines[],
                                                                                 gsize                n_lines,
                                                                                 int                  hspacing,
                                                                                 int                  vspacing,
                                                                                 GError             **error,
                                                                                 const char          *first_view,
                                                                                 ...) G_GNUC_NULL_TERMINATED;
GDK_AVAILABLE_IN_ALL
GList *                 sit_constraint_layout_add_constraints_from_descriptionv (SitConstraintLayout *layout,
                                                                                 const char * const   lines[],
                                                                                 gsize                n_lines,
                                                                                 int                  hspacing,
                                                                                 int                  vspacing,
                                                                                 GHashTable          *views,
                                                                                 GError             **error);

GDK_AVAILABLE_IN_ALL
GListModel *          sit_constraint_layout_observe_constraints (SitConstraintLayout *layout);
GDK_AVAILABLE_IN_ALL
GListModel *          sit_constraint_layout_observe_guides (SitConstraintLayout *layout);

G_END_DECLS
