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

#include "sitlistheaderbaseprivate.h"

#include "sitlistitemfactory.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_HEADER_WIDGET         (sit_list_header_widget_get_type ())
#define SIT_LIST_HEADER_WIDGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_HEADER_WIDGET, SitListHeaderWidget))
#define SIT_LIST_HEADER_WIDGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_HEADER_WIDGET, SitListHeaderWidgetClass))
#define SIT_IS_LIST_HEADER_WIDGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_HEADER_WIDGET))
#define SIT_IS_LIST_HEADER_WIDGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_HEADER_WIDGET))
#define SIT_LIST_HEADER_WIDGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_HEADER_WIDGET, SitListHeaderWidgetClass))

typedef struct _SitListHeaderWidget SitListHeaderWidget;
typedef struct _SitListHeaderWidgetClass SitListHeaderWidgetClass;

struct _SitListHeaderWidget
{
  SitListHeaderBase parent_instance;
};

struct _SitListHeaderWidgetClass
{
  SitListHeaderBaseClass parent_class;
};

GType                   sit_list_header_widget_get_type         (void) G_GNUC_CONST;

SitWidget *             sit_list_header_widget_new              (SitListItemFactory     *factory);

void                    sit_list_header_widget_set_factory      (SitListHeaderWidget    *self,
                                                                 SitListItemFactory     *factory);
SitListItemFactory *    sit_list_header_widget_get_factory      (SitListHeaderWidget    *self);

void                    sit_list_header_widget_set_child        (SitListHeaderWidget    *self,
                                                                 SitWidget              *child);


G_END_DECLS

