/*
 * Copyright © 2023 Benjamin Otte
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

#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_ITEM_BASE         (sit_list_item_base_get_type ())
#define SIT_LIST_ITEM_BASE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_ITEM_BASE, SitListItemBase))
#define SIT_LIST_ITEM_BASE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_ITEM_BASE, SitListItemBaseClass))
#define SIT_IS_LIST_ITEM_BASE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_ITEM_BASE))
#define SIT_IS_LIST_ITEM_BASE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_ITEM_BASE))
#define SIT_LIST_ITEM_BASE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_ITEM_BASE, SitListItemBaseClass))

typedef struct _SitListItemBase SitListItemBase;
typedef struct _SitListItemBaseClass SitListItemBaseClass;

struct _SitListItemBase
{
  SitWidget parent_instance;
};

struct _SitListItemBaseClass
{
  SitWidgetClass parent_class;

  void                  (* update)                              (SitListItemBase        *self,
                                                                 guint                   position,
                                                                 gpointer                item,
                                                                 gboolean                selected);
};

GType                   sit_list_item_base_get_type             (void) G_GNUC_CONST;

void                    sit_list_item_base_update               (SitListItemBase        *self,
                                                                 guint                   position,
                                                                 gpointer                item,
                                                                 gboolean                selected);

guint                   sit_list_item_base_get_position         (SitListItemBase        *self);
gpointer                sit_list_item_base_get_item             (SitListItemBase        *self);
gboolean                sit_list_item_base_get_selected         (SitListItemBase        *self);

G_END_DECLS

