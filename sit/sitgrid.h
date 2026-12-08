/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Red Hat, Inc.
 * Author: Matthias Clasen
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_GRID                   (sit_grid_get_type ())
#define SIT_GRID(obj)                   (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_GRID, SitGrid))
#define SIT_GRID_CLASS(klass)           (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_GRID, SitGridClass))
#define SIT_IS_GRID(obj)                (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_GRID))
#define SIT_IS_GRID_CLASS(klass)        (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_GRID))
#define SIT_GRID_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GRID, SitGridClass))


typedef struct _SitGrid              SitGrid;
typedef struct _SitGridClass         SitGridClass;

struct _SitGrid
{
  /*< private >*/
  SitWidget parent_instance;
};

/**
 * SitGridClass:
 * @parent_class: The parent class.
 */
struct _SitGridClass
{
  SitWidgetClass parent_class;

  /*< private >*/

  gpointer padding[8];
};

SIT_AVAILABLE_IN_ALL
GType      sit_grid_get_type               (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget* sit_grid_new                    (void);
SIT_AVAILABLE_IN_ALL
void       sit_grid_attach                 (SitGrid         *grid,
                                            SitWidget       *child,
                                            int              column,
                                            int              row,
                                            int              width,
                                            int              height);
SIT_AVAILABLE_IN_ALL
void       sit_grid_attach_next_to         (SitGrid         *grid,
                                            SitWidget       *child,
                                            SitWidget       *sibling,
                                            SitPositionType  side,
                                            int              width,
                                            int              height);
SIT_AVAILABLE_IN_ALL
SitWidget *sit_grid_get_child_at           (SitGrid         *grid,
                                            int              column,
                                            int              row);
SIT_AVAILABLE_IN_ALL
void       sit_grid_remove                 (SitGrid         *grid,
                                            SitWidget       *child);

SIT_AVAILABLE_IN_ALL
void       sit_grid_insert_row             (SitGrid         *grid,
                                            int              position);
SIT_AVAILABLE_IN_ALL
void       sit_grid_insert_column          (SitGrid         *grid,
                                            int              position);
SIT_AVAILABLE_IN_ALL
void       sit_grid_remove_row             (SitGrid         *grid,
                                            int              position);
SIT_AVAILABLE_IN_ALL
void       sit_grid_remove_column          (SitGrid         *grid,
                                            int              position);
SIT_AVAILABLE_IN_ALL
void       sit_grid_insert_next_to         (SitGrid         *grid,
                                            SitWidget       *sibling,
                                            SitPositionType  side);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_row_homogeneous    (SitGrid         *grid,
                                            gboolean         homogeneous);
SIT_AVAILABLE_IN_ALL
gboolean   sit_grid_get_row_homogeneous    (SitGrid         *grid);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_row_spacing        (SitGrid         *grid,
                                            guint            spacing);
SIT_AVAILABLE_IN_ALL
guint      sit_grid_get_row_spacing        (SitGrid         *grid);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_column_homogeneous (SitGrid         *grid,
                                            gboolean         homogeneous);
SIT_AVAILABLE_IN_ALL
gboolean   sit_grid_get_column_homogeneous (SitGrid         *grid);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_column_spacing     (SitGrid         *grid,
                                            guint            spacing);
SIT_AVAILABLE_IN_ALL
guint      sit_grid_get_column_spacing     (SitGrid         *grid);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_row_baseline_position (SitGrid      *grid,
                                               int           row,
                                               SitBaselinePosition pos);
SIT_AVAILABLE_IN_ALL
SitBaselinePosition sit_grid_get_row_baseline_position (SitGrid      *grid,
                                                        int           row);
SIT_AVAILABLE_IN_ALL
void       sit_grid_set_baseline_row       (SitGrid         *grid,
                                            int              row);
SIT_AVAILABLE_IN_ALL
int        sit_grid_get_baseline_row       (SitGrid         *grid);

SIT_AVAILABLE_IN_ALL
void       sit_grid_query_child            (SitGrid         *grid,
                                            SitWidget       *child,
                                            int             *column,
                                            int             *row,
                                            int             *width,
                                            int             *height);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitGrid, g_object_unref)

G_END_DECLS

