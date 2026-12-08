/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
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

#include <sit/sitpopover.h>


G_BEGIN_DECLS


#define	SIT_TYPE_POPOVER_MENU_BAR               (sit_popover_menu_bar_get_type ())
#define SIT_POPOVER_MENU_BAR(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_POPOVER_MENU_BAR, SitPopoverMenuBar))
#define SIT_IS_POPOVER_MENU_BAR(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_POPOVER_MENU_BAR))

typedef struct _SitPopoverMenuBar SitPopoverMenuBar;

GDK_AVAILABLE_IN_ALL
GType        sit_popover_menu_bar_get_type       (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *  sit_popover_menu_bar_new_from_model (GMenuModel        *model);

GDK_AVAILABLE_IN_ALL
void         sit_popover_menu_bar_set_menu_model (SitPopoverMenuBar *bar,
                                                  GMenuModel        *model);
GDK_AVAILABLE_IN_ALL
GMenuModel * sit_popover_menu_bar_get_menu_model (SitPopoverMenuBar *bar);

GDK_AVAILABLE_IN_ALL
gboolean     sit_popover_menu_bar_add_child      (SitPopoverMenuBar *bar,
                                                  SitWidget         *child,
                                                  const char        *id);

GDK_AVAILABLE_IN_ALL
gboolean     sit_popover_menu_bar_remove_child   (SitPopoverMenuBar *bar,
                                                  SitWidget         *child);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPopoverMenuBar, g_object_unref)

G_END_DECLS


