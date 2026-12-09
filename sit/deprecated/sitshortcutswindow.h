/* sitshortcutswindow.h
 *
 * Copyright (C) 2015 Christian Hergert <christian@hergert.me>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License as
 *  published by the Free Software Foundation; either version 2 of the
 *  License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>
#include <sit/deprecated/sitshortcutssection.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUTS_WINDOW            (sit_shortcuts_window_get_type ())
#define SIT_SHORTCUTS_WINDOW(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SHORTCUTS_WINDOW, SitShortcutsWindow))
#define SIT_IS_SHORTCUTS_WINDOW(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SHORTCUTS_WINDOW))

typedef struct _SitShortcutsWindow SitShortcutsWindow;

SIT_AVAILABLE_IN_ALL
GType sit_shortcuts_window_get_type (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_18
void sit_shortcuts_window_add_section (SitShortcutsWindow  *self,
                                       SitShortcutsSection *section);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitShortcutsWindow, g_object_unref)

G_END_DECLS

