/* GTK - The GIMP Toolkit
 * Copyright (C) 1998, 2001 Tim Janik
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

#include "config.h"
#include <string.h>
#include <stdlib.h>

#include "sitaccelgroup.h"
#include "sitaccelgroupprivate.h"
#include <glib/gi18n-lib.h>
#include "sitmarshalers.h"
#include "sitprivate.h"

/* --- functions --- */
/**
 * sit_accelerator_valid:
 * @keyval: a SIT keyval
 * @modifiers: modifier mask
 *
 * Determines whether a given keyval and modifier mask constitute
 * a valid keyboard accelerator.
 *
 * For example, the `SIT_KEY_a` keyval plus `SIT_CONTROL_MASK` mask is valid,
 * and matches the “Ctrl+a” accelerator. But, you can't, for instance, use
 * the `SIT_KEY_Control_L` keyval as an accelerator.
 *
 * Returns: true if the accelerator is valid
 */
gboolean
sit_accelerator_valid (guint           keyval,
                       SitModifierType modifiers)
{
  static const guint invalid_accelerator_vals[] = {
    SIT_KEY_Shift_L, SIT_KEY_Shift_R, SIT_KEY_Shift_Lock,
    SIT_KEY_Caps_Lock, SIT_KEY_ISO_Lock, SIT_KEY_Control_L,
    SIT_KEY_Control_R, SIT_KEY_Meta_L, SIT_KEY_Meta_R,
    SIT_KEY_Alt_L, SIT_KEY_Alt_R, SIT_KEY_Super_L, SIT_KEY_Super_R,
    SIT_KEY_Hyper_L, SIT_KEY_Hyper_R, SIT_KEY_ISO_Level3_Shift,
    SIT_KEY_ISO_Next_Group, SIT_KEY_ISO_Prev_Group,
    SIT_KEY_ISO_First_Group, SIT_KEY_ISO_Last_Group,
    SIT_KEY_Mode_switch, SIT_KEY_Num_Lock, SIT_KEY_Multi_key,
    SIT_KEY_Scroll_Lock, SIT_KEY_Sys_Req,
    SIT_KEY_Tab, SIT_KEY_ISO_Left_Tab, SIT_KEY_KP_Tab,
    SIT_KEY_First_Virtual_Screen, SIT_KEY_Prev_Virtual_Screen,
    SIT_KEY_Next_Virtual_Screen, SIT_KEY_Last_Virtual_Screen,
    SIT_KEY_Terminate_Server, SIT_KEY_AudibleBell_Enable,
    0
  };
  static const guint invalid_unmodified_vals[] = {
    SIT_KEY_Up, SIT_KEY_Down, SIT_KEY_Left, SIT_KEY_Right,
    SIT_KEY_KP_Up, SIT_KEY_KP_Down, SIT_KEY_KP_Left, SIT_KEY_KP_Right,
    0
  };
  const guint *ac_val;

  modifiers &= SIT_MODIFIER_MASK;

  if (keyval <= 0xFF)
    return keyval >= 0x20;

  ac_val = invalid_accelerator_vals;
  while (*ac_val)
    {
      if (keyval == *ac_val++)
        return FALSE;
    }

  if (!modifiers)
    {
      ac_val = invalid_unmodified_vals;
      while (*ac_val)
        {
          if (keyval == *ac_val++)
            return FALSE;
        }
    }

  return TRUE;
}

static inline gboolean
is_alt (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'a' || string[1] == 'A') &&
          (string[2] == 'l' || string[2] == 'L') &&
          (string[3] == 't' || string[3] == 'T') &&
          (string[4] == '>'));
}

static inline gboolean
is_ctl (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'c' || string[1] == 'C') &&
          (string[2] == 't' || string[2] == 'T') &&
          (string[3] == 'l' || string[3] == 'L') &&
          (string[4] == '>'));
}

static inline gboolean
is_ctrl (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'c' || string[1] == 'C') &&
          (string[2] == 't' || string[2] == 'T') &&
          (string[3] == 'r' || string[3] == 'R') &&
          (string[4] == 'l' || string[4] == 'L') &&
          (string[5] == '>'));
}

static inline gboolean
is_shft (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 's' || string[1] == 'S') &&
          (string[2] == 'h' || string[2] == 'H') &&
          (string[3] == 'f' || string[3] == 'F') &&
          (string[4] == 't' || string[4] == 'T') &&
          (string[5] == '>'));
}

static inline gboolean
is_shift (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 's' || string[1] == 'S') &&
          (string[2] == 'h' || string[2] == 'H') &&
          (string[3] == 'i' || string[3] == 'I') &&
          (string[4] == 'f' || string[4] == 'F') &&
          (string[5] == 't' || string[5] == 'T') &&
          (string[6] == '>'));
}

static inline gboolean
is_control (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'c' || string[1] == 'C') &&
          (string[2] == 'o' || string[2] == 'O') &&
          (string[3] == 'n' || string[3] == 'N') &&
          (string[4] == 't' || string[4] == 'T') &&
          (string[5] == 'r' || string[5] == 'R') &&
          (string[6] == 'o' || string[6] == 'O') &&
          (string[7] == 'l' || string[7] == 'L') &&
          (string[8] == '>'));
}

static inline gboolean
is_meta (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'm' || string[1] == 'M') &&
          (string[2] == 'e' || string[2] == 'E') &&
          (string[3] == 't' || string[3] == 'T') &&
          (string[4] == 'a' || string[4] == 'A') &&
          (string[5] == '>'));
}

static inline gboolean
is_super (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 's' || string[1] == 'S') &&
          (string[2] == 'u' || string[2] == 'U') &&
          (string[3] == 'p' || string[3] == 'P') &&
          (string[4] == 'e' || string[4] == 'E') &&
          (string[5] == 'r' || string[5] == 'R') &&
          (string[6] == '>'));
}

static inline gboolean
is_hyper (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'h' || string[1] == 'H') &&
          (string[2] == 'y' || string[2] == 'Y') &&
          (string[3] == 'p' || string[3] == 'P') &&
          (string[4] == 'e' || string[4] == 'E') &&
          (string[5] == 'r' || string[5] == 'R') &&
          (string[6] == '>'));
}

static inline gboolean
is_primary (const char *string)
{
  return ((string[0] == '<') &&
          (string[1] == 'p' || string[1] == 'P') &&
          (string[2] == 'r' || string[2] == 'R') &&
          (string[3] == 'i' || string[3] == 'I') &&
          (string[4] == 'm' || string[4] == 'M') &&
          (string[5] == 'a' || string[5] == 'A') &&
          (string[6] == 'r' || string[6] == 'R') &&
          (string[7] == 'y' || string[7] == 'Y') &&
          (string[8] == '>'));
}

static inline gboolean
is_keycode (const char *string)
{
  return (string[0] == '0' &&
          string[1] == 'x' &&
          g_ascii_isxdigit (string[2]) &&
          g_ascii_isxdigit (string[3]));
}

/**
 * sit_accelerator_parse_with_keycode:
 * @accelerator: string representing an accelerator
 * @display: (nullable): the `SitDisplay` to look up @accelerator_codes in
 * @accelerator_key: (out) (optional): return location for accelerator keyval
 * @accelerator_codes: (out) (array zero-terminated=1) (transfer full) (optional):
 *   return location for accelerator keycodes
 * @accelerator_mods: (out) (optional): return location for accelerator
 *   modifier mask
 *
 * Parses a string representing an accelerator.
 *
 * This is similar to [func@Sit.accelerator_parse] but handles keycodes as
 * well. This is only useful for system-level components, applications should
 * use [func@Sit.accelerator_parse] instead.
 *
 * If @accelerator_codes is given and the result stored in it is non-%NULL,
 * the result must be freed with g_free().
 *
 * If a keycode is present in the accelerator and no @accelerator_codes
 * is given, the parse will fail.
 *
 * If the parse fails, @accelerator_key, @accelerator_mods and
 * @accelerator_codes will be set to 0 (zero).
 *
 * Returns: true if parsing succeeded
 */
gboolean
sit_accelerator_parse_with_keycode (const char      *accelerator,
                                    SitDisplay      *display,
                                    guint           *accelerator_key,
                                    guint          **accelerator_codes,
                                    SitModifierType *accelerator_mods)
{
  guint keyval;
  SitModifierType mods;
  int len;
  gboolean error;

  if (accelerator_key)
    *accelerator_key = 0;
  if (accelerator_mods)
    *accelerator_mods = 0;
  if (accelerator_codes)
    *accelerator_codes = NULL;

  g_return_val_if_fail (accelerator != NULL, FALSE);

  if (!display)
    display = sit_display_get_default ();

  error = FALSE;
  keyval = 0;
  mods = 0;
  len = strlen (accelerator);
  while (len)
    {
      if (*accelerator == '<')
        {
          if (len >= 9 && is_primary (accelerator))
            {
              accelerator += 9;
              len -= 9;
              mods |= SIT_CONTROL_MASK;
            }
          else if (len >= 9 && is_control (accelerator))
            {
              accelerator += 9;
              len -= 9;
              mods |= SIT_CONTROL_MASK;
            }
          else if (len >= 7 && is_shift (accelerator))
            {
              accelerator += 7;
              len -= 7;
              mods |= SIT_SHIFT_MASK;
            }
          else if (len >= 6 && is_shft (accelerator))
            {
              accelerator += 6;
              len -= 6;
              mods |= SIT_SHIFT_MASK;
            }
          else if (len >= 6 && is_ctrl (accelerator))
            {
              accelerator += 6;
              len -= 6;
              mods |= SIT_CONTROL_MASK;
            }
          else if (len >= 5 && is_ctl (accelerator))
            {
              accelerator += 5;
              len -= 5;
              mods |= SIT_CONTROL_MASK;
            }
          else if (len >= 5 && is_alt (accelerator))
            {
              accelerator += 5;
              len -= 5;
              mods |= SIT_ALT_MASK;
            }
          else if (len >= 6 && is_meta (accelerator))
            {
              accelerator += 6;
              len -= 6;
              mods |= SIT_META_MASK;
            }
          else if (len >= 7 && is_hyper (accelerator))
            {
              accelerator += 7;
              len -= 7;
              mods |= SIT_HYPER_MASK;
            }
          else if (len >= 7 && is_super (accelerator))
            {
              accelerator += 7;
              len -= 7;
              mods |= SIT_SUPER_MASK;
            }
          else
            {
              char last_ch;

              last_ch = *accelerator;
              while (last_ch && last_ch != '>')
                {
                  accelerator += 1;
                  len -= 1;
                  last_ch = *accelerator;
                }

              if (!last_ch)
                {
                  /* The opened '<' has never been closed with '>' */
                  error = TRUE;
                  goto out;
                }
            }
        }
      else
        {
          if (len >= 4 && is_keycode (accelerator))
            {
               char keystring[5];
               char *endptr;
               int tmp_keycode;

               memcpy (keystring, accelerator, 4);
               keystring [4] = '\000';

               tmp_keycode = strtol (keystring, &endptr, 16);

               if (endptr == NULL || *endptr != '\000')
                 {
                   error = TRUE;
                   goto out;
                 }
               else if (accelerator_codes != NULL)
                 {
                   /* 0x00 is an invalid keycode too. */
                   if (tmp_keycode == 0)
                     {
                       error = TRUE;
                       goto out;
                     }
                   else
                     {
                       *accelerator_codes = g_new0 (guint, 2);
                       (*accelerator_codes)[0] = tmp_keycode;
                     }
                 }
               else
                 {
                   /* There was a keycode in the string, but
                    * we cannot store it, so we have an error */
                   error = TRUE;
                   goto out;
                 }
            }
          else
            {
              keyval = sit_keyval_from_name (accelerator);
              if (keyval == SIT_KEY_VoidSymbol)
                {
                  error = TRUE;
                  goto out;
                }
            }

          if (keyval && accelerator_codes != NULL)
            {
              SitKeymapKey *keys;
              int n_keys, i, j;

              if (!sit_display_map_keyval (display, keyval, &keys, &n_keys))
                {
                  /* Not in keymap */
                  error = TRUE;
                  goto out;
                }
              else
                {
                  *accelerator_codes = g_new0 (guint, n_keys + 1);

                  /* Prefer level-0 group-0 keys to modified keys */
                  for (i = 0, j = 0; i < n_keys; ++i)
                    {
                      if (keys[i].level == 0 && keys[i].group == 0)
                        (*accelerator_codes)[j++] = keys[i].keycode;
                    }

                  /* No level-0 group-0 keys? Find in the whole group-0 */
                  if (j == 0)
                    {
                      for (i = 0, j = 0; i < n_keys; ++i)
                        {
                          if (keys[i].group == 0)
                            (*accelerator_codes)[j++] = keys[i].keycode;
                        }
                    }

                  /* Still nothing? Try in other groups */
                  if (j == 0)
                    {
                      for (i = 0, j = 0; i < n_keys; ++i)
                        (*accelerator_codes)[j++] = keys[i].keycode;
                    }

                  if (j == 0)
                    {
                      g_free (*accelerator_codes);
                      *accelerator_codes = NULL;
                      /* Not in keymap */
                      error = TRUE;
                      goto out;
                    }
                  g_free (keys);
                }
            }

          accelerator += len;
          len -= len;
        }
    }

out:
  if (error)
    keyval = mods = 0;

  if (accelerator_key)
    *accelerator_key = sit_keyval_to_lower (keyval);
  if (accelerator_mods)
    *accelerator_mods = mods;

  return !error;
}

/**
 * sit_accelerator_parse:
 * @accelerator: string representing an accelerator
 * @accelerator_key: (out) (optional): return location for accelerator keyval
 * @accelerator_mods: (out) (optional): return location for accelerator
 *   modifier mask
 *
 * Parses a string representing an accelerator.
 *
 * The format looks like “`<Control>a`” or “`<Shift><Alt>F1`”.
 *
 * The parser is fairly liberal and allows lower or upper case, and also
 * abbreviations such as “`<Ctl>`” and “`<Ctrl>`”.
 *
 * Key names are parsed using [func@Sit.keyval_from_name]. For character keys
 * the name is not the symbol, but the lowercase name, e.g. one would use
 * “`<Ctrl>minus`” instead of “`<Ctrl>-`”.
 *
 * Modifiers are enclosed in angular brackets `<>`, and match the
 * [flags@Sit.ModifierType] mask:
 *
 * - `<Shift>` for `SIT_SHIFT_MASK`
 * - `<Ctrl>` for `SIT_CONTROL_MASK`
 * - `<Alt>` for `SIT_ALT_MASK`
 * - `<Meta>` for `SIT_META_MASK`
 * - `<Super>` for `SIT_SUPER_MASK`
 * - `<Hyper>` for `SIT_HYPER_MASK`
 *
 * If the parse operation fails, @accelerator_key and @accelerator_mods will
 * be set to 0 (zero).
 *
 * Returns: whether parsing succeeded
 */
gboolean
sit_accelerator_parse (const char      *accelerator,
                       guint           *accelerator_key,
                       SitModifierType *accelerator_mods)
{
  return sit_accelerator_parse_with_keycode (accelerator, NULL, accelerator_key, NULL, accelerator_mods);
}

/**
 * sit_accelerator_name_with_keycode:
 * @display: (nullable): a `SitDisplay`
 * @accelerator_key: accelerator keyval
 * @keycode: accelerator keycode
 * @accelerator_mods: accelerator modifier mask
 *
 * Converts an accelerator keyval and modifier mask
 * into a string that can be parsed by [func@Sit.accelerator_parse_with_keycode].
 *
 * This is similar to [func@Sit.accelerator_name] but handling keycodes.
 * This is only useful for system-level components, applications
 * should use [func@Sit.accelerator_name] instead.
 *
 * Returns: a newly allocated accelerator name.
 */
char *
sit_accelerator_name_with_keycode (SitDisplay      *display,
                                   guint            accelerator_key,
                                   guint            keycode,
                                   SitModifierType  accelerator_mods)
{
  char *sit_name;

  sit_name = sit_accelerator_name (accelerator_key, accelerator_mods);

  if (!accelerator_key)
    {
      char *name;
      name = g_strdup_printf ("%s0x%02x", sit_name, keycode);
      g_free (sit_name);
      return name;
    }

  return sit_name;
}

/**
 * sit_accelerator_name:
 * @accelerator_key: accelerator keyval
 * @accelerator_mods: accelerator modifier mask
 *
 * Converts an accelerator keyval and modifier mask into a string
 * that can be parsed by [func@Sit.accelerator_parse].
 *
 * For example, if you pass in `SIT_KEY_q` and `SIT_CONTROL_MASK`,
 * this function returns `<Control>q`.
 *
 * If you need to display accelerators in the user interface,
 * see [func@Sit.accelerator_get_label].
 *
 * Returns: (transfer full): a newly-allocated accelerator name
 */
char *
sit_accelerator_name (guint           accelerator_key,
                      SitModifierType accelerator_mods)
{
#define TXTLEN(s) sizeof (s) - 1
  static const struct {
    guint mask;
    const char *text;
    gsize text_len;
  } mask_text[] = {
    { SIT_SHIFT_MASK,   "<Shift>",   TXTLEN ("<Shift>") },
    { SIT_CONTROL_MASK, "<Control>", TXTLEN ("<Control>") },
    { SIT_ALT_MASK,     "<Alt>",     TXTLEN ("<Alt>") },
    { SIT_META_MASK,    "<Meta>",    TXTLEN ("<Meta>") },
    { SIT_SUPER_MASK,   "<Super>",   TXTLEN ("<Super>") },
    { SIT_HYPER_MASK,   "<Hyper>",   TXTLEN ("<Hyper>") }
  };
#undef TXTLEN
  SitModifierType saved_mods;
  guint l;
  guint name_len;
  const char *keyval_name;
  char *accelerator;
  int i;

  accelerator_mods &= SIT_MODIFIER_MASK;

  keyval_name = sit_keyval_name (sit_keyval_to_lower (accelerator_key));
  if (!keyval_name)
    keyval_name = "";

  name_len = strlen (keyval_name);

  saved_mods = accelerator_mods;
  for (i = 0; i < G_N_ELEMENTS (mask_text); i++)
    {
      if (accelerator_mods & mask_text[i].mask)
        name_len += mask_text[i].text_len;
    }

  if (name_len == 0)
    return g_strdup (keyval_name);

  name_len += 1; /* NUL byte */
  accelerator = g_new (char, name_len);

  accelerator_mods = saved_mods;
  l = 0;
  for (i = 0; i < G_N_ELEMENTS (mask_text); i++)
    {
      if (accelerator_mods & mask_text[i].mask)
        {
          strcpy (accelerator + l, mask_text[i].text);
          l += mask_text[i].text_len;
        }
    }

  strcpy (accelerator + l, keyval_name);
  accelerator[name_len - 1] = '\0';

  return accelerator;
}

/**
 * sit_accelerator_get_label_with_keycode:
 * @display: (nullable): a `SitDisplay`
 * @accelerator_key: accelerator keyval
 * @keycode: accelerator keycode
 * @accelerator_mods: accelerator modifier mask
 *
 * Converts an accelerator keyval and modifier mask
 * into a string that can be displayed to the user.
 *
 * The string may be translated.
 *
 * This function is similar to [func@Sit.accelerator_get_label],
 * but handling keycodes. This is only useful for system-level
 * components, applications should use [func@Sit.accelerator_get_label]
 * instead.
 *
 * Returns: (transfer full): a newly-allocated string representing the accelerator
 */
char *
sit_accelerator_get_label_with_keycode (SitDisplay      *display,
                                        guint            accelerator_key,
                                        guint            keycode,
                                        SitModifierType  accelerator_mods)
{
  char *sit_label;

  sit_label = sit_accelerator_get_label (accelerator_key, accelerator_mods);

  if (!accelerator_key)
    {
      char *label;
      label = g_strdup_printf ("%s0x%02x", sit_label, keycode);
      g_free (sit_label);
      return label;
    }

  return sit_label;
}

/* Underscores in key names are better displayed as spaces
 * E.g., Page_Up should be “Page Up”.
 *
 * Some keynames also have prefixes that are not suitable
 * for display, e.g XF86AudioMute, so strip those out, too.
 *
 * This function is only called on untranslated keynames,
 * so no need to be UTF-8 safe.
 */
static void
append_without_underscores (GString    *s,
                            const char *str)
{
  const char *p;

  if (g_str_has_prefix (str, "XF86"))
    p = str + 4;
  else if (g_str_has_prefix (str, "ISO_"))
    p = str + 4;
  else
    p = str;

  for ( ; *p; p++)
    {
      if (*p == '_')
        g_string_append_c (s, ' ');
      else
        g_string_append_c (s, *p);
    }
}

/* On Mac, if the key has symbolic representation (e.g. arrow keys),
 * append it to gstring and return TRUE; otherwise return FALSE.
 * See http://docs.info.apple.com/article.html?path=Mac/10.5/en/cdb_symbs.html
 * for the list of special keys. */
static gboolean
append_keyval_symbol (guint    accelerator_key,
                      GString *gstring)
{
  return FALSE;
}

static void
append_separator (GString *string)
{
  g_string_append (string, "+");
}

/**
 * sit_accelerator_get_label:
 * @accelerator_key: accelerator keyval
 * @accelerator_mods: accelerator modifier mask
 *
 * Converts an accelerator keyval and modifier mask into a string
 * which can be used to represent the accelerator to the user.
 *
 * Returns: (transfer full): a newly-allocated string representing the accelerator
 */
char *
sit_accelerator_get_label (guint           accelerator_key,
                           SitModifierType accelerator_mods)
{
  GString *gstring;

  gstring = g_string_new (NULL);

  sit_accelerator_print_label (gstring, accelerator_key, accelerator_mods);

  return g_string_free (gstring, FALSE);
}

void
sit_accelerator_print_label (GString        *gstring,
                             guint           accelerator_key,
                             SitModifierType accelerator_mods)
{
  gboolean seen_mod = FALSE;
  gunichar ch;

  if (accelerator_mods & SIT_SHIFT_MASK)
    {
      /* This is the text that should appear next to menu accelerators
       * that use the shift key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Shift"));
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_CONTROL_MASK)
    {
      if (seen_mod)
        append_separator (gstring);

      /* This is the text that should appear next to menu accelerators
       * that use the control key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Ctrl"));
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_ALT_MASK)
    {
      if (seen_mod)
        append_separator (gstring);

      /* This is the text that should appear next to menu accelerators
       * that use the alt key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Alt"));
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_SUPER_MASK)
    {
      if (seen_mod)
        append_separator (gstring);

      /* This is the text that should appear next to menu accelerators
       * that use the super key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Super"));
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_HYPER_MASK)
    {
      if (seen_mod)
        append_separator (gstring);

      /* This is the text that should appear next to menu accelerators
       * that use the hyper key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Hyper"));
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_META_MASK)
    {
      if (seen_mod)
        append_separator (gstring);

      /* This is the text that should appear next to menu accelerators
       * that use the meta key. If the text on this key isn't typically
       * translated on keyboards used for your language, don't translate
       * this.
       */
      g_string_append (gstring, C_("keyboard label", "Meta"));
      seen_mod = TRUE;
    }

  ch = sit_keyval_to_unicode (accelerator_key);
  if (ch && (ch == ' ' || g_unichar_isgraph (ch)))
    {
      if (seen_mod)
        append_separator (gstring);

      if (accelerator_key >= SIT_KEY_KP_Space &&
          accelerator_key <= SIT_KEY_KP_9)
        {
          /* Translators: "KP" means "numeric key pad". This string will
           * be used in accelerators such as "Ctrl+Shift+KP 1" in menus,
           * and therefore the translation needs to be very short.
           */
          g_string_append (gstring, C_("keyboard label", "KP"));
          g_string_append (gstring, " ");
        }

      switch (ch)
        {
        case ' ':
          g_string_append (gstring, C_("keyboard label", "Space"));
          break;
        case '\\':
          g_string_append (gstring, C_("keyboard label", "Backslash"));
          break;
        default:
          g_string_append_unichar (gstring, g_unichar_toupper (ch));
          break;
        }
    }
  else if (!append_keyval_symbol (accelerator_key, gstring))
    {
      const char *tmp;

      tmp = sit_keyval_name (sit_keyval_to_lower (accelerator_key));
      if (tmp != NULL)
        {
          if (seen_mod)
            append_separator (gstring);

          if (tmp[0] != 0 && tmp[1] == 0)
            g_string_append_c (gstring, g_ascii_toupper (tmp[0]));
          else
            {
              const char *str;
              str = g_dpgettext2 (GETTEXT_PACKAGE, "keyboard label", tmp);
              if (str == tmp)
                append_without_underscores (gstring, tmp);
              else
                g_string_append (gstring, str);
            }
        }
    }
}

/* See https://www.w3.org/TR/uievents-key/#named-key-attribute-values for the
 * list of WAI-ARIA named key attribute values. */
static const gchar *
keyval_get_accessible_name (guint accelerator_key)
{
  switch (accelerator_key)
  {
    case SIT_KEY_Alt_L:
    case SIT_KEY_Alt_R:
      return "Alt";

    case SIT_KEY_Mode_switch:
    case SIT_KEY_ISO_Level3_Shift:
    case SIT_KEY_ISO_Level3_Latch:
    case SIT_KEY_ISO_Level3_Lock:
    case SIT_KEY_ISO_Level5_Shift:
    case SIT_KEY_ISO_Level5_Latch:
    case SIT_KEY_ISO_Level5_Lock:
      return "AltGraph";

    case SIT_KEY_Caps_Lock:
      return "CapsLock";

    case SIT_KEY_Control_L:
    case SIT_KEY_Control_R:
      return "Control";

    /* Firefox treats these as "Alt" */
    case SIT_KEY_Meta_L:
    case SIT_KEY_Meta_R:
      return "Meta";

    case SIT_KEY_Num_Lock:
      return "NumLock";

    case SIT_KEY_Scroll_Lock:
      return "ScrollLock";

    case SIT_KEY_Shift_L:
    case SIT_KEY_Shift_R:
    case SIT_KEY_Shift_Lock:
      return "Shift";

    /* Firefox treats these as "Meta" */
    case SIT_KEY_Super_L:
    case SIT_KEY_Super_R:
      return "Super";

    /* Firefox treats these as "Meta" */
    case SIT_KEY_Hyper_L:
    case SIT_KEY_Hyper_R:
      return "Hyper";

    case SIT_KEY_Return:
    case SIT_KEY_KP_Enter:
    case SIT_KEY_ISO_Enter:
    case SIT_KEY_3270_Enter:
      return "Enter";

    case SIT_KEY_Tab:
    case SIT_KEY_ISO_Left_Tab:
    case SIT_KEY_KP_Tab:
      return "Tab";

    case SIT_KEY_Down:
    case SIT_KEY_KP_Down:
      return "ArrowDown";

    case SIT_KEY_Left:
    case SIT_KEY_KP_Left:
      return "ArrowLeft";

    case SIT_KEY_Right:
    case SIT_KEY_KP_Right:
      return "ArrowRight";

    case SIT_KEY_Up:
    case SIT_KEY_KP_Up:
      return "ArrowUp";

    case SIT_KEY_End:
    case SIT_KEY_KP_End:
      return "End";

    case SIT_KEY_Home:
    case SIT_KEY_KP_Home:
      return "Home";

    case SIT_KEY_Page_Down:
    case SIT_KEY_KP_Page_Down:
      return "PageDown";

    case SIT_KEY_Page_Up:
    case SIT_KEY_KP_Page_Up:
      return "PageUp";

    case SIT_KEY_BackSpace:
      return "Backspace";

    case SIT_KEY_Clear:
      return "Clear";

    case SIT_KEY_Copy:
      return "Copy";

    case SIT_KEY_3270_CursorSelect:
      return "CrSel";

    case SIT_KEY_Cut:
      return "Cut";

    case SIT_KEY_Delete:
    case SIT_KEY_KP_Delete:
      return "Delete";

    case SIT_KEY_3270_EraseEOF:
      return "EraseEof";

    case SIT_KEY_3270_ExSelect:
      return "ExSel";

    case SIT_KEY_Insert:
    case SIT_KEY_KP_Insert:
      return "Insert";

    case SIT_KEY_Paste:
      return "Paste";

    case SIT_KEY_Redo:
      return "Redo";

    case SIT_KEY_Undo:
      return "Undo";

    case SIT_KEY_3270_Attn:
      return "Attn";

    case SIT_KEY_Cancel:
      return "Cancel";

    case SIT_KEY_Menu:
      return "ContextMenu";

    case SIT_KEY_Escape:
      return "Escape";

    case SIT_KEY_Execute:
      return "Execute";

    case SIT_KEY_Find:
      return "Find";

    case SIT_KEY_Help:
      return "Help";

    case SIT_KEY_Pause:
    case SIT_KEY_Break:
      return "Pause";

    case SIT_KEY_3270_Play:
      return "Play";

    case SIT_KEY_Select:
      return "Select";

    case SIT_KEY_ZoomIn:
      return "ZoomIn";

    case SIT_KEY_ZoomOut:
      return "ZoomOut";

    case SIT_KEY_MonBrightnessDown:
      return "BrightnessDown";

    case SIT_KEY_MonBrightnessUp:
      return "BrightnessUp";

    case SIT_KEY_Eject:
      return "Eject";

    case SIT_KEY_LogOff:
      return "LogOff";

    case SIT_KEY_PowerDown:
    case SIT_KEY_PowerOff:
      return "PowerOff";

    case SIT_KEY_3270_PrintScreen:
    case SIT_KEY_Print:
    case SIT_KEY_Sys_Req:
      return "PrintScreen";

    case SIT_KEY_Hibernate:
      return "Hibernate";

    case SIT_KEY_Standby:
    case SIT_KEY_Suspend:
    case SIT_KEY_Sleep:
      return "Standby";

    case SIT_KEY_WakeUp:
      return "WakeUp";

    case SIT_KEY_MultipleCandidate:
      return "AllCandidates";

    case SIT_KEY_Eisu_Shift:
    case SIT_KEY_Eisu_toggle:
      return "Alphanumeric";

    case SIT_KEY_Codeinput:
      return "CodeInput";

    case SIT_KEY_Multi_key:
      return "Compose";

    case SIT_KEY_Henkan:
      return "Convert";

    case SIT_KEY_dead_grave:
    case SIT_KEY_dead_acute:
    case SIT_KEY_dead_circumflex:
    case SIT_KEY_dead_tilde:
    case SIT_KEY_dead_macron:
    case SIT_KEY_dead_breve:
    case SIT_KEY_dead_abovedot:
    case SIT_KEY_dead_diaeresis:
    case SIT_KEY_dead_abovering:
    case SIT_KEY_dead_doubleacute:
    case SIT_KEY_dead_caron:
    case SIT_KEY_dead_cedilla:
    case SIT_KEY_dead_ogonek:
    case SIT_KEY_dead_iota:
    case SIT_KEY_dead_voiced_sound:
    case SIT_KEY_dead_semivoiced_sound:
    case SIT_KEY_dead_belowdot:
    case SIT_KEY_dead_hook:
    case SIT_KEY_dead_horn:
    case SIT_KEY_dead_stroke:
    case SIT_KEY_dead_abovecomma:
    case SIT_KEY_dead_abovereversedcomma:
    case SIT_KEY_dead_doublegrave:
    case SIT_KEY_dead_belowring:
    case SIT_KEY_dead_belowmacron:
    case SIT_KEY_dead_belowcircumflex:
    case SIT_KEY_dead_belowtilde:
    case SIT_KEY_dead_belowbreve:
    case SIT_KEY_dead_belowdiaeresis:
    case SIT_KEY_dead_invertedbreve:
    case SIT_KEY_dead_belowcomma:
    case SIT_KEY_dead_currency:
    case SIT_KEY_dead_a:
    case SIT_KEY_dead_A:
    case SIT_KEY_dead_e:
    case SIT_KEY_dead_E:
    case SIT_KEY_dead_i:
    case SIT_KEY_dead_I:
    case SIT_KEY_dead_o:
    case SIT_KEY_dead_O:
    case SIT_KEY_dead_u:
    case SIT_KEY_dead_U:
    case SIT_KEY_dead_small_schwa:
    case SIT_KEY_dead_capital_schwa:
    case SIT_KEY_dead_greek:
      return "Dead";

    case SIT_KEY_ISO_First_Group:
      return "GroupFirst";

    case SIT_KEY_ISO_Last_Group:
      return "GroupLast";

    case SIT_KEY_ISO_Next_Group:
      return "GroupNext";

    case SIT_KEY_ISO_Prev_Group:
      return "GroupPrevious";

    case SIT_KEY_Muhenkan:
      return "NonConvert";

    case SIT_KEY_PreviousCandidate:
      return "PreviousCandidate";

    case SIT_KEY_SingleCandidate:
      return "SingleCandidate";

    case SIT_KEY_Hankaku:
      return "Hankaku";

    case SIT_KEY_Hiragana:
      return "Hiragana";

    case SIT_KEY_Hiragana_Katakana:
      return "HiraganaKatakana";

    case SIT_KEY_Kana_Lock:
    case SIT_KEY_Kana_Shift:
      return "KanaMode";

    case SIT_KEY_Kanji:
      return "KanjiMode";

    case SIT_KEY_Katakana:
      return "Katakana";

    case SIT_KEY_Romaji:
      return "Romaji";

    case SIT_KEY_Zenkaku:
      return "Zenkaku";

    case SIT_KEY_Zenkaku_Hankaku:
      return "ZenkakuHankaku";

    case SIT_KEY_F1:
    case SIT_KEY_KP_F1:
      return "F1";

    case SIT_KEY_F2:
    case SIT_KEY_KP_F2:
      return "F2";

    case SIT_KEY_F3:
    case SIT_KEY_KP_F3:
      return "F3";

    case SIT_KEY_F4:
    case SIT_KEY_KP_F4:
      return "F4";

    case SIT_KEY_F5:
      return "F5";

    case SIT_KEY_F6:
      return "F6";

    case SIT_KEY_F7:
      return "F7";

    case SIT_KEY_F8:
      return "F8";

    case SIT_KEY_F9:
      return "F9";

    case SIT_KEY_F10:
      return "F10";

    case SIT_KEY_F11:
      return "F11";

    case SIT_KEY_F12:
      return "F12";

    case SIT_KEY_F13:
      return "F13";

    case SIT_KEY_F14:
      return "F14";

    case SIT_KEY_F15:
      return "F15";

    case SIT_KEY_F16:
      return "F16";

    case SIT_KEY_F17:
      return "F17";

    case SIT_KEY_F18:
      return "F18";

    case SIT_KEY_F19:
      return "F19";

    case SIT_KEY_F20:
      return "F20";

    case SIT_KEY_F21:
      return "F21";

    case SIT_KEY_F22:
      return "F22";

    case SIT_KEY_F23:
      return "F23";

    case SIT_KEY_F24:
      return "F24";

    case SIT_KEY_F25:
      return "F25";

    case SIT_KEY_F26:
      return "F26";

    case SIT_KEY_F27:
      return "F27";

    case SIT_KEY_F28:
      return "F28";

    case SIT_KEY_F29:
      return "F29";

    case SIT_KEY_F30:
      return "F30";

    case SIT_KEY_F31:
      return "F31";

    case SIT_KEY_F32:
      return "F32";

    case SIT_KEY_F33:
      return "F33";

    case SIT_KEY_F34:
      return "F34";

    case SIT_KEY_F35:
      return "F35";

    case SIT_KEY_Close:
      return "Close";

    case SIT_KEY_MailForward:
      return "MailForward";

    case SIT_KEY_Reply:
      return "MailReply";

    case SIT_KEY_Send:
      return "MailSend";

    case SIT_KEY_AudioForward:
      return "MediaFastForward";

    case SIT_KEY_AudioPause:
      return "MediaPause";

    case SIT_KEY_AudioPlay:
      return "MediaPlay";

    case SIT_KEY_AudioRecord:
      return "MediaRecord";

    case SIT_KEY_AudioRewind:
      return "MediaRewind";

    case SIT_KEY_AudioStop:
      return "MediaStop";

    case SIT_KEY_AudioNext:
      return "MediaTrackNext";

    case SIT_KEY_AudioPrev:
      return "MediaTrackPrevious";

    case SIT_KEY_New:
      return "New";

    case SIT_KEY_Open:
      return "Open";

    case SIT_KEY_Save:
      return "Save";

    case SIT_KEY_Spell:
      return "SpellCheck";

    case SIT_KEY_AudioLowerVolume:
      return "AudioVolumeDown";

    case SIT_KEY_AudioRaiseVolume:
      return "AudioVolumeUp";

    case SIT_KEY_AudioMute:
      return "AudioVolumeMute";

    case SIT_KEY_Calculator:
      return "LaunchCalculator";

    case SIT_KEY_Calendar:
      return "LaunchCalendar";

    case SIT_KEY_Mail:
      return "LaunchMail";

    case SIT_KEY_CD:
    case SIT_KEY_Video:
    case SIT_KEY_AudioMedia:
      return "LaunchMediaPlayer";

    case SIT_KEY_Music:
      return "LaunchMusicPlayer";

    case SIT_KEY_MyComputer:
    case SIT_KEY_Explorer:
      return "LaunchMyComputer";

    case SIT_KEY_ScreenSaver:
      return "LaunchScreenSaver";

    case SIT_KEY_Excel:
      return "LaunchSpreadsheet";

    case SIT_KEY_WWW:
      return "LaunchWebBrowser";

    case SIT_KEY_WebCam:
      return "LaunchWebCam";

    case SIT_KEY_Word:
      return "LaunchWordProcessor";

    case SIT_KEY_Launch0:
      return "LaunchApplication1";

    case SIT_KEY_Launch1:
      return "LaunchApplication2";

    case SIT_KEY_Launch2:
      return "LaunchApplication3";

    case SIT_KEY_Launch3:
      return "LaunchApplication4";

    case SIT_KEY_Launch4:
      return "LaunchApplication5";

    case SIT_KEY_Launch5:
      return "LaunchApplication6";

    case SIT_KEY_Launch6:
      return "LaunchApplication7";

    case SIT_KEY_Launch7:
      return "LaunchApplication8";

    case SIT_KEY_Launch8:
      return "LaunchApplication9";

    case SIT_KEY_Launch9:
      return "LaunchApplication10";

    case SIT_KEY_LaunchA:
      return "LaunchApplication11";

    case SIT_KEY_LaunchB:
      return "LaunchApplication12";

    case SIT_KEY_LaunchC:
      return "LaunchApplication13";

    case SIT_KEY_LaunchD:
      return "LaunchApplication14";

    case SIT_KEY_LaunchE:
      return "LaunchApplication15";

    case SIT_KEY_LaunchF:
      return "LaunchApplication16";

    case SIT_KEY_Back:
      return "BrowserBack";

    case SIT_KEY_Forward:
      return "BrowserForward";

    case SIT_KEY_HomePage:
      return "BrowserHome";

    case SIT_KEY_Refresh:
    case SIT_KEY_Reload:
      return "BrowserRefresh";

    case SIT_KEY_Search:
      return "BrowserSearch";

    case SIT_KEY_Stop:
      return "BrowserStop";

    case SIT_KEY_Red:
      return "ColorF0Red";

    case SIT_KEY_Green:
      return "ColorF1Green";

    case SIT_KEY_Yellow:
      return "ColorF2Yellow";

    case SIT_KEY_Blue:
      return "ColorF3Blue";

    case SIT_KEY_BrightnessAdjust:
      return "Dimmer";

    case SIT_KEY_AudioRandomPlay:
      return "RandomToggle";

    case SIT_KEY_Subtitle:
      return "Subtitle";

    case SIT_KEY_Next_VMode:
      return "VideoModeNext";

    default:
      return NULL;
  }
}

static gboolean
append_keyval_accessible_graph (guint    accelerator_key,
                                GString *gstring)
{
  gunichar ch;

  ch = sit_keyval_to_unicode (accelerator_key);
  if (ch == ' ')
    {
      /* The [WAI-ARIA](https://www.w3.org/TR/wai-aria/#aria-keyshortcuts)
       * reference states that "Space" is used for the spacebar.
       */
      g_string_append (gstring, "Space");
      return TRUE;
    }
  else if (ch && g_unichar_isgraph (ch))
    {
      g_string_append_unichar (gstring, g_unichar_toupper (ch));
      return TRUE;
    }
  else
    {
      return FALSE;
    }
}

/* See https://www.w3.org/TR/uievents-key/#named-key-attribute-values for the
 * list of WAI-ARIA named key attribute values. */
static gboolean
append_keyval_accessible_name (guint    accelerator_key,
                               GString *gstring)
{
  const gchar *name;

  name = keyval_get_accessible_name (accelerator_key);
  if (name != NULL)
    {
      g_string_append (gstring, name);
      return TRUE;
    }

    return FALSE;
}
/**
 * sit_accelerator_get_accessible_label:
 * @accelerator_key: accelerator keyval
 * @accelerator_mods: accelerator modifier mask
 *
 * Generates an accessible description of an accelerator.
 *
 * This function is similar to [func@Sit.accelerator_get_label] but it is meant
 * for accessibility layers labels rather than user-facing labels. The output
 * of this function is fit for [enum@Sit.AccessibleProperty.KEY_SHORTCUTS].
 *
 * For more information, see the [WAI-ARIA](https://www.w3.org/TR/wai-aria/#aria-keyshortcuts)
 * reference.
 *
 * Returns: (transfer full): a newly-allocated string representing the accelerator
 *
 * Since: 4.22
 */
char *
sit_accelerator_get_accessible_label (guint           accelerator_key,
                                      SitModifierType accelerator_mods)
{
  GString *gstring;
  gboolean seen_mod = FALSE;

  gstring = g_string_new (NULL);

  if (accelerator_mods & SIT_SHIFT_MASK)
    {
      g_string_append (gstring, "Shift");
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_CONTROL_MASK)
    {
      if (seen_mod)
        g_string_append (gstring, "+");

      g_string_append (gstring, "Control");
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_ALT_MASK)
    {
      if (seen_mod)
        g_string_append (gstring, "+");

      g_string_append (gstring, "Alt");
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_SUPER_MASK)
    {
      if (seen_mod)
        g_string_append (gstring, "+");

      /* According to the [WAI-ARIA](https://www.w3.org/TR/uievents-key/#:~:text="Super")
       * reference, "Super" is considered a legacy key and its support isn't
       * required. */
      g_string_append (gstring, "Super");
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_HYPER_MASK)
    {
      if (seen_mod)
        g_string_append (gstring, "+");

      /* According to the [WAI-ARIA](https://www.w3.org/TR/uievents-key/#:~:text="Hyper")
       * reference, "Hyper" is considered a legacy key and its support isn't
       * required. */
      g_string_append (gstring, "Hyper");
      seen_mod = TRUE;
    }

  if (accelerator_mods & SIT_META_MASK)
    {
      if (seen_mod)
        g_string_append (gstring, "+");

      g_string_append (gstring, "Meta");
      seen_mod = TRUE;
    }

  if (seen_mod)
    g_string_append (gstring, "+");

  if (!append_keyval_accessible_name (accelerator_key, gstring) &&
      !append_keyval_accessible_graph (accelerator_key, gstring))
    {
      g_string_append (gstring, "Unidentified");
    }

  return g_string_free (gstring, FALSE);
}

/**
 * sit_accelerator_get_default_mod_mask:
 *
 * Gets the modifier mask.
 *
 * The modifier mask determines which modifiers are considered significant
 * for keyboard accelerators. This includes all keyboard modifiers except
 * for `SIT_LOCK_MASK`.
 *
 * Returns: the modifier mask for accelerators
 */
SitModifierType
sit_accelerator_get_default_mod_mask (void)
{
  return SIT_CONTROL_MASK|SIT_SHIFT_MASK|SIT_ALT_MASK|
         SIT_SUPER_MASK|SIT_HYPER_MASK|SIT_META_MASK;
}
