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

#define SIT_TYPE_SHORTCUT_TRIGGER (sit_shortcut_trigger_get_type ())

SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitShortcutTrigger, sit_shortcut_trigger, SIT, SHORTCUT_TRIGGER, GObject)

SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_shortcut_trigger_parse_string       (const char         *string);

SIT_AVAILABLE_IN_ALL
char *                  sit_shortcut_trigger_to_string          (SitShortcutTrigger *self);
SIT_AVAILABLE_IN_ALL
void                    sit_shortcut_trigger_print              (SitShortcutTrigger *self,
                                                                 GString            *string);
SIT_AVAILABLE_IN_ALL
char *                  sit_shortcut_trigger_to_label           (SitShortcutTrigger *self,
                                                                 SitDisplay         *display);
SIT_AVAILABLE_IN_ALL
gboolean                sit_shortcut_trigger_print_label        (SitShortcutTrigger *self,
                                                                 SitDisplay         *display,
                                                                 GString            *string);

SIT_AVAILABLE_IN_ALL
guint                   sit_shortcut_trigger_hash               (gconstpointer       trigger);
SIT_AVAILABLE_IN_ALL
gboolean                sit_shortcut_trigger_equal              (gconstpointer       trigger1,
                                                                 gconstpointer       trigger2);
SIT_AVAILABLE_IN_ALL
int                     sit_shortcut_trigger_compare            (gconstpointer       trigger1,
                                                                 gconstpointer       trigger2);

SIT_AVAILABLE_IN_ALL
SitKeyMatch             sit_shortcut_trigger_trigger            (SitShortcutTrigger *self,
                                                                 SitEvent           *event,
                                                                 gboolean            enable_mnemonics);


#define SIT_TYPE_NEVER_TRIGGER (sit_never_trigger_get_type())

/**
 * SitNeverTrigger:
 *
 * A `SitShortcutTrigger` that never triggers.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitNeverTrigger, sit_never_trigger, SIT, NEVER_TRIGGER, SitShortcutTrigger)

SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_never_trigger_get                   (void);

#define SIT_TYPE_KEYVAL_TRIGGER (sit_keyval_trigger_get_type())

/**
 * SitKeyvalTrigger:
 *
 * Triggers when a specific keyval and modifiers are pressed.
 */

SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitKeyvalTrigger, sit_keyval_trigger, SIT, KEYVAL_TRIGGER, SitShortcutTrigger)

SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_keyval_trigger_new                  (guint             keyval,
                                                                 SitModifierType   modifiers);
SIT_AVAILABLE_IN_ALL
SitModifierType         sit_keyval_trigger_get_modifiers        (SitKeyvalTrigger *self);
SIT_AVAILABLE_IN_ALL
guint                   sit_keyval_trigger_get_keyval           (SitKeyvalTrigger *self);

#define SIT_TYPE_MNEMONIC_TRIGGER (sit_mnemonic_trigger_get_type())

/**
 * SitMnemonicTrigger:
 *
 * Triggers when a specific mnemonic is pressed.
 *
 * Mnemonics require a *mnemonic modifier* (typically <kbd>Alt</kbd>) to be
 * pressed together with the mnemonic key.
 */
SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitMnemonicTrigger, sit_mnemonic_trigger, SIT, MNEMONIC_TRIGGER, SitShortcutTrigger)

SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_mnemonic_trigger_new                (guint               keyval);
SIT_AVAILABLE_IN_ALL
guint                   sit_mnemonic_trigger_get_keyval         (SitMnemonicTrigger *self);

#define SIT_TYPE_ALTERNATIVE_TRIGGER (sit_alternative_trigger_get_type())

/**
 * SitAlternativeTrigger:
 *
 * Combines two shortcut triggers.
 *
 * The `SitAlternativeTrigger` triggers when either of the two trigger.
 *
 * This can be cascaded to combine more than two triggers.
 */

SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitAlternativeTrigger, sit_alternative_trigger, SIT, ALTERNATIVE_TRIGGER, SitShortcutTrigger)

SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_alternative_trigger_new             (SitShortcutTrigger    *first,
                                                                 SitShortcutTrigger    *second);
SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_alternative_trigger_get_first       (SitAlternativeTrigger *self);
SIT_AVAILABLE_IN_ALL
SitShortcutTrigger *    sit_alternative_trigger_get_second      (SitAlternativeTrigger *self);

G_END_DECLS

