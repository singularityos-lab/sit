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

#include <sit/sittypes.h>
#include <sit/sitsortlistmodel.h>
#include <sit/sitselectionmodel.h>
#include <sit/sitsorter.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLUMN_VIEW         (sit_column_view_get_type ())
#define SIT_COLUMN_VIEW(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLUMN_VIEW, SitColumnView))
#define SIT_COLUMN_VIEW_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_COLUMN_VIEW, SitColumnViewClass))
#define SIT_IS_COLUMN_VIEW(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLUMN_VIEW))
#define SIT_IS_COLUMN_VIEW_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_COLUMN_VIEW))
#define SIT_COLUMN_VIEW_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_COLUMN_VIEW, SitColumnViewClass))


typedef struct _SitColumnView SitColumnView;
typedef struct _SitColumnViewClass SitColumnViewClass;
/* forward declaration */
typedef struct _SitColumnViewColumn SitColumnViewColumn;

GDK_AVAILABLE_IN_ALL
GType           sit_column_view_get_type                        (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_column_view_new                             (SitSelectionModel      *model);

GDK_AVAILABLE_IN_ALL
GListModel *    sit_column_view_get_columns                     (SitColumnView          *self);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_append_column                   (SitColumnView          *self,
                                                                 SitColumnViewColumn    *column);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_remove_column                   (SitColumnView          *self,
                                                                 SitColumnViewColumn    *column);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_insert_column                   (SitColumnView          *self,
                                                                 guint                   position,
                                                                 SitColumnViewColumn    *column);

GDK_AVAILABLE_IN_ALL
SitSelectionModel *
                sit_column_view_get_model                       (SitColumnView          *self);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_set_model                       (SitColumnView          *self,
                                                                 SitSelectionModel      *model);

GDK_AVAILABLE_IN_ALL
gboolean        sit_column_view_get_show_row_separators         (SitColumnView          *self);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_set_show_row_separators         (SitColumnView          *self,
                                                                 gboolean                show_row_separators);

GDK_AVAILABLE_IN_ALL
gboolean        sit_column_view_get_show_column_separators      (SitColumnView          *self);
GDK_AVAILABLE_IN_ALL
void            sit_column_view_set_show_column_separators      (SitColumnView          *self,
                                                                 gboolean                show_column_separators);

GDK_AVAILABLE_IN_ALL
SitSorter *     sit_column_view_get_sorter                      (SitColumnView          *self);

GDK_AVAILABLE_IN_ALL
void            sit_column_view_sort_by_column                  (SitColumnView          *self,
                                                                 SitColumnViewColumn    *column,
                                                                 SitSortType             direction);

GDK_AVAILABLE_IN_ALL
void            sit_column_view_set_single_click_activate       (SitColumnView          *self,
                                                                 gboolean                single_click_activate);
GDK_AVAILABLE_IN_ALL
gboolean        sit_column_view_get_single_click_activate       (SitColumnView          *self);

GDK_AVAILABLE_IN_ALL

void            sit_column_view_set_reorderable                 (SitColumnView          *self,
                                                                 gboolean                reorderable);
GDK_AVAILABLE_IN_ALL
gboolean        sit_column_view_get_reorderable                 (SitColumnView          *self);

GDK_AVAILABLE_IN_ALL
void            sit_column_view_set_enable_rubberband           (SitColumnView          *self,
                                                                 gboolean                enable_rubberband);
GDK_AVAILABLE_IN_ALL
gboolean        sit_column_view_get_enable_rubberband           (SitColumnView          *self);

GDK_AVAILABLE_IN_4_12
void            sit_column_view_set_tab_behavior                (SitColumnView          *self,
                                                                 SitListTabBehavior      tab_behavior);
GDK_AVAILABLE_IN_4_12
SitListTabBehavior
                sit_column_view_get_tab_behavior                (SitColumnView          *self);

GDK_AVAILABLE_IN_4_12
void            sit_column_view_set_row_factory                 (SitColumnView          *self,
                                                                 SitListItemFactory     *factory);
GDK_AVAILABLE_IN_4_12
SitListItemFactory *
                sit_column_view_get_row_factory                 (SitColumnView          *self);

GDK_AVAILABLE_IN_4_12
void            sit_column_view_set_header_factory              (SitColumnView          *self,
                                                                 SitListItemFactory     *factory);
GDK_AVAILABLE_IN_4_12
SitListItemFactory *
                sit_column_view_get_header_factory              (SitColumnView          *self);

GDK_AVAILABLE_IN_4_12
void            sit_column_view_scroll_to                       (SitColumnView          *self,
                                                                 guint                   pos,
                                                                 SitColumnViewColumn    *column,
                                                                 SitListScrollFlags      flags,
                                                                 SitScrollInfo          *scroll);

G_END_DECLS

