/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2000 Red Hat, Inc.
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitdisplay.h>

G_BEGIN_DECLS

#define SIT_TYPE_DISPLAY_MANAGER              (sit_display_manager_get_type ())
#define SIT_DISPLAY_MANAGER(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_DISPLAY_MANAGER, SitDisplayManager))
#define SIT_IS_DISPLAY_MANAGER(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_DISPLAY_MANAGER))


SIT_AVAILABLE_IN_ALL
GType              sit_display_manager_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplayManager *sit_display_manager_get                 (void);
SIT_AVAILABLE_IN_ALL
SitDisplay *       sit_display_manager_get_default_display (SitDisplayManager *manager);
SIT_AVAILABLE_IN_ALL
void               sit_display_manager_set_default_display (SitDisplayManager *manager,
                                                            SitDisplay        *display);
SIT_AVAILABLE_IN_ALL
GSList *           sit_display_manager_list_displays       (SitDisplayManager *manager);
SIT_AVAILABLE_IN_ALL
SitDisplay *       sit_display_manager_open_display        (SitDisplayManager *manager,
                                                            const char        *name);
SIT_AVAILABLE_IN_ALL
void               sit_set_allowed_backends                (const char        *backends);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDisplayManager, g_object_unref)

G_END_DECLS

