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

#include <sit/sitlistbase.h>

G_BEGIN_DECLS

#define SIT_TYPE_GRID_VIEW         (sit_grid_view_get_type ())
#define SIT_GRID_VIEW(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_GRID_VIEW, SitGridView))
#define SIT_GRID_VIEW_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_GRID_VIEW, SitGridViewClass))
#define SIT_IS_GRID_VIEW(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_GRID_VIEW))
#define SIT_IS_GRID_VIEW_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_GRID_VIEW))
#define SIT_GRID_VIEW_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_GRID_VIEW, SitGridViewClass))

typedef struct _SitGridView SitGridView;
typedef struct _SitGridViewClass SitGridViewClass;

SIT_AVAILABLE_IN_ALL
GType           sit_grid_view_get_type                          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_grid_view_new                               (SitSelectionModel      *model,
                                                                 SitListItemFactory     *factory);

SIT_AVAILABLE_IN_ALL
SitSelectionModel *
                sit_grid_view_get_model                         (SitGridView            *self);
SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_model                         (SitGridView            *self,
                                                                 SitSelectionModel      *model);
SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_factory                       (SitGridView            *self,
                                                                 SitListItemFactory     *factory);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *
                sit_grid_view_get_factory                       (SitGridView            *self);
SIT_AVAILABLE_IN_ALL
guint           sit_grid_view_get_min_columns                   (SitGridView            *self);
SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_min_columns                   (SitGridView            *self,
                                                                 guint                   min_columns);
SIT_AVAILABLE_IN_ALL
guint           sit_grid_view_get_max_columns                   (SitGridView            *self);
SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_max_columns                   (SitGridView            *self,
                                                                 guint                   max_columns);
SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_enable_rubberband             (SitGridView            *self,
                                                                 gboolean                enable_rubberband);
SIT_AVAILABLE_IN_ALL
gboolean        sit_grid_view_get_enable_rubberband             (SitGridView            *self);

SIT_AVAILABLE_IN_4_12
void            sit_grid_view_set_tab_behavior                  (SitGridView            *self,
                                                                 SitListTabBehavior      tab_behavior);
SIT_AVAILABLE_IN_4_12
SitListTabBehavior
                sit_grid_view_get_tab_behavior                  (SitGridView            *self);

SIT_AVAILABLE_IN_ALL
void            sit_grid_view_set_single_click_activate         (SitGridView            *self,
                                                                 gboolean                single_click_activate);
SIT_AVAILABLE_IN_ALL
gboolean        sit_grid_view_get_single_click_activate         (SitGridView            *self);

SIT_AVAILABLE_IN_4_12
void            sit_grid_view_scroll_to                         (SitGridView            *self,
                                                                 guint                   pos,
                                                                 SitListScrollFlags      flags,
                                                                 SitScrollInfo          *scroll);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGridView, g_object_unref)

G_END_DECLS

