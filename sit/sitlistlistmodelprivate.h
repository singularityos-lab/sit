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

#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_LIST_LIST_MODEL         (sit_list_list_model_get_type ())
#define SIT_LIST_LIST_MODEL(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_LIST_MODEL, SitListListModel))
#define SIT_LIST_LIST_MODEL_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_LIST_MODEL, SitListListModelClass))
#define SIT_IS_LIST_LIST_MODEL(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_LIST_MODEL))
#define SIT_IS_LIST_LIST_MODEL_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_LIST_MODEL))
#define SIT_LIST_LIST_MODEL_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_LIST_MODEL, SitListListModelClass))

typedef struct _SitListListModel SitListListModel;
typedef struct _SitListListModelClass SitListListModelClass;

GType                   sit_list_list_model_get_type            (void) G_GNUC_CONST;

SitListListModel *      sit_list_list_model_new                 (gpointer                (* get_first) (gpointer),
                                                                 gpointer                (* get_next) (gpointer, gpointer),
                                                                 gpointer                (* get_previous) (gpointer, gpointer),
                                                                 gpointer                (* get_last) (gpointer),
                                                                 gpointer                (* get_item) (gpointer, gpointer),
                                                                 gpointer                data,
                                                                 GDestroyNotify          notify);

SitListListModel *      sit_list_list_model_new_with_size       (guint                   n_items,
                                                                 gpointer                (* get_first) (gpointer),
                                                                 gpointer                (* get_next) (gpointer, gpointer),
                                                                 gpointer                (* get_previous) (gpointer, gpointer),
                                                                 gpointer                (* get_last) (gpointer),
                                                                 gpointer                (* get_item) (gpointer, gpointer),
                                                                 gpointer                data,
                                                                 GDestroyNotify          notify);

void                    sit_list_list_model_item_added          (SitListListModel       *self,
                                                                 gpointer                item);
void                    sit_list_list_model_item_added_at       (SitListListModel       *self,
                                                                 guint                   position);
void                    sit_list_list_model_item_removed        (SitListListModel       *self,
                                                                 gpointer                previous);
void                    sit_list_list_model_item_removed_at     (SitListListModel       *self,
                                                                 guint                   position);
void                    sit_list_list_model_item_moved          (SitListListModel       *self,
                                                                 gpointer                item,
                                                                 gpointer                previous_previous);

void                    sit_list_list_model_clear               (SitListListModel       *self);


G_END_DECLS

