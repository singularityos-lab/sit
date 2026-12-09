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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUT_ACTION (sit_shortcut_action_get_type ())

/**
 * SitShortcutFunc:
 * @widget: The widget passed to the activation
 * @args: (nullable): The arguments passed to the activation
 * @user_data: (nullable): The user data provided when activating the action
 *
 * Type for shortcuts based on user callbacks.
 *
 * Returns: true if the action was successful
 */
typedef gboolean (* SitShortcutFunc) (SitWidget *widget,
                                      GVariant  *args,
                                      gpointer   user_data);

/**
 * SitShortcutActionFlags:
 * @SIT_SHORTCUT_ACTION_EXCLUSIVE: The action is the only
 *   action that can be activated. If this flag is not set,
 *   a future activation may select a different action.
 *
 * Flags that can be passed to action activation.
 *
 * More flags may be added in the future.
 **/
typedef enum {
  SIT_SHORTCUT_ACTION_EXCLUSIVE = 1 << 0
} SitShortcutActionFlags;

SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitShortcutAction, sit_shortcut_action, SIT, SHORTCUT_ACTION, GObject)

SIT_AVAILABLE_IN_ALL
char *                  sit_shortcut_action_to_string           (SitShortcutAction      *self);
SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_shortcut_action_parse_string        (const char *            string);

SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_action_print               (SitShortcutAction      *self,
                                                                 GString                *string);
SIT_AVAILABLE_IN_ALL
gboolean                sit_shortcut_action_activate            (SitShortcutAction      *self,
                                                                 SitShortcutActionFlags  flags,
                                                                 SitWidget              *widget,
                                                                 GVariant               *args);

#define SIT_TYPE_NOTHING_ACTION (sit_nothing_action_get_type())

/**
 * SitNothingAction:
 *
 * Does nothing.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitNothingAction, sit_nothing_action, SIT, NOTHING_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_nothing_action_get                  (void);

#define SIT_TYPE_CALLBACK_ACTION (sit_callback_action_get_type())

/**
 * SitCallbackAction:
 *
 * Invokes a callback.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitCallbackAction, sit_callback_action, SIT, CALLBACK_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_callback_action_new                 (SitShortcutFunc         callback,
                                                                 gpointer                data,
                                                                 GDestroyNotify          destroy);

#define SIT_TYPE_MNEMONIC_ACTION (sit_mnemonic_action_get_type())

/**
 * SitMnemonicAction:
 *
 * Activates a widget with a mnemonic.
 *
 * This means that [method@Sit.Widget.mnemonic_activate] is called.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitMnemonicAction, sit_mnemonic_action, SIT, MNEMONIC_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_mnemonic_action_get                 (void);

#define SIT_TYPE_ACTIVATE_ACTION (sit_activate_action_get_type())

/**
 * SitActivateAction:
 *
 * Activates a widget.
 *
 * Widgets are activated by calling [method@Sit.Widget.activate].
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitActivateAction, sit_activate_action, SIT, ACTIVATE_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_activate_action_get                 (void);

#define SIT_TYPE_SIGNAL_ACTION (sit_signal_action_get_type())

/**
 * SitSignalAction:
 *
 * Emits a signal on a widget.
 *
 * Signals that are used in this way are referred to as keybinding signals,
 * and they are expected to be defined with the `G_SIGNAL_ACTION` flag.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitSignalAction, sit_signal_action, SIT, SIGNAL_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_signal_action_new                   (const char      *signal_name);
SIT_AVAILABLE_IN_ALL
const char *            sit_signal_action_get_signal_name       (SitSignalAction *self);

#define SIT_TYPE_NAMED_ACTION (sit_named_action_get_type())

/**
 * SitNamedAction:
 *
 * Activates a named action.
 *
 * See [method@Sit.WidgetClass.install_action] and
 * [method@Sit.Widget.insert_action_group] for ways
 * to associate named actions with widgets.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitNamedAction, sit_named_action, SIT, NAMED_ACTION, SitShortcutAction)

SIT_AVAILABLE_IN_ALL
SitShortcutAction *     sit_named_action_new                    (const char     *name);
SIT_AVAILABLE_IN_ALL
const char *            sit_named_action_get_action_name        (SitNamedAction *self);

G_END_DECLS

