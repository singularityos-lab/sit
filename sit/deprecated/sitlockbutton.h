/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Red Hat, Inc.
 * Author: Matthias Clasen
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

#include <sit/sitbutton.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_LOCK_BUTTON         (sit_lock_button_get_type ())
#define SIT_LOCK_BUTTON(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LOCK_BUTTON, SitLockButton))
#define SIT_IS_LOCK_BUTTON(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LOCK_BUTTON))

typedef struct _SitLockButton        SitLockButton;

GDK_AVAILABLE_IN_ALL
GType        sit_lock_button_get_type       (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget   *sit_lock_button_new            (GPermission   *permission);
GDK_DEPRECATED_IN_4_10
GPermission *sit_lock_button_get_permission (SitLockButton *button);
GDK_DEPRECATED_IN_4_10
void         sit_lock_button_set_permission (SitLockButton *button,
                                             GPermission   *permission);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitLockButton, g_object_unref)

G_END_DECLS

