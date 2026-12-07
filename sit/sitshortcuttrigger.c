/*
 * Copyright © 2018 Benjamin Otte
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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

/**
 * SitShortcutTrigger:
 *
 * Tracks how a `SitShortcut` can be activated.
 *
 * To find out if a `SitShortcutTrigger` triggers, you can call
 * [method@Sit.ShortcutTrigger.trigger] on a `GdkEvent`.
 *
 * `SitShortcutTriggers` contain functions that allow easy presentation
 * to end users as well as being printed for debugging.
 *
 * All `SitShortcutTriggers` are immutable, you can only specify their
 * properties during construction. If you want to change a trigger, you
 * have to replace it with a new one.
 */

#include "config.h"

#include "sitshortcuttrigger.h"

#include "sitaccelgroupprivate.h"
#include "sitprivate.h"

#define SIT_SHORTCUT_TRIGGER_HASH_NEVER         0u
#define SIT_SHORTCUT_TRIGGER_HASH_KEYVAL        1u
#define SIT_SHORTCUT_TRIGGER_HASH_MNEMONIC      2u
#define SIT_SHORTCUT_TRIGGER_HASH_ALTERNATIVE   3u

struct _SitShortcutTrigger
{
  GObject parent_instance;
};

struct _SitShortcutTriggerClass
{
  GObjectClass parent_class;

  GdkKeyMatch     (* trigger)     (SitShortcutTrigger  *trigger,
                                   GdkEvent            *event,
                                   gboolean             enable_mnemonics);
  guint           (* hash)        (SitShortcutTrigger  *trigger);
  int             (* compare)     (SitShortcutTrigger  *trigger1,
                                   SitShortcutTrigger  *trigger2);
  void            (* print)       (SitShortcutTrigger  *trigger,
                                   GString             *string);
  gboolean        (* print_label) (SitShortcutTrigger  *trigger,
                                   GdkDisplay          *display,
                                   GString             *string);
};

G_DEFINE_ABSTRACT_TYPE (SitShortcutTrigger, sit_shortcut_trigger, G_TYPE_OBJECT)

static void
sit_shortcut_trigger_class_init (SitShortcutTriggerClass *klass)
{
}

static void
sit_shortcut_trigger_init (SitShortcutTrigger *self)
{
}

/**
 * sit_shortcut_trigger_trigger:
 * @self: a `SitShortcutTrigger`
 * @event: the event to check
 * @enable_mnemonics: %TRUE if mnemonics should trigger. Usually the
 *   value of this property is determined by checking that the passed
 *   in @event is a Key event and has the right modifiers set.
 *
 * Checks if the given @event triggers @self.
 *
 * Returns: Whether the event triggered the shortcut
 */
GdkKeyMatch
sit_shortcut_trigger_trigger (SitShortcutTrigger *self,
                              GdkEvent           *event,
                              gboolean            enable_mnemonics)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (self), GDK_KEY_MATCH_NONE);

  return SIT_SHORTCUT_TRIGGER_GET_CLASS (self)->trigger (self, event, enable_mnemonics);
}

/**
 * sit_shortcut_trigger_parse_string: (constructor)
 * @string: the string to parse
 *
 * Tries to parse the given string into a trigger.
 *
 * On success, the parsed trigger is returned.
 * When parsing failed, %NULL is returned.
 *
 * The accepted strings are:
 *
 *   - `never`, for `SitNeverTrigger`
 *   - a string parsed by sit_accelerator_parse(), for a `SitKeyvalTrigger`, e.g. `<Control>C`
 *   - underscore, followed by a single character, for `SitMnemonicTrigger`, e.g. `_l`
 *   - two valid trigger strings, separated by a `|` character, for a
 *     `SitAlternativeTrigger`: `<Control>q|<Control>w`
 *
 * Note that you will have to escape the `<` and `>` characters when specifying
 * triggers in XML files, such as SitBuilder ui files. Use `&lt;` instead of
 * `<` and `&gt;` instead of `>`.
 *
 * Returns: (nullable) (transfer full): a new `SitShortcutTrigger`
 */
SitShortcutTrigger *
sit_shortcut_trigger_parse_string (const char *string)
{
  GdkModifierType modifiers;
  guint keyval;
  const char *sep;

  g_return_val_if_fail (string != NULL, NULL);

  if ((sep = strchr (string, '|')) != NULL)
    {
      char *frag_a = g_strndup (string, sep - string);
      const char *frag_b = sep + 1;
      SitShortcutTrigger *t1, *t2;

      /* empty first slot */
      if (*frag_a == '\0')
        {
          g_free (frag_a);
          return NULL;
        }

      /* empty second slot */
      if (*frag_b == '\0')
        {
          g_free (frag_a);
          return NULL;
        }

      t1 = sit_shortcut_trigger_parse_string (frag_a);
      if (t1 == NULL)
        {
          g_free (frag_a);
          return NULL;
        }

      t2 = sit_shortcut_trigger_parse_string (frag_b);
      if (t2 == NULL)
        {
          g_object_unref (t1);
          g_free (frag_a);
          return NULL;
        }

      g_free (frag_a);

      return sit_alternative_trigger_new (t1, t2);
    }

  if (g_str_equal (string, "never"))
    return g_object_ref (sit_never_trigger_get ());

  if (string[0] == '_')
    {
      keyval = gdk_keyval_from_name (string + 1);
      if (keyval != GDK_KEY_VoidSymbol)
        return sit_mnemonic_trigger_new (gdk_keyval_to_lower (keyval));
    }

  if (sit_accelerator_parse (string, &keyval, &modifiers))
    return sit_keyval_trigger_new (keyval, modifiers);

  return NULL;
}

/**
 * sit_shortcut_trigger_to_string:
 * @self: a `SitShortcutTrigger`
 *
 * Prints the given trigger into a human-readable string.
 *
 * This is a small wrapper around [method@Sit.ShortcutTrigger.print]
 * to help when debugging.
 *
 * Returns: (transfer full): a new string
 */
char *
sit_shortcut_trigger_to_string (SitShortcutTrigger *self)
{
  GString *string;

  g_return_val_if_fail (self != NULL, NULL);

  string = g_string_new (NULL);

  sit_shortcut_trigger_print (self, string);

  return g_string_free (string, FALSE);
}

/**
 * sit_shortcut_trigger_print:
 * @self: a `SitShortcutTrigger`
 * @string: a `GString` to print into
 *
 * Prints the given trigger into a string for the developer.
 * This is meant for debugging and logging.
 *
 * The form of the representation may change at any time
 * and is not guaranteed to stay identical.
 */
void
sit_shortcut_trigger_print (SitShortcutTrigger *self,
                            GString            *string)
{
  g_return_if_fail (SIT_IS_SHORTCUT_TRIGGER (self));
  g_return_if_fail (string != NULL);

  SIT_SHORTCUT_TRIGGER_GET_CLASS (self)->print (self, string);
}

/**
 * sit_shortcut_trigger_to_label:
 * @self: a `SitShortcutTrigger`
 * @display: `GdkDisplay` to print for
 *
 * Gets textual representation for the given trigger.
 *
 * This function is returning a translated string for
 * presentation to end users for example in menu items
 * or in help texts.
 *
 * The @display in use may influence the resulting string in
 * various forms, such as resolving hardware keycodes or by
 * causing display-specific modifier names.
 *
 * The form of the representation may change at any time and is
 * not guaranteed to stay identical.
 *
 * Returns: (transfer full): a new string
 */
char *
sit_shortcut_trigger_to_label (SitShortcutTrigger *self,
                               GdkDisplay         *display)
{
  GString *string;

  g_return_val_if_fail (self != NULL, NULL);

  string = g_string_new (NULL);
  sit_shortcut_trigger_print_label (self, display, string);

  return g_string_free (string, FALSE);
}

/**
 * sit_shortcut_trigger_print_label:
 * @self: a `SitShortcutTrigger`
 * @display: `GdkDisplay` to print for
 * @string: a `GString` to print into
 *
 * Prints the given trigger into a string.
 *
 * This function is returning a translated string for presentation
 * to end users for example in menu items or in help texts.
 *
 * The @display in use may influence the resulting string in
 * various forms, such as resolving hardware keycodes or by
 * causing display-specific modifier names.
 *
 * The form of the representation may change at any time and is
 * not guaranteed to stay identical.
 *
 * Returns: %TRUE if something was printed or %FALSE if the
 *   trigger did not have a textual representation suitable
 *   for end users.
 **/
gboolean
sit_shortcut_trigger_print_label (SitShortcutTrigger *self,
                                  GdkDisplay         *display,
                                  GString            *string)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (self), FALSE);
  g_return_val_if_fail (GDK_IS_DISPLAY (display), FALSE);
  g_return_val_if_fail (string != NULL, FALSE);

  return SIT_SHORTCUT_TRIGGER_GET_CLASS (self)->print_label (self, display, string);
}

/**
 * sit_shortcut_trigger_hash:
 * @trigger: (type SitShortcutTrigger): a `SitShortcutTrigger`
 *
 * Generates a hash value for a `SitShortcutTrigger`.
 *
 * The output of this function is guaranteed to be the same for a given
 * value only per-process. It may change between different processor
 * architectures or even different versions of GTK. Do not use this
 * function as a basis for building protocols or file formats.
 *
 * The types of @trigger is `gconstpointer` only to allow use of this
 * function with `GHashTable`. They must each be a `SitShortcutTrigger`.
 *
 * Returns: a hash value corresponding to @trigger
 */
guint
sit_shortcut_trigger_hash (gconstpointer trigger)
{
  SitShortcutTrigger *t = (SitShortcutTrigger *) trigger;

  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (t), 0);

  return SIT_SHORTCUT_TRIGGER_GET_CLASS (t)->hash (t);
}

/**
 * sit_shortcut_trigger_equal:
 * @trigger1: (type SitShortcutTrigger): a `SitShortcutTrigger`
 * @trigger2: (type SitShortcutTrigger): a `SitShortcutTrigger`
 *
 * Checks if @trigger1 and @trigger2 trigger under the same conditions.
 *
 * The types of @one and @two are `gconstpointer` only to allow use of this
 * function with `GHashTable`. They must each be a `SitShortcutTrigger`.
 *
 * Returns: %TRUE if @trigger1 and @trigger2 are equal
 */
gboolean
sit_shortcut_trigger_equal (gconstpointer trigger1,
                            gconstpointer trigger2)
{
  return sit_shortcut_trigger_compare (trigger1, trigger2) == 0;
}

/**
 * sit_shortcut_trigger_compare:
 * @trigger1: (type SitShortcutTrigger): a `SitShortcutTrigger`
 * @trigger2: (type SitShortcutTrigger): a `SitShortcutTrigger`
 *
 * The types of @trigger1 and @trigger2 are `gconstpointer` only to allow
 * use of this function as a `GCompareFunc`.
 *
 * They must each be a `SitShortcutTrigger`.
 *
 * Returns: An integer less than, equal to, or greater than zero if
 *   @trigger1 is found, respectively, to be less than, to match,
 *   or be greater than @trigger2.
 */
int
sit_shortcut_trigger_compare (gconstpointer trigger1,
                              gconstpointer trigger2)
{
  SitShortcutTrigger *t1 = (SitShortcutTrigger *) trigger1;
  SitShortcutTrigger *t2 = (SitShortcutTrigger *) trigger2;
  GType type1, type2;

  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (t1), -1);
  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (t2), 1);

  type1 = G_OBJECT_TYPE (t1);
  type2 = G_OBJECT_TYPE (t2);

  if (type1 == type2)
    {
      return SIT_SHORTCUT_TRIGGER_GET_CLASS (t1)->compare (t1, t2);
    }
  else
    { /* never < keyval < mnemonic < alternative */
      if (type1 == SIT_TYPE_NEVER_TRIGGER ||
          type2 == SIT_TYPE_ALTERNATIVE_TRIGGER)
        return -1;
      if (type2 == SIT_TYPE_NEVER_TRIGGER ||
          type1 == SIT_TYPE_ALTERNATIVE_TRIGGER)
        return 1;

      if (type1 == SIT_TYPE_KEYVAL_TRIGGER)
        return -1;
      else
        return 1;
    }
}

struct _SitNeverTrigger
{
  SitShortcutTrigger parent_instance;
};

struct _SitNeverTriggerClass
{
  SitShortcutTriggerClass parent_class;
};

G_DEFINE_TYPE (SitNeverTrigger, sit_never_trigger, SIT_TYPE_SHORTCUT_TRIGGER)

static SitShortcutTrigger *never_singleton;

static void G_GNUC_NORETURN
sit_never_trigger_finalize (GObject *gobject)
{
  g_assert_not_reached ();

  G_OBJECT_CLASS (sit_never_trigger_parent_class)->finalize (gobject);
}

static GObject *
sit_never_trigger_constructor (GType                  type,
                               guint                  n_construct_params,
                               GObjectConstructParam *construct_params)
{
  if (G_UNLIKELY (never_singleton == NULL))
    {
      GObjectClass *parent_class = G_OBJECT_CLASS (sit_never_trigger_parent_class);
      never_singleton = SIT_SHORTCUT_TRIGGER (parent_class->constructor (type,
                                                                         n_construct_params,
                                                                         construct_params));
    }
  return g_object_ref (G_OBJECT (never_singleton));
}

static GdkKeyMatch
sit_never_trigger_trigger (SitShortcutTrigger *trigger,
                           GdkEvent           *event,
                           gboolean            enable_mnemonics)
{
  return GDK_KEY_MATCH_NONE;
}

static guint
sit_never_trigger_hash (SitShortcutTrigger *trigger)
{
  return SIT_SHORTCUT_TRIGGER_HASH_NEVER;
}

static int
sit_never_trigger_compare (SitShortcutTrigger  *trigger1,
                           SitShortcutTrigger  *trigger2)
{
  return 0;
}

static void
sit_never_trigger_print (SitShortcutTrigger *trigger,
                         GString            *string)
{
  g_string_append (string, "never");
}

static gboolean
sit_never_trigger_print_label (SitShortcutTrigger *trigger,
                               GdkDisplay         *display,
                               GString            *string)
{
  return FALSE;
}

static void
sit_never_trigger_class_init (SitNeverTriggerClass *klass)
{
  SitShortcutTriggerClass *trigger_class = SIT_SHORTCUT_TRIGGER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->constructor = sit_never_trigger_constructor;
  gobject_class->finalize = sit_never_trigger_finalize;

  trigger_class->trigger = sit_never_trigger_trigger;
  trigger_class->hash = sit_never_trigger_hash;
  trigger_class->compare = sit_never_trigger_compare;
  trigger_class->print = sit_never_trigger_print;
  trigger_class->print_label = sit_never_trigger_print_label;
}

static void
sit_never_trigger_init (SitNeverTrigger *self)
{
  /* We are the singleton being constructed */
  g_assert (!never_singleton);
}

/**
 * sit_never_trigger_get:
 *
 * Gets the never trigger.
 *
 * This is a singleton for a trigger that never triggers.
 * Use this trigger instead of %NULL because it implements
 * all virtual functions.
 *
 * Returns: (type SitNeverTrigger) (transfer none): The never trigger
 */
SitShortcutTrigger *
sit_never_trigger_get (void)
{
  if (G_UNLIKELY (never_singleton == NULL))
    {
      SitShortcutTrigger *never = g_object_new (SIT_TYPE_NEVER_TRIGGER, NULL);
      g_assert (never == never_singleton);
      g_object_unref (never);
    }

  return never_singleton;
}

struct _SitKeyvalTrigger
{
  SitShortcutTrigger parent_instance;

  guint keyval;
  GdkModifierType modifiers;
};

struct _SitKeyvalTriggerClass
{
  SitShortcutTriggerClass parent_class;
};

G_DEFINE_TYPE (SitKeyvalTrigger, sit_keyval_trigger, SIT_TYPE_SHORTCUT_TRIGGER)

enum
{
  KEYVAL_PROP_KEYVAL = 1,
  KEYVAL_PROP_MODIFIERS,
  KEYVAL_N_PROPS
};

static GParamSpec *keyval_props[KEYVAL_N_PROPS];

static GdkKeyMatch
sit_keyval_trigger_trigger (SitShortcutTrigger *trigger,
                            GdkEvent           *event,
                            gboolean            enable_mnemonics)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (trigger);

  if (gdk_event_get_event_type (event) != GDK_KEY_PRESS)
    return GDK_KEY_MATCH_NONE;

  return gdk_key_event_matches (event, self->keyval, self->modifiers);
}

static guint
sit_keyval_trigger_hash (SitShortcutTrigger *trigger)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (trigger);

  return (self->modifiers << 24)
       | (self->modifiers >> 8)
       | (self->keyval << 16)
       | SIT_SHORTCUT_TRIGGER_HASH_KEYVAL;
}

static int
sit_keyval_trigger_compare (SitShortcutTrigger  *trigger1,
                            SitShortcutTrigger  *trigger2)
{
  SitKeyvalTrigger *self1 = SIT_KEYVAL_TRIGGER (trigger1);
  SitKeyvalTrigger *self2 = SIT_KEYVAL_TRIGGER (trigger2);

  if (self1->modifiers != self2->modifiers)
    return self2->modifiers - self1->modifiers;

  return self1->keyval - self2->keyval;
}

static void
sit_keyval_trigger_print (SitShortcutTrigger *trigger,
                          GString            *string)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (trigger);
  char *accelerator_name;

  accelerator_name = sit_accelerator_name (self->keyval, self->modifiers);
  g_string_append (string, accelerator_name);
  g_free (accelerator_name);
}

static gboolean
sit_keyval_trigger_print_label (SitShortcutTrigger *trigger,
                                GdkDisplay         *display,
                                GString            *string)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (trigger);

  sit_accelerator_print_label (string, self->keyval, self->modifiers);

  return TRUE;
}

static void
sit_keyval_trigger_set_property (GObject      *gobject,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (gobject);

  switch (prop_id)
    {
    case KEYVAL_PROP_KEYVAL:
      {
        guint keyval = g_value_get_uint (value);

        /* We store keyvals as lower key */
        if (keyval == GDK_KEY_ISO_Left_Tab)
          self->keyval = GDK_KEY_Tab;
        else
          self->keyval = gdk_keyval_to_lower (keyval);
      }
      break;

    case KEYVAL_PROP_MODIFIERS:
      self->modifiers = g_value_get_flags (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_keyval_trigger_get_property (GObject    *gobject,
                                 guint       prop_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitKeyvalTrigger *self = SIT_KEYVAL_TRIGGER (gobject);

  switch (prop_id)
    {
    case KEYVAL_PROP_KEYVAL:
      g_value_set_uint (value, self->keyval);
      break;

    case KEYVAL_PROP_MODIFIERS:
      g_value_set_flags (value, self->modifiers);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_keyval_trigger_class_init (SitKeyvalTriggerClass *klass)
{
  SitShortcutTriggerClass *trigger_class = SIT_SHORTCUT_TRIGGER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_keyval_trigger_set_property;
  gobject_class->get_property = sit_keyval_trigger_get_property;

  trigger_class->trigger = sit_keyval_trigger_trigger;
  trigger_class->hash = sit_keyval_trigger_hash;
  trigger_class->compare = sit_keyval_trigger_compare;
  trigger_class->print = sit_keyval_trigger_print;
  trigger_class->print_label = sit_keyval_trigger_print_label;

  /**
   * SitKeyvalTrigger:keyval:
   *
   * The key value for the trigger.
   */
  keyval_props[KEYVAL_PROP_KEYVAL] =
    g_param_spec_uint (I_("keyval"), NULL, NULL,
                       0, G_MAXINT,
                       0,
                       G_PARAM_STATIC_STRINGS |
                       G_PARAM_CONSTRUCT_ONLY |
                       G_PARAM_READWRITE);

  /**
   * SitKeyvalTrigger:modifiers:
   *
   * The key modifiers for the trigger.
   */
  keyval_props[KEYVAL_PROP_MODIFIERS] =
    g_param_spec_flags (I_("modifiers"), NULL, NULL,
                        GDK_TYPE_MODIFIER_TYPE,
                        GDK_NO_MODIFIER_MASK,
                        G_PARAM_STATIC_STRINGS |
                        G_PARAM_CONSTRUCT_ONLY |
                        G_PARAM_READWRITE);

  g_object_class_install_properties (gobject_class, KEYVAL_N_PROPS, keyval_props);
}

static void
sit_keyval_trigger_init (SitKeyvalTrigger *self)
{
}

/**
 * sit_keyval_trigger_new:
 * @keyval: The keyval to trigger for
 * @modifiers: the modifiers that need to be present
 *
 * Creates a `SitShortcutTrigger` that will trigger whenever
 * the key with the given @keyval and @modifiers is pressed.
 *
 * Returns: A new `SitShortcutTrigger`
 */
SitShortcutTrigger *
sit_keyval_trigger_new (guint           keyval,
                        GdkModifierType modifiers)
{
  return g_object_new (SIT_TYPE_KEYVAL_TRIGGER,
                       "keyval", keyval,
                       "modifiers", modifiers,
                       NULL);
}

/**
 * sit_keyval_trigger_get_modifiers:
 * @self: a keyval `SitShortcutTrigger`
 *
 * Gets the modifiers that must be present to succeed
 * triggering @self.
 *
 * Returns: the modifiers
 */
GdkModifierType
sit_keyval_trigger_get_modifiers (SitKeyvalTrigger *self)
{
  g_return_val_if_fail (SIT_IS_KEYVAL_TRIGGER (self), 0);

  return self->modifiers;
}

/**
 * sit_keyval_trigger_get_keyval:
 * @self: a keyval `SitShortcutTrigger`
 *
 * Gets the keyval that must be pressed to succeed
 * triggering @self.
 *
 * Returns: the keyval
 */
guint
sit_keyval_trigger_get_keyval (SitKeyvalTrigger *self)
{
  g_return_val_if_fail (SIT_IS_KEYVAL_TRIGGER (self), 0);

  return self->keyval;
}

/*** SIT_MNEMONIC_TRIGGER ***/

struct _SitMnemonicTrigger
{
  SitShortcutTrigger parent_instance;

  guint keyval;
};

struct _SitMnemonicTriggerClass
{
  SitShortcutTriggerClass parent_class;
};

G_DEFINE_TYPE (SitMnemonicTrigger, sit_mnemonic_trigger, SIT_TYPE_SHORTCUT_TRIGGER)

enum
{
  MNEMONIC_PROP_KEYVAL = 1,
  MNEMONIC_N_PROPS
};

static GParamSpec *mnemonic_props[MNEMONIC_N_PROPS];

static GdkKeyMatch
sit_mnemonic_trigger_trigger (SitShortcutTrigger *trigger,
                              GdkEvent           *event,
                              gboolean            enable_mnemonics)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (trigger);
  guint keyval;

  if (!enable_mnemonics)
    return GDK_KEY_MATCH_NONE;

  if (gdk_event_get_event_type (event) != GDK_KEY_PRESS)
    return GDK_KEY_MATCH_NONE;

  /* XXX: This needs to deal with groups */
  keyval = gdk_key_event_get_keyval (event);

  if (keyval == GDK_KEY_ISO_Left_Tab)
    keyval = GDK_KEY_Tab;
  else
    keyval = gdk_keyval_to_lower (keyval);

  if (keyval != self->keyval)
    return GDK_KEY_MATCH_NONE;

  return GDK_KEY_MATCH_EXACT;
}

static guint
sit_mnemonic_trigger_hash (SitShortcutTrigger *trigger)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (trigger);

  return (self->keyval << 8)
       | SIT_SHORTCUT_TRIGGER_HASH_MNEMONIC;
}

static int
sit_mnemonic_trigger_compare (SitShortcutTrigger  *trigger1,
                              SitShortcutTrigger  *trigger2)
{
  SitMnemonicTrigger *self1 = SIT_MNEMONIC_TRIGGER (trigger1);
  SitMnemonicTrigger *self2 = SIT_MNEMONIC_TRIGGER (trigger2);

  return self1->keyval - self2->keyval;
}

static void
sit_mnemonic_trigger_print (SitShortcutTrigger *trigger,
                            GString            *string)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (trigger);
  const char *keyval_str;

  keyval_str = gdk_keyval_name (self->keyval);
  if (keyval_str == NULL)
    keyval_str = "???";

  g_string_append (string, "<Mnemonic>");
  g_string_append (string, keyval_str);
}

static gboolean
sit_mnemonic_trigger_print_label (SitShortcutTrigger *trigger,
                                  GdkDisplay         *display,
                                  GString            *string)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (trigger);
  const char *keyval_str;

  keyval_str = gdk_keyval_name (self->keyval);
  if (keyval_str == NULL)
    return FALSE;

  g_string_append (string, keyval_str);

  return TRUE;
}

static void
sit_mnemonic_trigger_set_property (GObject      *gobject,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (gobject);

  switch (prop_id)
    {
    case MNEMONIC_PROP_KEYVAL:
      {
        guint keyval = g_value_get_uint (value);

        /* We store keyvals as lower key */
        if (keyval == GDK_KEY_ISO_Left_Tab)
          self->keyval = GDK_KEY_Tab;
        else
          self->keyval = gdk_keyval_to_lower (keyval);
      }
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_mnemonic_trigger_get_property (GObject    *gobject,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitMnemonicTrigger *self = SIT_MNEMONIC_TRIGGER (gobject);

  switch (prop_id)
    {
    case MNEMONIC_PROP_KEYVAL:
      g_value_set_uint (value, self->keyval);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_mnemonic_trigger_class_init (SitMnemonicTriggerClass *klass)
{
  SitShortcutTriggerClass *trigger_class = SIT_SHORTCUT_TRIGGER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_mnemonic_trigger_set_property;
  gobject_class->get_property = sit_mnemonic_trigger_get_property;

  trigger_class->trigger = sit_mnemonic_trigger_trigger;
  trigger_class->hash = sit_mnemonic_trigger_hash;
  trigger_class->compare = sit_mnemonic_trigger_compare;
  trigger_class->print = sit_mnemonic_trigger_print;
  trigger_class->print_label = sit_mnemonic_trigger_print_label;

  /**
   * SitMnemonicTrigger:keyval:
   *
   * The key value for the trigger.
   */
  mnemonic_props[KEYVAL_PROP_KEYVAL] =
    g_param_spec_uint (I_("keyval"), NULL, NULL,
                       0, G_MAXINT,
                       0,
                       G_PARAM_STATIC_STRINGS |
                       G_PARAM_CONSTRUCT_ONLY |
                       G_PARAM_READWRITE);

  g_object_class_install_properties (gobject_class, MNEMONIC_N_PROPS, mnemonic_props);
}

static void
sit_mnemonic_trigger_init (SitMnemonicTrigger *self)
{
}

/**
 * sit_mnemonic_trigger_new:
 * @keyval: The keyval to trigger for
 *
 * Creates a `SitShortcutTrigger` that will trigger whenever the key with
 * the given @keyval is pressed and mnemonics have been activated.
 *
 * Mnemonics are activated by calling code when a key event with the right
 * modifiers is detected.
 *
 * Returns: (transfer full) (type SitMnemonicTrigger): A new `SitShortcutTrigger`
 */
SitShortcutTrigger *
sit_mnemonic_trigger_new (guint keyval)
{
  return g_object_new (SIT_TYPE_MNEMONIC_TRIGGER,
                       "keyval", keyval,
                       NULL);
}

/**
 * sit_mnemonic_trigger_get_keyval:
 * @self: a mnemonic `SitShortcutTrigger`
 *
 * Gets the keyval that must be pressed to succeed triggering @self.
 *
 * Returns: the keyval
 */
guint
sit_mnemonic_trigger_get_keyval (SitMnemonicTrigger *self)
{
  g_return_val_if_fail (SIT_IS_MNEMONIC_TRIGGER (self), 0);

  return self->keyval;
}

/*** SIT_ALTERNATIVE_TRIGGER ***/

struct _SitAlternativeTrigger
{
  SitShortcutTrigger parent_instance;

  SitShortcutTrigger *first;
  SitShortcutTrigger *second;
};

struct _SitAlternativeTriggerClass
{
  SitShortcutTriggerClass parent_class;
};

G_DEFINE_TYPE (SitAlternativeTrigger, sit_alternative_trigger, SIT_TYPE_SHORTCUT_TRIGGER)

enum
{
  ALTERNATIVE_PROP_FIRST = 1,
  ALTERNATIVE_PROP_SECOND,
  ALTERNATIVE_N_PROPS
};

static GParamSpec *alternative_props[ALTERNATIVE_N_PROPS];

static void
sit_alternative_trigger_dispose (GObject *gobject)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (gobject);

  g_clear_object (&self->first);
  g_clear_object (&self->second);

  G_OBJECT_CLASS (sit_alternative_trigger_parent_class)->dispose (gobject);
}

static GdkKeyMatch
sit_alternative_trigger_trigger (SitShortcutTrigger *trigger,
                                 GdkEvent           *event,
                                 gboolean            enable_mnemonics)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (trigger);

  return MAX (sit_shortcut_trigger_trigger (self->first, event, enable_mnemonics),
              sit_shortcut_trigger_trigger (self->second, event, enable_mnemonics));
}

static guint
sit_alternative_trigger_hash (SitShortcutTrigger *trigger)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (trigger);
  guint result;

  result = sit_shortcut_trigger_hash (self->first);
  result <<= 5;

  result |= sit_shortcut_trigger_hash (self->second);
  result <<= 5;

  return result | SIT_SHORTCUT_TRIGGER_HASH_ALTERNATIVE;
}

static int
sit_alternative_trigger_compare (SitShortcutTrigger  *trigger1,
                                 SitShortcutTrigger  *trigger2)
{
  SitAlternativeTrigger *self1 = SIT_ALTERNATIVE_TRIGGER (trigger1);
  SitAlternativeTrigger *self2 = SIT_ALTERNATIVE_TRIGGER (trigger2);
  int cmp;

  cmp = sit_shortcut_trigger_compare (self1->first, self2->first);
  if (cmp != 0)
    return cmp;

  return sit_shortcut_trigger_compare (self1->second, self2->second);
}

static void
sit_alternative_trigger_print (SitShortcutTrigger *trigger,
                               GString            *string)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (trigger);

  sit_shortcut_trigger_print (self->first, string);
  g_string_append (string, "|");
  sit_shortcut_trigger_print (self->second, string);
}

static gboolean
sit_alternative_trigger_print_label (SitShortcutTrigger *trigger,
                                     GdkDisplay         *display,
                                     GString            *string)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (trigger);

  if (sit_shortcut_trigger_print_label (self->first, display, string))
    {
      g_string_append (string, ", ");
      if (!sit_shortcut_trigger_print_label (self->second, display, string))
        g_string_truncate (string, string->len - 2);
      return TRUE;
    }
  else
    {
      return sit_shortcut_trigger_print_label (self->second, display, string);
    }
}

static void
sit_alternative_trigger_set_property (GObject      *gobject,
                                      guint         prop_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (gobject);

  switch (prop_id)
    {
    case ALTERNATIVE_PROP_FIRST:
      self->first = g_value_dup_object (value);
      break;

    case ALTERNATIVE_PROP_SECOND:
      self->second = g_value_dup_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_alternative_trigger_get_property (GObject    *gobject,
                                      guint       prop_id,
                                      GValue     *value,
                                      GParamSpec *pspec)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (gobject);

  switch (prop_id)
    {
    case ALTERNATIVE_PROP_FIRST:
      g_value_set_object (value, self->first);
      break;

    case ALTERNATIVE_PROP_SECOND:
      g_value_set_object (value, self->second);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_alternative_trigger_constructed (GObject *gobject)
{
  SitAlternativeTrigger *self = SIT_ALTERNATIVE_TRIGGER (gobject);

  if (self->first == NULL || self->second == NULL)
    {
      g_critical ("Invalid alternative trigger, disabling");
      self->first = g_object_ref (sit_never_trigger_get ());
      self->second = g_object_ref (sit_never_trigger_get ());
    }

  G_OBJECT_CLASS (sit_alternative_trigger_parent_class)->constructed (gobject);
}

static void
sit_alternative_trigger_class_init (SitAlternativeTriggerClass *klass)
{
  SitShortcutTriggerClass *trigger_class = SIT_SHORTCUT_TRIGGER_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->constructed = sit_alternative_trigger_constructed;
  gobject_class->set_property = sit_alternative_trigger_set_property;
  gobject_class->get_property = sit_alternative_trigger_get_property;
  gobject_class->dispose = sit_alternative_trigger_dispose;

  trigger_class->trigger = sit_alternative_trigger_trigger;
  trigger_class->hash = sit_alternative_trigger_hash;
  trigger_class->compare = sit_alternative_trigger_compare;
  trigger_class->print = sit_alternative_trigger_print;
  trigger_class->print_label = sit_alternative_trigger_print_label;

  /**
   * SitAlternativeTrigger:first:
   *
   * The first `SitShortcutTrigger` to check.
   */
  alternative_props[ALTERNATIVE_PROP_FIRST] =
    g_param_spec_object (I_("first"), NULL, NULL,
                         SIT_TYPE_SHORTCUT_TRIGGER,
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_READWRITE);

  /**
   * SitAlternativeTrigger:second:
   *
   * The second `SitShortcutTrigger` to check.
   */
  alternative_props[ALTERNATIVE_PROP_SECOND] =
    g_param_spec_object (I_("second"), NULL, NULL,
                         SIT_TYPE_SHORTCUT_TRIGGER,
                         G_PARAM_STATIC_STRINGS |
                         G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_READWRITE);

  g_object_class_install_properties (gobject_class, ALTERNATIVE_N_PROPS, alternative_props);
}

static void
sit_alternative_trigger_init (SitAlternativeTrigger *self)
{
}

/**
 * sit_alternative_trigger_new:
 * @first: (transfer full): The first trigger that may trigger
 * @second: (transfer full): The second trigger that may trigger
 *
 * Creates a `SitShortcutTrigger` that will trigger whenever
 * either of the two given triggers gets triggered.
 *
 * Note that nesting is allowed, so if you want more than two
 * alternative, create a new alternative trigger for each option.
 *
 * Returns: a new `SitShortcutTrigger`
 */
SitShortcutTrigger *
sit_alternative_trigger_new (SitShortcutTrigger *first,
                             SitShortcutTrigger *second)
{
  SitShortcutTrigger *res;

  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (first), NULL);
  g_return_val_if_fail (SIT_IS_SHORTCUT_TRIGGER (second), NULL);

  res = g_object_new (SIT_TYPE_ALTERNATIVE_TRIGGER,
                      "first", first,
                      "second", second,
                      NULL);

  g_object_unref (first);
  g_object_unref (second);

  return res;
}

/**
 * sit_alternative_trigger_get_first:
 * @self: an alternative `SitShortcutTrigger`
 *
 * Gets the first of the two alternative triggers that may
 * trigger @self.
 *
 * [method@Sit.AlternativeTrigger.get_second] will return
 * the other one.
 *
 * Returns: (transfer none): the first alternative trigger
 */
SitShortcutTrigger *
sit_alternative_trigger_get_first (SitAlternativeTrigger *self)
{
  g_return_val_if_fail (SIT_IS_ALTERNATIVE_TRIGGER (self), NULL);

  return self->first;
}

/**
 * sit_alternative_trigger_get_second:
 * @self: an alternative `SitShortcutTrigger`
 *
 * Gets the second of the two alternative triggers that may
 * trigger @self.
 *
 * [method@Sit.AlternativeTrigger.get_first] will return
 * the other one.
 *
 * Returns: (transfer none): the second alternative trigger
 */
SitShortcutTrigger *
sit_alternative_trigger_get_second (SitAlternativeTrigger *self)
{
  g_return_val_if_fail (SIT_IS_ALTERNATIVE_TRIGGER (self), NULL);

  return self->second;
}
