/*
 * Copyright © 2020 Red Hat, Inc.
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
 * Authors: Matthias Clasen
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
#include <sit/sitselectionmodel.h>

G_BEGIN_DECLS

#define SIT_TYPE_SELECTION_FILTER_MODEL (sit_selection_filter_model_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitSelectionFilterModel, sit_selection_filter_model, SIT, SELECTION_FILTER_MODEL, GObject)

GDK_AVAILABLE_IN_ALL
SitSelectionFilterModel * sit_selection_filter_model_new          (SitSelectionModel           *model);

GDK_AVAILABLE_IN_ALL
void                      sit_selection_filter_model_set_model    (SitSelectionFilterModel     *self,
                                                                   SitSelectionModel           *model);
GDK_AVAILABLE_IN_ALL
SitSelectionModel *       sit_selection_filter_model_get_model    (SitSelectionFilterModel     *self);

G_END_DECLS

