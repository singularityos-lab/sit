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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitcolumnview.h>
#include <sit/sitsorter.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW_COLUMN         (sit_column_view_column_get_type ())
#define SIT_COLUMN_VIEW_COLUMN(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLUMN_VIEW_COLUMN, SitColumnViewColumn))
#define SIT_COLUMN_VIEW_COLUMN_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_COLUMN_VIEW_COLUMN, SitColumnViewColumnClass))
#define SIT_IS_COLUMN_VIEW_COLUMN(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLUMN_VIEW_COLUMN))
#define SIT_IS_COLUMN_VIEW_COLUMN_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_COLUMN_VIEW_COLUMN))
#define SIT_COLUMN_VIEW_COLUMN_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_COLUMN_VIEW_COLUMN, SitColumnViewColumnClass))
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitColumnViewColumn, g_object_unref)

typedef struct _SitColumnViewColumnClass SitColumnViewColumnClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_column_view_column_get_type                 (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitColumnViewColumn *   sit_column_view_column_new                      (const char             *title,
                                                                         SitListItemFactory     *factory);

SIT_AVAILABLE_IN_ALL
SitColumnView *         sit_column_view_column_get_column_view          (SitColumnViewColumn    *self);
SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_factory              (SitColumnViewColumn    *self,
                                                                         SitListItemFactory     *factory);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *    sit_column_view_column_get_factory              (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_title                (SitColumnViewColumn    *self,
                                                                         const char             *title);
SIT_AVAILABLE_IN_ALL
const char *            sit_column_view_column_get_title                (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_sorter               (SitColumnViewColumn    *self,
                                                                         SitSorter              *sorter);
SIT_AVAILABLE_IN_ALL
SitSorter *             sit_column_view_column_get_sorter               (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_visible              (SitColumnViewColumn    *self,
                                                                         gboolean                visible);
SIT_AVAILABLE_IN_ALL
gboolean                sit_column_view_column_get_visible              (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL

void                    sit_column_view_column_set_header_menu          (SitColumnViewColumn    *self,
                                                                         GMenuModel             *menu);
SIT_AVAILABLE_IN_ALL
GMenuModel *            sit_column_view_column_get_header_menu          (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_fixed_width          (SitColumnViewColumn    *self,
                                                                         int                     fixed_width);
SIT_AVAILABLE_IN_ALL
int                     sit_column_view_column_get_fixed_width          (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_resizable            (SitColumnViewColumn    *self,
                                                                         gboolean                resizable);
SIT_AVAILABLE_IN_ALL
gboolean                sit_column_view_column_get_resizable            (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_ALL
void                    sit_column_view_column_set_expand               (SitColumnViewColumn    *self,
                                                                         gboolean                expand);
SIT_AVAILABLE_IN_ALL
gboolean                sit_column_view_column_get_expand               (SitColumnViewColumn    *self);

SIT_AVAILABLE_IN_4_10
void                    sit_column_view_column_set_id                   (SitColumnViewColumn    *self,
                                                                         const char             *id);
SIT_AVAILABLE_IN_4_10
const char *            sit_column_view_column_get_id                   (SitColumnViewColumn    *self);

G_END_DECLS

