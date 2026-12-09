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

#include <sit/siteventcontroller.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUT_CONTROLLER         (sit_shortcut_controller_get_type ())
#define SIT_SHORTCUT_CONTROLLER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_SHORTCUT_CONTROLLER, SitShortcutController))
#define SIT_SHORTCUT_CONTROLLER_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_SHORTCUT_CONTROLLER, SitShortcutControllerClass))
#define SIT_IS_SHORTCUT_CONTROLLER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_SHORTCUT_CONTROLLER))
#define SIT_IS_SHORTCUT_CONTROLLER_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_SHORTCUT_CONTROLLER))
#define SIT_SHORTCUT_CONTROLLER_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_SHORTCUT_CONTROLLER, SitShortcutControllerClass))

typedef struct _SitShortcutController SitShortcutController;
typedef struct _SitShortcutControllerClass SitShortcutControllerClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_shortcut_controller_get_type                (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEventController *    sit_shortcut_controller_new                     (void);
SIT_AVAILABLE_IN_ALL
SitEventController *    sit_shortcut_controller_new_for_model           (GListModel             *model);

SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_controller_set_mnemonics_modifiers (SitShortcutController  *self,
                                                                         SitModifierType         modifiers);
SIT_AVAILABLE_IN_ALL
SitModifierType         sit_shortcut_controller_get_mnemonics_modifiers (SitShortcutController  *self);
SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_controller_set_scope               (SitShortcutController  *self,
                                                                         SitShortcutScope        scope);
SIT_AVAILABLE_IN_ALL
SitShortcutScope        sit_shortcut_controller_get_scope               (SitShortcutController  *self);

SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_controller_add_shortcut            (SitShortcutController  *self,
                                                                         SitShortcut            *shortcut);
SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_controller_remove_shortcut         (SitShortcutController  *self,
                                                                         SitShortcut            *shortcut);

G_END_DECLS

