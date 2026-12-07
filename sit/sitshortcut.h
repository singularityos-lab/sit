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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUT         (sit_shortcut_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitShortcut, sit_shortcut, SIT, SHORTCUT, GObject)

GDK_AVAILABLE_IN_ALL
SitShortcut *   sit_shortcut_new                                (SitShortcutTrigger     *trigger,
                                                                 SitShortcutAction      *action);
GDK_AVAILABLE_IN_ALL
SitShortcut *   sit_shortcut_new_with_arguments                 (SitShortcutTrigger     *trigger,
                                                                 SitShortcutAction      *action,
                                                                 const char             *format_string,
                                                                 ...);

GDK_AVAILABLE_IN_ALL
SitShortcutTrigger *
                sit_shortcut_get_trigger                        (SitShortcut            *self);
GDK_AVAILABLE_IN_ALL
void            sit_shortcut_set_trigger                        (SitShortcut            *self,
                                                                 SitShortcutTrigger     *trigger);
GDK_AVAILABLE_IN_ALL
SitShortcutAction *
                sit_shortcut_get_action                         (SitShortcut            *self);
GDK_AVAILABLE_IN_ALL
void            sit_shortcut_set_action                         (SitShortcut            *self,
                                                                 SitShortcutAction      *action);

GDK_AVAILABLE_IN_ALL
GVariant *      sit_shortcut_get_arguments                      (SitShortcut            *self);
GDK_AVAILABLE_IN_ALL
void            sit_shortcut_set_arguments                      (SitShortcut            *self,
                                                                 GVariant               *args);

G_END_DECLS

