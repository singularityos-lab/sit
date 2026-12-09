/*
 * Copyright © 2018 Benjamin Otte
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

#define SIT_TYPE_SINGLE_SELECTION (sit_single_selection_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitSingleSelection, sit_single_selection, SIT, SINGLE_SELECTION, GObject)

SIT_AVAILABLE_IN_ALL
SitSingleSelection *    sit_single_selection_new                (GListModel             *model);

SIT_AVAILABLE_IN_ALL
GListModel *            sit_single_selection_get_model          (SitSingleSelection     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_single_selection_set_model          (SitSingleSelection     *self,
                                                                 GListModel             *model);
SIT_AVAILABLE_IN_ALL
guint                   sit_single_selection_get_selected       (SitSingleSelection     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_single_selection_set_selected       (SitSingleSelection     *self,
                                                                 guint                   position);
SIT_AVAILABLE_IN_ALL
gpointer                sit_single_selection_get_selected_item  (SitSingleSelection     *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_single_selection_get_autoselect     (SitSingleSelection     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_single_selection_set_autoselect     (SitSingleSelection     *self,
                                                                 gboolean                autoselect);
SIT_AVAILABLE_IN_ALL
gboolean                sit_single_selection_get_can_unselect   (SitSingleSelection     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_single_selection_set_can_unselect   (SitSingleSelection     *self,
                                                                 gboolean                can_unselect);

G_END_DECLS

