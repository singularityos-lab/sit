/*
 * Copyright © 2019 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_NO_SELECTION (sit_no_selection_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitNoSelection, sit_no_selection, SIT, NO_SELECTION, GObject)

SIT_AVAILABLE_IN_ALL
SitNoSelection *        sit_no_selection_new                    (GListModel             *model);

SIT_AVAILABLE_IN_ALL
GListModel *            sit_no_selection_get_model              (SitNoSelection         *self);
SIT_AVAILABLE_IN_ALL
void                    sit_no_selection_set_model              (SitNoSelection         *self,
                                                                 GListModel             *model);

G_END_DECLS

