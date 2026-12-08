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

#include "sitlistfactorywidgetprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_ITEM_WIDGET         (sit_list_item_widget_get_type ())
#define SIT_LIST_ITEM_WIDGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_ITEM_WIDGET, SitListItemWidget))
#define SIT_LIST_ITEM_WIDGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_ITEM_WIDGET, SitListItemWidgetClass))
#define SIT_IS_LIST_ITEM_WIDGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_ITEM_WIDGET))
#define SIT_IS_LIST_ITEM_WIDGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_ITEM_WIDGET))
#define SIT_LIST_ITEM_WIDGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_ITEM_WIDGET, SitListItemWidgetClass))

typedef struct _SitListItemWidget SitListItemWidget;
typedef struct _SitListItemWidgetClass SitListItemWidgetClass;

struct _SitListItemWidget
{
  SitListFactoryWidget parent_instance;
};

struct _SitListItemWidgetClass
{
  SitListFactoryWidgetClass parent_class;
};

GType                   sit_list_item_widget_get_type           (void) G_GNUC_CONST;

SitWidget *             sit_list_item_widget_new                (SitListItemFactory     *factory,
                                                                 const char             *css_name,
                                                                 SitAccessibleRole       role);

void                    sit_list_item_widget_set_child          (SitListItemWidget      *self,
                                                                 SitWidget              *child);

G_END_DECLS

