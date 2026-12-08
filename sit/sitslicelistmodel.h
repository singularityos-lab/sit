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


G_BEGIN_DECLS

#define SIT_TYPE_SLICE_LIST_MODEL (sit_slice_list_model_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitSliceListModel, sit_slice_list_model, SIT, SLICE_LIST_MODEL, GObject)

SIT_AVAILABLE_IN_ALL
SitSliceListModel *     sit_slice_list_model_new                (GListModel             *model,
                                                                 guint                   offset,
                                                                 guint                   size);

SIT_AVAILABLE_IN_ALL
void                    sit_slice_list_model_set_model          (SitSliceListModel      *self,
                                                                 GListModel             *model);
SIT_AVAILABLE_IN_ALL
GListModel *            sit_slice_list_model_get_model          (SitSliceListModel      *self);
SIT_AVAILABLE_IN_ALL
void                    sit_slice_list_model_set_offset         (SitSliceListModel      *self,
                                                                 guint                   offset);
SIT_AVAILABLE_IN_ALL
guint                   sit_slice_list_model_get_offset         (SitSliceListModel      *self);
SIT_AVAILABLE_IN_ALL
void                    sit_slice_list_model_set_size           (SitSliceListModel      *self,
                                                                 guint                   size);
SIT_AVAILABLE_IN_ALL
guint                   sit_slice_list_model_get_size           (SitSliceListModel      *self);

G_END_DECLS

