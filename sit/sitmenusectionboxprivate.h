/*
 * Copyright © 2014 Codethink Limited
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#pragma once

#include <sit/sitmenutrackeritemprivate.h>
#include <sit/sitbox.h>
#include <sit/sitpopovermenu.h>

G_BEGIN_DECLS

#define SIT_TYPE_MENU_SECTION_BOX                           (sit_menu_section_box_get_type ())
#define SIT_MENU_SECTION_BOX(inst)                          (G_TYPE_CHECK_INSTANCE_CAST ((inst),                     \
                                                             SIT_TYPE_MENU_SECTION_BOX, SitMenuSectionBox))
#define SIT_MENU_SECTION_BOX_CLASS(class)                   (G_TYPE_CHECK_CLASS_CAST ((class),                       \
                                                             SIT_TYPE_MENU_SECTION_BOX, SitMenuSectionBoxClass))
#define SIT_IS_MENU_SECTION_BOX(inst)                       (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                     \
                                                             SIT_TYPE_MENU_SECTION_BOX))
#define SIT_IS_MENU_SECTION_BOX_CLASS(class)                (G_TYPE_CHECK_CLASS_TYPE ((class),                       \
                                                             SIT_TYPE_MENU_SECTION_BOX))
#define SIT_MENU_SECTION_BOX_GET_CLASS(inst)                (G_TYPE_INSTANCE_GET_CLASS ((inst),                      \
                                                             SIT_TYPE_MENU_SECTION_BOX, SitMenuSectionBoxClass))

typedef struct _SitMenuSectionBox                           SitMenuSectionBox;

GType                   sit_menu_section_box_get_type                   (void) G_GNUC_CONST;
void                    sit_menu_section_box_new_toplevel               (SitPopoverMenu      *popover,
                                                                         GMenuModel          *model,
                                                                         SitPopoverMenuFlags  flags);

gboolean                sit_menu_section_box_add_custom                 (SitPopoverMenu *popover,
                                                                         SitWidget      *child,
                                                                         const char     *id);

gboolean                sit_menu_section_box_remove_custom              (SitPopoverMenu *popover,
                                                                         SitWidget      *child);

G_END_DECLS

