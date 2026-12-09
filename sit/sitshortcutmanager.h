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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitshortcutcontroller.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUT_MANAGER               (sit_shortcut_manager_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitShortcutManager, sit_shortcut_manager, SIT, SHORTCUT_MANAGER, SitWidget)

/**
 * SitShortcutManagerInterface:
 * @add_controller: Add a `SitShortcutController` to be managed.
 * @remove_controller: Remove a `SitShortcutController` that had previously
 *   been added
 *
 * The list of functions that can be implemented for the `SitShortcutManager`
 * interface.
 *
 * Note that no function is mandatory to implement, the default implementation
 * will work fine.
 */
struct _SitShortcutManagerInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/
  void                  (* add_controller)              (SitShortcutManager           *self,
                                                         SitShortcutController        *controller);
  void                  (* remove_controller)           (SitShortcutManager           *self,
                                                         SitShortcutController        *controller);
};


G_END_DECLS

