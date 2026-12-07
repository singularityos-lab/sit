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

#include "sitlistfactorywidgetprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_ROW_WIDGET         (sit_column_view_row_widget_get_type ())
#define SIT_COLUMN_VIEW_ROW_WIDGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLUMN_VIEW_ROW_WIDGET, SitColumnViewRowWidget))
#define SIT_COLUMN_VIEW_ROW_WIDGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_COLUMN_VIEW_ROW_WIDGET, SitColumnViewRowWidgetClass))
#define SIT_IS_COLUMN_VIEW_ROW_WIDGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLUMN_VIEW_ROW_WIDGET))
#define SIT_IS_COLUMN_VIEW_ROW_WIDGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_COLUMN_VIEW_ROW_WIDGET))
#define SIT_COLUMN_VIEW_ROW_WIDGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_COLUMN_VIEW_ROW_WIDGET, SitColumnViewRowWidgetClass))

typedef struct _SitColumnViewRowWidget SitColumnViewRowWidget;
typedef struct _SitColumnViewRowWidgetClass SitColumnViewRowWidgetClass;

struct _SitColumnViewRowWidget
{
  SitListFactoryWidget parent_instance;
};

struct _SitColumnViewRowWidgetClass
{
  SitListFactoryWidgetClass parent_class;
};

GType                   sit_column_view_row_widget_get_type             (void) G_GNUC_CONST;

SitWidget *             sit_column_view_row_widget_new                  (SitListItemFactory     *factory,
                                                                         gboolean                is_header);

void                    sit_column_view_row_widget_add_child            (SitColumnViewRowWidget *self,
                                                                         SitWidget              *child);
void                    sit_column_view_row_widget_reorder_child        (SitColumnViewRowWidget *self,
                                                                         SitWidget              *child,
                                                                         guint                   position);
void                    sit_column_view_row_widget_remove_child         (SitColumnViewRowWidget *self,
                                                                         SitWidget              *child);

G_END_DECLS

