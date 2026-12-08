/* siticonview.h
 * Copyright (C) 2002, 2004  Anders Carlsson <andersca@gnome.org>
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
#include <sit/sittooltip.h>
#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sitcellrenderer.h>
#include <sit/deprecated/sitcellarea.h>

G_BEGIN_DECLS

#define SIT_TYPE_ICON_VIEW            (sit_icon_view_get_type ())
#define SIT_ICON_VIEW(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ICON_VIEW, SitIconView))
#define SIT_IS_ICON_VIEW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ICON_VIEW))

typedef struct _SitIconView           SitIconView;

/**
 * SitIconViewForeachFunc:
 * @icon_view: a `SitIconView`
 * @path: The `SitTreePath` of a selected row
 * @data: (closure): user data
 *
 * A function used by sit_icon_view_selected_foreach() to map all
 * selected rows.
 *
 * It will be called on every selected row in the view.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef void (* SitIconViewForeachFunc)     (SitIconView      *icon_view,
                                             SitTreePath      *path,
                                             gpointer          data);

/**
 * SitIconViewDropPosition:
 * @SIT_ICON_VIEW_NO_DROP: no drop possible
 * @SIT_ICON_VIEW_DROP_INTO: dropped item replaces the item
 * @SIT_ICON_VIEW_DROP_LEFT: dropped item is inserted to the left
 * @SIT_ICON_VIEW_DROP_RIGHT: dropped item is inserted to the right
 * @SIT_ICON_VIEW_DROP_ABOVE: dropped item is inserted above
 * @SIT_ICON_VIEW_DROP_BELOW: dropped item is inserted below
 *
 * An enum for determining where a dropped item goes.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_ICON_VIEW_NO_DROP,
  SIT_ICON_VIEW_DROP_INTO,
  SIT_ICON_VIEW_DROP_LEFT,
  SIT_ICON_VIEW_DROP_RIGHT,
  SIT_ICON_VIEW_DROP_ABOVE,
  SIT_ICON_VIEW_DROP_BELOW
} SitIconViewDropPosition;

GDK_AVAILABLE_IN_ALL
GType          sit_icon_view_get_type          (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitWidget *    sit_icon_view_new               (void);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitWidget *    sit_icon_view_new_with_area     (SitCellArea    *area);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitWidget *    sit_icon_view_new_with_model    (SitTreeModel   *model);

GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_model         (SitIconView    *icon_view,
                                                SitTreeModel   *model);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitTreeModel * sit_icon_view_get_model         (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_text_column   (SitIconView    *icon_view,
                                                int             column);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_text_column   (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_markup_column (SitIconView    *icon_view,
                                                int             column);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_markup_column (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_texture_column (SitIconView    *icon_view,
                                                int             column);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_texture_column (SitIconView    *icon_view);

GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_item_orientation (SitIconView    *icon_view,
                                                   SitOrientation  orientation);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitOrientation sit_icon_view_get_item_orientation (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_columns       (SitIconView    *icon_view,
                                                int             columns);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_columns       (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_item_width    (SitIconView    *icon_view,
                                                int             item_width);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_item_width    (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_spacing       (SitIconView    *icon_view,
                                                int             spacing);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_spacing       (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_row_spacing   (SitIconView    *icon_view,
                                                int             row_spacing);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_row_spacing   (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_column_spacing (SitIconView    *icon_view,
                                                int             column_spacing);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_column_spacing (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_margin        (SitIconView    *icon_view,
                                                int             margin);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_margin        (SitIconView    *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_item_padding  (SitIconView    *icon_view,
                                                int             item_padding);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int            sit_icon_view_get_item_padding  (SitIconView    *icon_view);

GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitTreePath *  sit_icon_view_get_path_at_pos   (SitIconView     *icon_view,
                                                int              x,
                                                int              y);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean       sit_icon_view_get_item_at_pos   (SitIconView     *icon_view,
                                                int               x,
                                                int               y,
                                                SitTreePath     **path,
                                                SitCellRenderer **cell);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean       sit_icon_view_get_visible_range (SitIconView      *icon_view,
                                                SitTreePath     **start_path,
                                                SitTreePath     **end_path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_activate_on_single_click (SitIconView  *icon_view,
                                                           gboolean      single);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean       sit_icon_view_get_activate_on_single_click (SitIconView  *icon_view);

GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_selected_foreach   (SitIconView            *icon_view,
                                                 SitIconViewForeachFunc  func,
                                                 gpointer                data);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void           sit_icon_view_set_selection_mode (SitIconView            *icon_view,
                                                 SitSelectionMode        mode);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
SitSelectionMode sit_icon_view_get_selection_mode (SitIconView            *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_select_path        (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_unselect_path      (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean         sit_icon_view_path_is_selected   (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int              sit_icon_view_get_item_row       (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int              sit_icon_view_get_item_column    (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
GList           *sit_icon_view_get_selected_items (SitIconView            *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_select_all         (SitIconView            *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_unselect_all       (SitIconView            *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_item_activated     (SitIconView            *icon_view,
                                                   SitTreePath            *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_set_cursor         (SitIconView            *icon_view,
                                                   SitTreePath            *path,
                                                   SitCellRenderer        *cell,
                                                   gboolean                start_editing);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean         sit_icon_view_get_cursor         (SitIconView            *icon_view,
                                                   SitTreePath           **path,
                                                   SitCellRenderer       **cell);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void             sit_icon_view_scroll_to_path     (SitIconView            *icon_view,
                                                   SitTreePath            *path,
                                                   gboolean                use_align,
                                                   float                   row_align,
                                                   float                   col_align);

/* Drag-and-Drop support */
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_enable_model_drag_source (SitIconView              *icon_view,
                                                               GdkModifierType           start_button_mask,
                                                               GdkContentFormats        *formats,
                                                               GdkDragAction             actions);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_enable_model_drag_dest   (SitIconView              *icon_view,
                                                               GdkContentFormats        *formats,
                                                               GdkDragAction             actions);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_unset_model_drag_source  (SitIconView              *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_unset_model_drag_dest    (SitIconView              *icon_view);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_set_reorderable          (SitIconView              *icon_view,
                                                               gboolean                  reorderable);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean               sit_icon_view_get_reorderable          (SitIconView              *icon_view);


/* These are useful to implement your own custom stuff. */
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_set_drag_dest_item       (SitIconView              *icon_view,
                                                               SitTreePath              *path,
                                                               SitIconViewDropPosition   pos);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void                   sit_icon_view_get_drag_dest_item       (SitIconView              *icon_view,
                                                               SitTreePath             **path,
                                                               SitIconViewDropPosition  *pos);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean               sit_icon_view_get_dest_item_at_pos     (SitIconView              *icon_view,
                                                               int                       drag_x,
                                                               int                       drag_y,
                                                               SitTreePath             **path,
                                                               SitIconViewDropPosition  *pos);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
GdkPaintable          *sit_icon_view_create_drag_icon         (SitIconView              *icon_view,
                                                               SitTreePath              *path);

GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean sit_icon_view_get_cell_rect                          (SitIconView     *icon_view,
                                                               SitTreePath     *path,
                                                               SitCellRenderer *cell,
                                                               GdkRectangle    *rect);


GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void    sit_icon_view_set_tooltip_item                        (SitIconView     *icon_view,
                                                               SitTooltip      *tooltip,
                                                               SitTreePath     *path);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void    sit_icon_view_set_tooltip_cell                        (SitIconView     *icon_view,
                                                               SitTooltip      *tooltip,
                                                               SitTreePath     *path,
                                                               SitCellRenderer *cell);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
gboolean sit_icon_view_get_tooltip_context                    (SitIconView       *icon_view,
                                                               int                x,
                                                               int                y,
                                                               gboolean           keyboard_tip,
                                                               SitTreeModel     **model,
                                                               SitTreePath      **path,
                                                               SitTreeIter       *iter);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
void     sit_icon_view_set_tooltip_column                     (SitIconView       *icon_view,
                                                               int                column);
GDK_DEPRECATED_IN_4_10_FOR(SitGridView)
int      sit_icon_view_get_tooltip_column                     (SitIconView       *icon_view);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitIconView, g_object_unref)

G_END_DECLS
