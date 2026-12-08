/*
 * Copyright © 2019 Benjamin Otte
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

#include "sitcolumnviewcolumn.h"

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_TITLE         (sit_column_view_title_get_type ())
#define SIT_COLUMN_VIEW_TITLE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLUMN_VIEW_TITLE, SitColumnViewTitle))
#define SIT_COLUMN_VIEW_TITLE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_COLUMN_VIEW_TITLE, SitColumnViewTitleClass))
#define SIT_IS_COLUMN_VIEW_TITLE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLUMN_VIEW_TITLE))
#define SIT_IS_COLUMN_VIEW_TITLE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_COLUMN_VIEW_TITLE))
#define SIT_COLUMN_VIEW_TITLE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_COLUMN_VIEW_TITLE, SitColumnViewTitleClass))

typedef struct _SitColumnViewTitle SitColumnViewTitle;
typedef struct _SitColumnViewTitleClass SitColumnViewTitleClass;

GType                   sit_column_view_title_get_type          (void) G_GNUC_CONST;

SitWidget *             sit_column_view_title_new               (SitColumnViewColumn    *column);

void                    sit_column_view_title_set_title         (SitColumnViewTitle     *self,
                                                                 const char             *title);
void                    sit_column_view_title_set_menu          (SitColumnViewTitle     *self,
                                                                 GMenuModel             *model);

void                    sit_column_view_title_update_sort       (SitColumnViewTitle     *self);

SitColumnViewColumn *   sit_column_view_title_get_column        (SitColumnViewTitle     *self);

G_END_DECLS

