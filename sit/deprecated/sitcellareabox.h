/* sitcellareabox.h
 *
 * Copyright (C) 2010 Openismus GmbH
 *
 * Authors:
 *      Tristan Van Berkom <tristanvb@openismus.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitcellarea.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_AREA_BOX            (sit_cell_area_box_get_type ())
#define SIT_CELL_AREA_BOX(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_AREA_BOX, SitCellAreaBox))
#define SIT_IS_CELL_AREA_BOX(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_AREA_BOX))

typedef struct _SitCellAreaBox              SitCellAreaBox;

SIT_AVAILABLE_IN_ALL
GType        sit_cell_area_box_get_type    (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
SitCellArea *sit_cell_area_box_new         (void);
SIT_DEPRECATED_IN_4_10
void         sit_cell_area_box_pack_start  (SitCellAreaBox  *box,
                                            SitCellRenderer *renderer,
                                            gboolean         expand,
                                            gboolean         align,
                                            gboolean         fixed);
SIT_DEPRECATED_IN_4_10
void         sit_cell_area_box_pack_end    (SitCellAreaBox  *box,
                                            SitCellRenderer *renderer,
                                            gboolean         expand,
                                            gboolean         align,
                                            gboolean         fixed);
SIT_DEPRECATED_IN_4_10
int          sit_cell_area_box_get_spacing (SitCellAreaBox  *box);
SIT_DEPRECATED_IN_4_10
void         sit_cell_area_box_set_spacing (SitCellAreaBox  *box,
                                            int              spacing);

/* Private interaction with SitCellAreaBoxContext */
gboolean    _sit_cell_area_box_group_visible (SitCellAreaBox  *box,
                                              int              group_idx);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellAreaBox, g_object_unref)

G_END_DECLS

