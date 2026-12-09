/*
 * Copyright © 2018 Red Hat, Inc.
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

#include <sit/sitwidget.h>
#include <sit/sitexpression.h>
#include "sit/sitstringfilter.h"

G_BEGIN_DECLS

#define SIT_TYPE_DROP_DOWN         (sit_drop_down_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitDropDown, sit_drop_down, SIT, DROP_DOWN, SitWidget)

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_drop_down_new                               (GListModel             *model,
                                                                 SitExpression          *expression);

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_drop_down_new_from_strings                  (const char * const *    strings);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_model                         (SitDropDown            *self,
                                                                 GListModel             *model);
SIT_AVAILABLE_IN_ALL
GListModel *    sit_drop_down_get_model                         (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_selected                      (SitDropDown            *self,
                                                                 guint                   position);
SIT_AVAILABLE_IN_ALL
guint           sit_drop_down_get_selected                      (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
gpointer        sit_drop_down_get_selected_item                 (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_factory                       (SitDropDown            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *
                sit_drop_down_get_factory                       (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_list_factory                  (SitDropDown            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *
                sit_drop_down_get_list_factory                  (SitDropDown            *self);

SIT_AVAILABLE_IN_4_12
void            sit_drop_down_set_header_factory                (SitDropDown            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_4_12
SitListItemFactory *
                sit_drop_down_get_header_factory                (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_expression                    (SitDropDown            *self,
                                                                 SitExpression          *expression);
SIT_AVAILABLE_IN_ALL
SitExpression * sit_drop_down_get_expression                    (SitDropDown            *self);

SIT_AVAILABLE_IN_ALL
void            sit_drop_down_set_enable_search                 (SitDropDown            *self,
                                                                 gboolean                enable_search);
SIT_AVAILABLE_IN_ALL
gboolean        sit_drop_down_get_enable_search                 (SitDropDown            *self);

SIT_AVAILABLE_IN_4_6
void            sit_drop_down_set_show_arrow                    (SitDropDown            *self,
                                                                 gboolean                show_arrow);
SIT_AVAILABLE_IN_4_6
gboolean        sit_drop_down_get_show_arrow                    (SitDropDown            *self);

SIT_AVAILABLE_IN_4_12
void            sit_drop_down_set_search_match_mode             (SitDropDown            *self,
                                                                 SitStringFilterMatchMode search_match_mode);
SIT_AVAILABLE_IN_4_12
SitStringFilterMatchMode
                sit_drop_down_get_search_match_mode             (SitDropDown            *self);

G_END_DECLS

