/* sitcellview.h
 * Copyright (C) 2002, 2003  Kristian Rietveld <kris@gtk.org>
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

#include <sit/sitwidget.h>
#include <sit/deprecated/sitcellrenderer.h>
#include <sit/deprecated/sitcellarea.h>
#include <sit/deprecated/sitcellareacontext.h>
#include <sit/deprecated/sittreemodel.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_VIEW                (sit_cell_view_get_type ())
#define SIT_CELL_VIEW(obj)                (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_VIEW, SitCellView))
#define SIT_IS_CELL_VIEW(obj)             (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_VIEW))

typedef struct _SitCellView             SitCellView;

GDK_AVAILABLE_IN_ALL
GType             sit_cell_view_get_type                (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget        *sit_cell_view_new                     (void);
GDK_DEPRECATED_IN_4_10
SitWidget        *sit_cell_view_new_with_context        (SitCellArea        *area,
                                                         SitCellAreaContext *context);
GDK_DEPRECATED_IN_4_10
SitWidget        *sit_cell_view_new_with_text           (const char      *text);
GDK_DEPRECATED_IN_4_10
SitWidget        *sit_cell_view_new_with_markup         (const char      *markup);
GDK_DEPRECATED_IN_4_10
SitWidget        *sit_cell_view_new_with_texture        (GdkTexture      *texture);
GDK_DEPRECATED_IN_4_10
void              sit_cell_view_set_model               (SitCellView     *cell_view,
                                                         SitTreeModel    *model);
GDK_DEPRECATED_IN_4_10
SitTreeModel     *sit_cell_view_get_model               (SitCellView     *cell_view);
GDK_DEPRECATED_IN_4_10
void              sit_cell_view_set_displayed_row       (SitCellView     *cell_view,
                                                         SitTreePath     *path);
GDK_DEPRECATED_IN_4_10
SitTreePath      *sit_cell_view_get_displayed_row       (SitCellView     *cell_view);
GDK_DEPRECATED_IN_4_10
gboolean          sit_cell_view_get_draw_sensitive      (SitCellView     *cell_view);
GDK_DEPRECATED_IN_4_10
void              sit_cell_view_set_draw_sensitive      (SitCellView     *cell_view,
                                                         gboolean         draw_sensitive);
GDK_DEPRECATED_IN_4_10
gboolean          sit_cell_view_get_fit_model           (SitCellView     *cell_view);
GDK_DEPRECATED_IN_4_10
void              sit_cell_view_set_fit_model           (SitCellView     *cell_view,
                                                         gboolean         fit_model);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellView, g_object_unref)

G_END_DECLS

