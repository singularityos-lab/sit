/* sitplacesviewrow.h
 *
 * Copyright (C) 2015 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include "sitwidget.h"
#include "sitsizegroup.h"
#include "sitlistbox.h"

G_BEGIN_DECLS

#define SIT_TYPE_PLACES_VIEW_ROW (sit_places_view_row_get_type())

G_DECLARE_FINAL_TYPE (SitPlacesViewRow, sit_places_view_row, SIT, PLACES_VIEW_ROW, SitListBoxRow)

SitWidget*         sit_places_view_row_new                       (GVolume            *volume,
                                                                  GMount             *mount);

SitWidget*         sit_places_view_row_get_eject_button          (SitPlacesViewRow   *row);

GMount*            sit_places_view_row_get_mount                 (SitPlacesViewRow   *row);

GVolume*           sit_places_view_row_get_volume                (SitPlacesViewRow   *row);

GFile*             sit_places_view_row_get_file                  (SitPlacesViewRow   *row);

void               sit_places_view_row_set_busy                  (SitPlacesViewRow   *row,
                                                                  gboolean            is_busy);

gboolean           sit_places_view_row_get_is_network            (SitPlacesViewRow   *row);

void               sit_places_view_row_set_is_network            (SitPlacesViewRow   *row,
                                                                  gboolean            is_network);

void               sit_places_view_row_set_path_size_group       (SitPlacesViewRow   *row,
                                                                  SitSizeGroup       *group);

void               sit_places_view_row_set_space_size_group      (SitPlacesViewRow   *row,
                                                                  SitSizeGroup       *group);

G_END_DECLS

