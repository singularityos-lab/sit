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
#include <sit/sitwidget.h>
#include <sit/sitsorter.h>


G_BEGIN_DECLS

#define SIT_TYPE_SORT_LIST_MODEL (sit_sort_list_model_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitSortListModel, sit_sort_list_model, SIT, SORT_LIST_MODEL, GObject)

GDK_AVAILABLE_IN_ALL
SitSortListModel *      sit_sort_list_model_new                 (GListModel            *model,
                                                                 SitSorter             *sorter);
GDK_AVAILABLE_IN_ALL
void                    sit_sort_list_model_set_sorter          (SitSortListModel       *self,
                                                                 SitSorter              *sorter);
GDK_AVAILABLE_IN_ALL
SitSorter *             sit_sort_list_model_get_sorter          (SitSortListModel       *self);

GDK_AVAILABLE_IN_4_12
void                    sit_sort_list_model_set_section_sorter  (SitSortListModel       *self,
                                                                 SitSorter              *sorter);
GDK_AVAILABLE_IN_4_12
SitSorter *             sit_sort_list_model_get_section_sorter  (SitSortListModel       *self);

GDK_AVAILABLE_IN_ALL
void                    sit_sort_list_model_set_model           (SitSortListModel       *self,
                                                                 GListModel             *model);
GDK_AVAILABLE_IN_ALL
GListModel *            sit_sort_list_model_get_model           (SitSortListModel       *self);

GDK_AVAILABLE_IN_ALL
void                    sit_sort_list_model_set_incremental     (SitSortListModel       *self,
                                                                 gboolean                incremental);
GDK_AVAILABLE_IN_ALL
gboolean                sit_sort_list_model_get_incremental     (SitSortListModel       *self);

GDK_AVAILABLE_IN_ALL
guint                   sit_sort_list_model_get_pending         (SitSortListModel       *self);

G_END_DECLS

