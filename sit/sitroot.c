/*
 * Copyright © 2018 Benjamin Otte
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

#include "config.h"

#include "sitrootprivate.h"
#include "sitnative.h"
#include "sitnativeprivate.h"
#include "sitcssnodeprivate.h"
#include "sitwidgetprivate.h"
#include "gdk/gdkprivate.h"
#include "sitprivate.h"

#include "sitshortcutmanager.h"

/**
 * SitRoot:
 *
 * An interface for widgets that can act as the root of a widget hierarchy.
 *
 * The root widget takes care of providing the connection to the windowing
 * system and manages layout, drawing and event delivery for its widget
 * hierarchy.
 *
 * The obvious example of a `SitRoot` is `SitWindow`.
 *
 * To get the display to which a `SitRoot` belongs, use
 * [method@Sit.Root.get_display].
 *
 * `SitRoot` also maintains the location of keyboard focus inside its widget
 * hierarchy, with [method@Sit.Root.set_focus] and [method@Sit.Root.get_focus].
 */

G_DEFINE_INTERFACE_WITH_CODE (SitRoot, sit_root, SIT_TYPE_WIDGET,
                              g_type_interface_add_prerequisite (g_define_type_id, SIT_TYPE_NATIVE))

static GdkDisplay *
sit_root_default_get_display (SitRoot *self)
{
  return gdk_display_get_default ();
}


static SitConstraintSolver *
sit_root_default_get_constraint_solver (SitRoot *self)
{
  return NULL;
}

static SitWidget *
sit_root_default_get_focus (SitRoot *self)
{
  return NULL;
}

static void
sit_root_default_set_focus (SitRoot   *self,
                            SitWidget *focus)
{
}

static void
sit_root_default_init (SitRootInterface *iface)
{
  iface->get_display = sit_root_default_get_display;
  iface->get_constraint_solver = sit_root_default_get_constraint_solver;
  iface->get_focus = sit_root_default_get_focus;
  iface->set_focus = sit_root_default_set_focus;
}

/**
 * sit_root_get_display:
 * @self: a `SitRoot`
 *
 * Returns the display that this `SitRoot` is on.
 *
 * Returns: (transfer none): the display of @root
 */
GdkDisplay *
sit_root_get_display (SitRoot *self)
{
  SitRootInterface *iface;

  g_return_val_if_fail (SIT_IS_ROOT (self), NULL);

  iface = SIT_ROOT_GET_IFACE (self);
  return iface->get_display (self);
}

SitConstraintSolver *
sit_root_get_constraint_solver (SitRoot *self)
{
  SitRootInterface *iface;

  g_return_val_if_fail (SIT_IS_ROOT (self), NULL);

  iface = SIT_ROOT_GET_IFACE (self);
  return iface->get_constraint_solver (self);
}

/**
 * sit_root_set_focus:
 * @self: a `SitRoot`
 * @focus: (nullable): widget to be the new focus widget, or %NULL
 *    to unset the focus widget
 *
 * If @focus is not the current focus widget, and is focusable, sets
 * it as the focus widget for the root.
 *
 * If @focus is %NULL, unsets the focus widget for the root.
 *
 * To set the focus to a particular widget in the root, it is usually
 * more convenient to use [method@Sit.Widget.grab_focus] instead of
 * this function.
 */
void
sit_root_set_focus (SitRoot   *self,
                    SitWidget *focus)
{
  g_return_if_fail (SIT_IS_ROOT (self));
  g_return_if_fail (focus == NULL || SIT_IS_WIDGET (focus));

  SIT_ROOT_GET_IFACE (self)->set_focus (self, focus);
}

/**
 * sit_root_get_focus:
 * @self: a `SitRoot`
 *
 * Retrieves the current focused widget within the root.
 *
 * Note that this is the widget that would have the focus
 * if the root is active; if the root is not focused then
 * `sit_widget_has_focus (widget)` will be %FALSE for the
 * widget.
 *
 * Returns: (nullable) (transfer none): the currently focused widget
 */
SitWidget *
sit_root_get_focus (SitRoot *self)
{
  g_return_val_if_fail (SIT_IS_ROOT (self), NULL);

  return SIT_ROOT_GET_IFACE (self)->get_focus (self);
}

void
sit_root_start_layout (SitRoot *self)
{
  sit_native_queue_relayout (SIT_NATIVE (self));
}

void
sit_root_stop_layout (SitRoot *self)
{
}

void
sit_root_queue_restyle (SitRoot *self)
{
  sit_root_start_layout (self);
}
