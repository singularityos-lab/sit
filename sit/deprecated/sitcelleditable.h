/* sitcelleditable.h
 * Copyright (C) 2001  Red Hat, Inc.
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

G_BEGIN_DECLS

#define SIT_TYPE_CELL_EDITABLE            (sit_cell_editable_get_type ())
#define SIT_CELL_EDITABLE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_EDITABLE, SitCellEditable))
#define SIT_IS_CELL_EDITABLE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_EDITABLE))
#define SIT_CELL_EDITABLE_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_CELL_EDITABLE, SitCellEditableIface))

typedef struct _SitCellEditable      SitCellEditable; /* Dummy typedef */
typedef struct _SitCellEditableIface SitCellEditableIface;

/**
 * SitCellEditableIface:
 * @editing_done: Signal is a sign for the cell renderer to update its
 *    value from the cell_editable.
 * @remove_widget: Signal is meant to indicate that the cell is
 *    finished editing, and the widget may now be destroyed.
 * @start_editing: Begins editing on a cell_editable.
 */
struct _SitCellEditableIface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /* signals */
  void (* editing_done)  (SitCellEditable *cell_editable);
  void (* remove_widget) (SitCellEditable *cell_editable);

  /* virtual table */
  void (* start_editing) (SitCellEditable *cell_editable,
			  GdkEvent        *event);
};


GDK_AVAILABLE_IN_ALL
GType sit_cell_editable_get_type      (void) G_GNUC_CONST;

GDK_DEPRECATED_IN_4_10
void  sit_cell_editable_start_editing (SitCellEditable *cell_editable,
				       GdkEvent        *event);
GDK_DEPRECATED_IN_4_10
void  sit_cell_editable_editing_done  (SitCellEditable *cell_editable);
GDK_DEPRECATED_IN_4_10
void  sit_cell_editable_remove_widget (SitCellEditable *cell_editable);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellEditable, g_object_unref)

G_END_DECLS

