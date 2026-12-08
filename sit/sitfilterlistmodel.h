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


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
#include <sit/sitfilter.h>


G_BEGIN_DECLS

#define SIT_TYPE_FILTER_LIST_MODEL (sit_filter_list_model_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitFilterListModel, sit_filter_list_model, SIT, FILTER_LIST_MODEL, GObject)

SIT_AVAILABLE_IN_ALL
SitFilterListModel *    sit_filter_list_model_new               (GListModel             *model,
                                                                 SitFilter              *filter);

SIT_AVAILABLE_IN_ALL
void                    sit_filter_list_model_set_filter        (SitFilterListModel     *self,
                                                                 SitFilter              *filter);
SIT_AVAILABLE_IN_ALL
SitFilter *             sit_filter_list_model_get_filter        (SitFilterListModel     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_filter_list_model_set_model         (SitFilterListModel     *self,
                                                                 GListModel             *model);
SIT_AVAILABLE_IN_ALL
GListModel *            sit_filter_list_model_get_model         (SitFilterListModel     *self);
SIT_AVAILABLE_IN_ALL
void                    sit_filter_list_model_set_incremental   (SitFilterListModel     *self,
                                                                 gboolean                incremental);
SIT_AVAILABLE_IN_ALL
gboolean                sit_filter_list_model_get_incremental   (SitFilterListModel     *self);
SIT_AVAILABLE_IN_ALL
guint                   sit_filter_list_model_get_pending       (SitFilterListModel     *self);

SIT_AVAILABLE_IN_4_20
gboolean                sit_filter_list_model_get_watch_items   (SitFilterListModel     *self);
SIT_AVAILABLE_IN_4_20
void                    sit_filter_list_model_set_watch_items   (SitFilterListModel     *self,
                                                                 gboolean                watch_items);

G_END_DECLS

