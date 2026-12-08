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

#include "sitlistbase.h"

#include "sitlistitemmanagerprivate.h"
#include "sitprivate.h"

struct _SitListBase
{
  SitWidget parent_instance;
};

struct _SitListBaseClass
{
  SitWidgetClass parent_class;

  SitListTile *        (* split)                                (SitListBase            *self,
                                                                 SitListTile            *tile,
                                                                 guint                   n_items);
  SitListItemBase *    (* create_list_widget)                   (SitListBase            *self);
  void                 (* prepare_section)                      (SitListBase            *self,
                                                                 SitListTile            *tile,
                                                                 guint                   position);
  SitListHeaderBase *  (* create_header_widget)                 (SitListBase            *self);

  gboolean             (* get_allocation)                       (SitListBase            *self,
                                                                 guint                   pos,
                                                                 SitRectangle           *area);
  gboolean             (* get_position_from_allocation)         (SitListBase            *self,
                                                                 int                     across,
                                                                 int                     along,
                                                                 guint                  *pos,
                                                                 cairo_rectangle_int_t  *area);
  SitBitset *          (* get_items_in_rect)                    (SitListBase            *self,
                                                                 const cairo_rectangle_int_t *rect);
  guint                (* move_focus_along)                     (SitListBase            *self,
                                                                 guint                   pos,
                                                                 int                     steps);
  guint                (* move_focus_across)                    (SitListBase            *self,
                                                                 guint                   pos,
                                                                 int                     steps);
};

SitOrientation         sit_list_base_get_orientation            (SitListBase            *self);
#define sit_list_base_get_opposite_orientation(self) OPPOSITE_ORIENTATION(sit_list_base_get_orientation(self))
void                   sit_list_base_get_border_spacing         (SitListBase            *self,
                                                                 int                    *xspacing,
                                                                 int                    *yspacing);
SitListItemManager *   sit_list_base_get_manager                (SitListBase            *self);
SitScrollablePolicy    sit_list_base_get_scroll_policy          (SitListBase            *self,
                                                                 SitOrientation          orientation);
guint                  sit_list_base_get_n_items                (SitListBase            *self);
SitSelectionModel *    sit_list_base_get_model                  (SitListBase            *self);
gboolean               sit_list_base_set_model                  (SitListBase            *self,
                                                                 SitSelectionModel      *model);

guint                  sit_list_base_get_anchor                 (SitListBase            *self);
void                   sit_list_base_set_anchor                 (SitListBase            *self,
                                                                 guint                   anchor_pos,
                                                                 double                  anchor_align_across,
                                                                 SitPackType             anchor_side_across,
                                                                 double                  anchor_align_along,
                                                                 SitPackType             anchor_side_along);
void                   sit_list_base_set_anchor_max_widgets     (SitListBase            *self,
                                                                 guint                   n_center,
                                                                 guint                   n_above_below);

void                   sit_list_base_set_enable_rubberband      (SitListBase            *self,
                                                                 gboolean                enable);
gboolean               sit_list_base_get_enable_rubberband      (SitListBase            *self);
void                   sit_list_base_set_tab_behavior           (SitListBase            *self,
                                                                 SitListTabBehavior      behavior);
SitListTabBehavior     sit_list_base_get_tab_behavior           (SitListBase            *self);


void                   sit_list_base_allocate                   (SitListBase            *self);

void                   sit_list_base_scroll_to                  (SitListBase            *self,
                                                                 guint                   pos,
                                                                 SitListScrollFlags      flags,
                                                                 SitScrollInfo          *scroll);
