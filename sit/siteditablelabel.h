/* GTK - The GIMP Toolkit
 * Copyright (C) 2020 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_EDITABLE_LABEL (sit_editable_label_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitEditableLabel, sit_editable_label, SIT, EDITABLE_LABEL, SitWidget)

SIT_AVAILABLE_IN_ALL
SitWidget *           sit_editable_label_new            (const char       *str);

SIT_AVAILABLE_IN_ALL
gboolean              sit_editable_label_get_editing    (SitEditableLabel *self);

SIT_AVAILABLE_IN_ALL
void                  sit_editable_label_start_editing  (SitEditableLabel *self);

SIT_AVAILABLE_IN_ALL
void                  sit_editable_label_stop_editing   (SitEditableLabel *self,
                                                         gboolean          commit);

G_END_DECLS

