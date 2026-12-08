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

#include <sit/sitlistbase.h>

G_BEGIN_DECLS

#define SIT_TYPE_LIST_VIEW         (sit_list_view_get_type ())
#define SIT_LIST_VIEW(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_VIEW, SitListView))
#define SIT_LIST_VIEW_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_VIEW, SitListViewClass))
#define SIT_IS_LIST_VIEW(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_VIEW))
#define SIT_IS_LIST_VIEW_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_VIEW))
#define SIT_LIST_VIEW_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_VIEW, SitListViewClass))

typedef struct _SitListView SitListView;
typedef struct _SitListViewClass SitListViewClass;

SIT_AVAILABLE_IN_ALL
GType           sit_list_view_get_type                          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_list_view_new                               (SitSelectionModel      *model,
                                                                 SitListItemFactory     *factory);

SIT_AVAILABLE_IN_ALL
SitSelectionModel *
                sit_list_view_get_model                         (SitListView            *self);
SIT_AVAILABLE_IN_ALL
void            sit_list_view_set_model                         (SitListView            *self,
                                                                 SitSelectionModel      *model);
SIT_AVAILABLE_IN_ALL
void            sit_list_view_set_factory                       (SitListView            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *
                sit_list_view_get_factory                       (SitListView            *self);

SIT_AVAILABLE_IN_4_12
void            sit_list_view_set_header_factory                (SitListView            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_4_12
SitListItemFactory *
                sit_list_view_get_header_factory                (SitListView            *self);

SIT_AVAILABLE_IN_ALL
void            sit_list_view_set_show_separators               (SitListView            *self,
                                                                 gboolean                show_separators);
SIT_AVAILABLE_IN_ALL
gboolean        sit_list_view_get_show_separators               (SitListView            *self);

SIT_AVAILABLE_IN_ALL
void            sit_list_view_set_single_click_activate         (SitListView            *self,
                                                                 gboolean                single_click_activate);
SIT_AVAILABLE_IN_ALL
gboolean        sit_list_view_get_single_click_activate         (SitListView            *self);

SIT_AVAILABLE_IN_ALL
void            sit_list_view_set_enable_rubberband             (SitListView            *self,
                                                                 gboolean                enable_rubberband);
SIT_AVAILABLE_IN_ALL
gboolean        sit_list_view_get_enable_rubberband             (SitListView            *self);

SIT_AVAILABLE_IN_4_12
void            sit_list_view_set_tab_behavior                  (SitListView            *self,
                                                                 SitListTabBehavior      tab_behavior);
SIT_AVAILABLE_IN_4_12
SitListTabBehavior
                sit_list_view_get_tab_behavior                  (SitListView            *self);

SIT_AVAILABLE_IN_4_12
void            sit_list_view_scroll_to                         (SitListView            *self,
                                                                 guint                   pos,
                                                                 SitListScrollFlags      flags,
                                                                 SitScrollInfo          *scroll);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitListView, g_object_unref)

G_END_DECLS

