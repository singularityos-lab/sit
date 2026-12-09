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

#include "sit/deprecated/siticonview.h"
#include "sit/sitcssnodeprivate.h"
#include "sit/siteventcontrollermotion.h"
#include "sit/sitdragsource.h"
#include "sit/sitdroptargetasync.h"
#include "sit/sitgestureclick.h"

#pragma once

typedef struct _SitIconViewItem SitIconViewItem;
struct _SitIconViewItem
{
  SitRectangle cell_area;

  int index;

  int row, col;

  guint selected : 1;
  guint selected_before_rubberbanding : 1;

};

typedef struct _SitIconViewClass      SitIconViewClass;
typedef struct _SitIconViewPrivate    SitIconViewPrivate;

struct _SitIconView
{
  SitWidget parent;

  SitIconViewPrivate *priv;
};

struct _SitIconViewClass
{
  SitWidgetClass parent_class;

  void    (* item_activated)         (SitIconView      *icon_view,
                                      SitTreePath      *path);
  void    (* selection_changed)      (SitIconView      *icon_view);

  void    (* select_all)             (SitIconView      *icon_view);
  void    (* unselect_all)           (SitIconView      *icon_view);
  void    (* select_cursor_item)     (SitIconView      *icon_view);
  void    (* toggle_cursor_item)     (SitIconView      *icon_view);
  gboolean (* move_cursor)           (SitIconView      *icon_view,
                                      SitMovementStep   step,
                                      int               count,
                                      gboolean          extend,
                                      gboolean          modify);
  gboolean (* activate_cursor_item)  (SitIconView      *icon_view);
};

struct _SitIconViewPrivate
{
  SitCellArea        *cell_area;
  SitCellAreaContext *cell_area_context;

  gulong              add_editable_id;
  gulong              remove_editable_id;
  gulong              context_changed_id;

  GPtrArray          *row_contexts;

  int width, height;
  double mouse_x;
  double mouse_y;

  SitSelectionMode selection_mode;

  GList *children;

  SitTreeModel *model;

  GList *items;

  SitEventController *key_controller;

  SitAdjustment *hadjustment;
  SitAdjustment *vadjustment;

  int rubberband_x1, rubberband_y1;
  int rubberband_x2, rubberband_y2;
  SitDevice *rubberband_device;
  SitCssNode *rubberband_node;

  guint scroll_timeout_id;
  int scroll_value_diff;
  int event_last_x, event_last_y;

  SitIconViewItem *anchor_item;
  SitIconViewItem *cursor_item;

  SitIconViewItem *last_single_clicked;
  SitIconViewItem *last_prelight;

  SitOrientation item_orientation;

  int columns;
  int item_width;
  int spacing;
  int row_spacing;
  int column_spacing;
  int margin;
  int item_padding;

  int text_column;
  int markup_column;
  int texture_column;
  int tooltip_column;

  SitCellRenderer *image_cell;
  SitCellRenderer *text_cell;

  /* Drag-and-drop. */
  SitModifierType start_button_mask;
  int pressed_button;
  double press_start_x;
  double press_start_y;

  SitContentFormats *source_formats;
  SitDropTargetAsync *dest;
  SitCssNode *dndnode;

  SitDragOperation *drag;

  SitDragAction source_actions;
  SitDragAction dest_actions;

  SitTreeRowReference *source_item;
  SitTreeRowReference *dest_item;
  SitIconViewDropPosition dest_pos;

  /* scroll to */
  SitTreeRowReference *scroll_to_path;
  float scroll_to_row_align;
  float scroll_to_col_align;
  guint scroll_to_use_align : 1;

  guint source_set : 1;
  guint dest_set : 1;
  guint reorderable : 1;
  guint empty_view_drop :1;
  guint activate_on_single_click : 1;

  guint modify_selection_pressed : 1;
  guint extend_selection_pressed : 1;

  guint draw_focus : 1;

  /* SitScrollablePolicy needs to be checked when
   * driving the scrollable adjustment values */
  guint hscroll_policy : 1;
  guint vscroll_policy : 1;

  guint doing_rubberband : 1;

};

void                 _sit_icon_view_set_cell_data                  (SitIconView            *icon_view,
                                                                    SitIconViewItem        *item);
void                 _sit_icon_view_set_cursor_item                (SitIconView            *icon_view,
                                                                    SitIconViewItem        *item,
                                                                    SitCellRenderer        *cursor_cell);
SitIconViewItem *    _sit_icon_view_get_item_at_coords             (SitIconView            *icon_view,
                                                                    int                     x,
                                                                    int                     y,
                                                                    gboolean                only_in_cell,
                                                                    SitCellRenderer       **cell_at_pos);
void                 _sit_icon_view_select_item                    (SitIconView            *icon_view,
                                                                    SitIconViewItem        *item);
void                 _sit_icon_view_unselect_item                  (SitIconView            *icon_view,
                                                                    SitIconViewItem        *item);

G_END_DECLS

