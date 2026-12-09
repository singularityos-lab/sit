/* GTK - The GIMP Toolkit
 * Copyright © 2014 Red Hat, Inc.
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

#define SIT_TYPE_POPOVER_MENU           (sit_popover_menu_get_type ())
#define SIT_POPOVER_MENU(o)             (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_POPOVER_MENU, SitPopoverMenu))
#define SIT_IS_POPOVER_MENU(o)          (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_POPOVER_MENU))

typedef struct _SitPopoverMenu SitPopoverMenu;

SIT_AVAILABLE_IN_ALL
GType       sit_popover_menu_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget * sit_popover_menu_new_from_model (GMenuModel *model);

SIT_AVAILABLE_IN_ALL
SitWidget * sit_popover_menu_new_from_model_full (GMenuModel          *model,
                                                  SitPopoverMenuFlags  flags);

SIT_AVAILABLE_IN_ALL
void        sit_popover_menu_set_menu_model (SitPopoverMenu *popover,
                                             GMenuModel     *model);
SIT_AVAILABLE_IN_ALL
GMenuModel *sit_popover_menu_get_menu_model (SitPopoverMenu *popover);

SIT_AVAILABLE_IN_4_14
void                sit_popover_menu_set_flags (SitPopoverMenu      *popover,
                                                SitPopoverMenuFlags  flags);
SIT_AVAILABLE_IN_4_14
SitPopoverMenuFlags sit_popover_menu_get_flags (SitPopoverMenu *popover);

SIT_AVAILABLE_IN_ALL
gboolean    sit_popover_menu_add_child (SitPopoverMenu *popover,
                                        SitWidget      *child,
                                        const char     *id);

SIT_AVAILABLE_IN_ALL
gboolean    sit_popover_menu_remove_child (SitPopoverMenu *popover,
                                           SitWidget      *child);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPopoverMenu, g_object_unref)

G_END_DECLS

