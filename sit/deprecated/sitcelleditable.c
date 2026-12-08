/* sitcelleditable.c
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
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

/**
 * SitCellEditable:
 *
 * Interface for widgets that can be used for editing cells
 *
 * The `SitCellEditable` interface must be implemented for widgets to be usable
 * to edit the contents of a `SitTreeView` cell. It provides a way to specify how
 * temporary widgets should be configured for editing, get the new value, etc.
 *
 * Deprecated: 4.10: List views use widgets for displaying their
 *   contents. See [iface@Sit.Editable] for editable text widgets
 */

#include "config.h"
#include "sitcelleditable.h"
#include "sitmarshalers.h"
#include "sitprivate.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef SitCellEditableIface SitCellEditableInterface;
G_DEFINE_INTERFACE(SitCellEditable, sit_cell_editable, SIT_TYPE_WIDGET)

static void
sit_cell_editable_default_init (SitCellEditableInterface *iface)
{
  /**
   * SitCellEditable:editing-canceled:
   *
   * Indicates whether editing on the cell has been canceled.
   */
  g_object_interface_install_property (iface,
                                       g_param_spec_boolean ("editing-canceled", NULL, NULL,
                                       FALSE,
                                       SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitCellEditable::editing-done:
   * @cell_editable: the object on which the signal was emitted
   *
   * This signal is a sign for the cell renderer to update its
   * value from the @cell_editable.
   *
   * Implementations of `SitCellEditable` are responsible for
   * emitting this signal when they are done editing, e.g.
   * `SitEntry` emits this signal when the user presses Enter. Typical things to
   * do in a handler for ::editing-done are to capture the edited value,
   * disconnect the @cell_editable from signals on the `SitCellRenderer`, etc.
   *
   * sit_cell_editable_editing_done() is a convenience method
   * for emitting `SitCellEditable::editing-done`.
   */
  g_signal_new (I_("editing-done"),
                SIT_TYPE_CELL_EDITABLE,
                G_SIGNAL_RUN_LAST,
                G_STRUCT_OFFSET (SitCellEditableIface, editing_done),
                NULL, NULL,
                NULL,
                G_TYPE_NONE, 0);

  /**
   * SitCellEditable::remove-widget:
   * @cell_editable: the object on which the signal was emitted
   *
   * This signal is meant to indicate that the cell is finished
   * editing, and the @cell_editable widget is being removed and may
   * subsequently be destroyed.
   *
   * Implementations of `SitCellEditable` are responsible for
   * emitting this signal when they are done editing. It must
   * be emitted after the `SitCellEditable::editing-done` signal,
   * to give the cell renderer a chance to update the cell's value
   * before the widget is removed.
   *
   * sit_cell_editable_remove_widget() is a convenience method
   * for emitting `SitCellEditable::remove-widget`.
   */
  g_signal_new (I_("remove-widget"),
                SIT_TYPE_CELL_EDITABLE,
                G_SIGNAL_RUN_LAST,
                G_STRUCT_OFFSET (SitCellEditableIface, remove_widget),
                NULL, NULL,
                NULL,
                G_TYPE_NONE, 0);
}

/**
 * sit_cell_editable_start_editing:
 * @cell_editable: A `SitCellEditable`
 * @event: (nullable): The `SitEvent` that began the editing process, or
 *   %NULL if editing was initiated programmatically
 *
 * Begins editing on a @cell_editable.
 *
 * The `SitCellRenderer` for the cell creates and returns a `SitCellEditable` from
 * sit_cell_renderer_start_editing(), configured for the `SitCellRenderer` type.
 *
 * sit_cell_editable_start_editing() can then set up @cell_editable suitably for
 * editing a cell, e.g. making the Esc key emit `SitCellEditable::editing-done`.
 *
 * Note that the @cell_editable is created on-demand for the current edit; its
 * lifetime is temporary and does not persist across other edits and/or cells.
 **/
void
sit_cell_editable_start_editing (SitCellEditable *cell_editable,
				 SitEvent        *event)
{
  g_return_if_fail (SIT_IS_CELL_EDITABLE (cell_editable));

  (* SIT_CELL_EDITABLE_GET_IFACE (cell_editable)->start_editing) (cell_editable, event);
}

/**
 * sit_cell_editable_editing_done:
 * @cell_editable: A `SitCellEditable`
 *
 * Emits the `SitCellEditable::editing-done` signal.
 *
 * Deprecated: 4.10
 */
void
sit_cell_editable_editing_done (SitCellEditable *cell_editable)
{
  g_return_if_fail (SIT_IS_CELL_EDITABLE (cell_editable));

  g_signal_emit_by_name (cell_editable, "editing-done");
}

/**
 * sit_cell_editable_remove_widget:
 * @cell_editable: A `SitCellEditable`
 *
 * Emits the `SitCellEditable::remove-widget` signal.
 *
 * Deprecated: 4.10
 **/
void
sit_cell_editable_remove_widget (SitCellEditable *cell_editable)
{
  g_return_if_fail (SIT_IS_CELL_EDITABLE (cell_editable));

  g_signal_emit_by_name (cell_editable, "remove-widget");
}
