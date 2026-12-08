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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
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

#include "sitkeymap-wayland.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/mman.h>

#include "sit/display.h"
#include "sitwayland.h"

#include "sitdisplayprivate.h"
#include "sitdisplaydebugprivate.h"
#include "sitkeysprivate.h"

#include <xkbcommon/xkbcommon.h>

typedef struct _SitWaylandKeymap          SitWaylandKeymap;
typedef struct _SitWaylandKeymapClass     SitWaylandKeymapClass;

struct _SitWaylandKeymap
{
  SitKeymap parent_instance;

  struct xkb_keymap *xkb_keymap;
  struct xkb_state *xkb_state;

  PangoDirection *direction;
  gboolean bidi;
};

struct _SitWaylandKeymapClass
{
  SitKeymapClass parent_class;
};

#define SIT_TYPE_WAYLAND_KEYMAP          (_sit_wayland_keymap_get_type ())
#define SIT_WAYLAND_KEYMAP(object)       (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_KEYMAP, SitWaylandKeymap))
#define SIT_IS_WAYLAND_KEYMAP(object)    (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_KEYMAP))

GType _sit_wayland_keymap_get_type (void);

G_DEFINE_TYPE (SitWaylandKeymap, _sit_wayland_keymap, SIT_TYPE_KEYMAP)

static void
sit_wayland_keymap_finalize (GObject *object)
{
  SitWaylandKeymap *keymap = SIT_WAYLAND_KEYMAP (object);

  xkb_keymap_unref (keymap->xkb_keymap);
  xkb_state_unref (keymap->xkb_state);
  g_free (keymap->direction);

  G_OBJECT_CLASS (_sit_wayland_keymap_parent_class)->finalize (object);
}

static PangoDirection
sit_wayland_keymap_get_direction (SitKeymap *keymap)
{
  SitWaylandKeymap *keymap_wayland = SIT_WAYLAND_KEYMAP (keymap);
  int i;

  for (i = 0; i < xkb_keymap_num_layouts (keymap_wayland->xkb_keymap); i++)
    {
      if (xkb_state_layout_index_is_active (keymap_wayland->xkb_state, i, XKB_STATE_LAYOUT_EFFECTIVE))
        return keymap_wayland->direction[i];
    }

  return PANGO_DIRECTION_NEUTRAL;
}

static gboolean
sit_wayland_keymap_have_bidi_layouts (SitKeymap *keymap)
{
  SitWaylandKeymap *keymap_wayland = SIT_WAYLAND_KEYMAP (keymap);

  return keymap_wayland->bidi;
}

static gboolean
sit_wayland_keymap_get_caps_lock_state (SitKeymap *keymap)
{
  return xkb_state_led_name_is_active (SIT_WAYLAND_KEYMAP (keymap)->xkb_state,
                                       XKB_LED_NAME_CAPS);
}

static gboolean
sit_wayland_keymap_get_num_lock_state (SitKeymap *keymap)
{
  return xkb_state_led_name_is_active (SIT_WAYLAND_KEYMAP (keymap)->xkb_state,
                                       XKB_LED_NAME_NUM);
}

static gboolean
sit_wayland_keymap_get_scroll_lock_state (SitKeymap *keymap)
{
  return xkb_state_led_name_is_active (SIT_WAYLAND_KEYMAP (keymap)->xkb_state,
                                       XKB_LED_NAME_SCROLL);
}

static gboolean
sit_wayland_keymap_get_entries_for_keyval (SitKeymap *keymap,
                                           guint      keyval,
                                           GArray    *retval)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
  xkb_keycode_t keycode;
  xkb_keycode_t min_keycode, max_keycode;
  uint64_t len = retval->len;

  min_keycode = xkb_keymap_min_keycode (xkb_keymap);
  max_keycode = xkb_keymap_max_keycode (xkb_keymap);
  for (keycode = min_keycode; keycode < max_keycode; keycode++)
    {
      xkb_layout_index_t num_layouts, layout;
      num_layouts = xkb_keymap_num_layouts_for_key (xkb_keymap, keycode);
      for (layout = 0; layout < num_layouts; layout++)
        {
          xkb_level_index_t num_levels, level;
          num_levels = xkb_keymap_num_levels_for_key (xkb_keymap, keycode, layout);
          for (level = 0; level < num_levels; level++)
            {
              const xkb_keysym_t *syms;
              int num_syms, sym;
              num_syms = xkb_keymap_key_get_syms_by_level (xkb_keymap, keycode, layout, level, &syms);
              for (sym = 0; sym < num_syms; sym++)
                {
                  if (syms[sym] == keyval)
                    {
                      SitKeymapKey key;

                      key.keycode = keycode;
                      key.group = layout;
                      key.level = level;

                      g_array_append_val (retval, key);
                    }
                }
            }
        }
    }

  return retval->len > len;
}

static gboolean
sit_wayland_keymap_get_entries_for_keycode (SitKeymap     *keymap,
					    guint          hardware_keycode,
					    SitKeymapKey **keys,
					    guint        **keyvals,
					    int           *n_entries)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
  int num_layouts, layout;
  int num_entries;
  int i;

  num_layouts = xkb_keymap_num_layouts_for_key (xkb_keymap, hardware_keycode);

  num_entries = 0;
  for (layout = 0; layout < num_layouts; layout++)
    num_entries += xkb_keymap_num_levels_for_key (xkb_keymap, hardware_keycode,  layout);

 if (n_entries)
    *n_entries = num_entries;
  if (keys)
    *keys = g_new0 (SitKeymapKey, num_entries);
  if (keyvals)
    *keyvals = g_new0 (guint, num_entries);

  i = 0;
  for (layout = 0; layout < num_layouts; layout++)
    {
      int num_levels, level;
      num_levels = xkb_keymap_num_levels_for_key (xkb_keymap, hardware_keycode, layout);
      for (level = 0; level < num_levels; level++)
        {
          const xkb_keysym_t *syms;
          int num_syms;
          num_syms = xkb_keymap_key_get_syms_by_level (xkb_keymap, hardware_keycode, layout, level, &syms);
          if (keys)
            {
              (*keys)[i].keycode = hardware_keycode;
              (*keys)[i].group = layout;
              (*keys)[i].level = level;
            }
          if (keyvals && num_syms > 0)
            (*keyvals)[i] = syms[0];

          i++;
        }
    }

  return num_entries > 0;
}

static uint32_t
sit_wayland_keymap_lookup_key (SitKeymap          *keymap,
			       const SitKeymapKey *key)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
  const xkb_keysym_t *syms;
  int num_syms;

  num_syms = xkb_keymap_key_get_syms_by_level (xkb_keymap,
                                               key->keycode,
                                               key->group,
                                               key->level,
                                               &syms);
  if (num_syms > 0)
    return syms[0];
  else
    return XKB_KEY_NoSymbol;
}

static uint32_t
get_xkb_modifiers (struct xkb_keymap *xkb_keymap,
                   SitModifierType    state)
{
  uint32_t mods = 0;

  if (state & SIT_SHIFT_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_SHIFT);
  if (state & SIT_LOCK_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_CAPS);
  if (state & SIT_CONTROL_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_CTRL);
  if (state & SIT_ALT_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_ALT);
  if (state & SIT_SUPER_MASK)
    mods |= (1 << xkb_keymap_mod_get_index (xkb_keymap, "Super") | 1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_LOGO));
  if (state & SIT_HYPER_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, "Hyper");
  if (state & SIT_META_MASK)
    mods |= 1 << xkb_keymap_mod_get_index (xkb_keymap, "Meta");

  return mods;
}

static SitModifierType
get_sit_modifiers (struct xkb_keymap *xkb_keymap,
                   uint32_t           mods)
{
  SitModifierType state = 0;

  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_SHIFT)))
    state |= SIT_SHIFT_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_CAPS)))
    state |= SIT_LOCK_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_CTRL)))
    state |= SIT_CONTROL_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_ALT)))
    state |= SIT_ALT_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, XKB_MOD_NAME_LOGO)))
    state |= SIT_SUPER_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, "Super")))
    state |= SIT_SUPER_MASK;
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, "Hyper")))
    state |= SIT_HYPER_MASK;
  /* SIT treats MOD1 as a synonym for Alt, and does not expect it to
   * be mapped around, so we should avoid adding SIT_META_MASK if MOD1
   * is already included to avoid confusing SIT and applications that
   * rely on that behavior.
   */
  if (mods & (1 << xkb_keymap_mod_get_index (xkb_keymap, "Meta")) &&
      (state & SIT_ALT_MASK) == 0)
    state |= SIT_META_MASK;

  return state;
}

SitModifierType
sit_wayland_keymap_get_sit_modifiers (SitKeymap *keymap,
                                      guint32    mods)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;

  return get_sit_modifiers (xkb_keymap, mods);
}

static gboolean
sit_wayland_keymap_translate_keyboard_state (SitKeymap       *keymap,
					     guint            hardware_keycode,
					     SitModifierType  state,
					     int              group,
					     guint           *keyval,
					     int             *effective_group,
					     int             *effective_level,
					     SitModifierType *consumed_modifiers)
{
  struct xkb_keymap *xkb_keymap;
  struct xkb_state *xkb_state;
  uint32_t modifiers;
  uint32_t consumed;
  xkb_layout_index_t layout;
  xkb_level_index_t level;
  xkb_keysym_t sym;

  g_return_val_if_fail (keymap == NULL || SIT_IS_KEYMAP (keymap), FALSE);
  g_return_val_if_fail (group < 4, FALSE);

  xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;

  modifiers = get_xkb_modifiers (xkb_keymap, state);

  xkb_state = xkb_state_new (xkb_keymap);

  xkb_state_update_mask (xkb_state, modifiers, 0, 0, group, 0, 0);

  layout = xkb_state_key_get_layout (xkb_state, hardware_keycode);
  level = xkb_state_key_get_level (xkb_state, hardware_keycode, layout);
  sym = xkb_state_key_get_one_sym (xkb_state, hardware_keycode);
  consumed = xkb_state_key_get_consumed_mods (xkb_state, hardware_keycode);

  xkb_state_unref (xkb_state);

  if (keyval)
    *keyval = sym;
  if (effective_group)
    *effective_group = layout;
  if (effective_level)
    *effective_level = level;
  if (consumed_modifiers)
    *consumed_modifiers = get_sit_modifiers (xkb_keymap, consumed);

  return (sym != XKB_KEY_NoSymbol);
}

static uint32_t
sit_wayland_keymap_get_modifier_state (SitKeymap *keymap)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
  struct xkb_state *xkb_state = SIT_WAYLAND_KEYMAP (keymap)->xkb_state;
  xkb_mod_mask_t mods;

  mods = xkb_state_serialize_mods (xkb_state, XKB_STATE_MODS_EFFECTIVE);

  return get_sit_modifiers (xkb_keymap, mods);
}

static int
sit_wayland_keymap_get_active_layout_index (SitKeymap *keymap)
{
  struct xkb_keymap *xkb_keymap;
  struct xkb_state *xkb_state;

  xkb_keymap = _sit_wayland_keymap_get_xkb_keymap (keymap);
  xkb_state = _sit_wayland_keymap_get_xkb_state (keymap);

  for (int i = 0; i < xkb_keymap_num_layouts (xkb_keymap); i++)
    {
      if (xkb_state_layout_index_is_active (xkb_state, i, XKB_STATE_LAYOUT_EFFECTIVE))
        return i;
    }

  return -1;
}

static char **
sit_wayland_keymap_get_layout_names (SitKeymap *keymap)
{
  struct xkb_keymap *xkb_keymap;
  GStrvBuilder *names_builder;
  char **layout_names;
  int num_layouts;

  xkb_keymap = _sit_wayland_keymap_get_xkb_keymap (keymap);
  num_layouts = xkb_keymap_num_layouts (xkb_keymap);
  names_builder = g_strv_builder_new ();

  for (int i = 0; i < num_layouts; i++)
    {
      const char *layout_name = xkb_keymap_layout_get_name (xkb_keymap, i);
      g_strv_builder_add (names_builder, layout_name ? layout_name : "");
    }

  layout_names = g_strv_builder_end (names_builder);
  g_strv_builder_unref (names_builder);

  return layout_names;
}

static void
_sit_wayland_keymap_class_init (SitWaylandKeymapClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitKeymapClass *keymap_class = SIT_KEYMAP_CLASS (klass);

  object_class->finalize = sit_wayland_keymap_finalize;

  keymap_class->get_direction = sit_wayland_keymap_get_direction;
  keymap_class->have_bidi_layouts = sit_wayland_keymap_have_bidi_layouts;
  keymap_class->get_caps_lock_state = sit_wayland_keymap_get_caps_lock_state;
  keymap_class->get_num_lock_state = sit_wayland_keymap_get_num_lock_state;
  keymap_class->get_scroll_lock_state = sit_wayland_keymap_get_scroll_lock_state;
  keymap_class->get_entries_for_keyval = sit_wayland_keymap_get_entries_for_keyval;
  keymap_class->get_entries_for_keycode = sit_wayland_keymap_get_entries_for_keycode;
  keymap_class->lookup_key = sit_wayland_keymap_lookup_key;
  keymap_class->translate_keyboard_state = sit_wayland_keymap_translate_keyboard_state;
  keymap_class->get_modifier_state = sit_wayland_keymap_get_modifier_state;
  keymap_class->get_active_layout_index = sit_wayland_keymap_get_active_layout_index;
  keymap_class->get_layout_names = sit_wayland_keymap_get_layout_names;
}

static void
_sit_wayland_keymap_init (SitWaylandKeymap *keymap)
{
}

static void
update_direction (SitWaylandKeymap *keymap)
{
  int num_layouts;
  int i;
  int *rtl;
  xkb_keycode_t min_keycode, max_keycode;
  uint32_t key;
  gboolean have_rtl, have_ltr;

  num_layouts = xkb_keymap_num_layouts (keymap->xkb_keymap);

  keymap->direction = g_renew (PangoDirection, keymap->direction, num_layouts);
  rtl = g_newa (int, num_layouts);
  for (i = 0; i < num_layouts; i++)
    rtl[i] = 0;

  min_keycode = xkb_keymap_min_keycode (keymap->xkb_keymap);
  max_keycode = xkb_keymap_max_keycode (keymap->xkb_keymap);
  for (key = min_keycode; key < max_keycode; key++)
    {
       int layouts, layout;

       layouts = xkb_keymap_num_layouts_for_key (keymap->xkb_keymap, key);
       g_assert (layouts <= num_layouts);
       for (layout = 0; layout < layouts; layout++)
         {
           const xkb_keysym_t *syms;
           int num_syms;
           int sym;

           num_syms = xkb_keymap_key_get_syms_by_level (keymap->xkb_keymap, key, layout, 0, &syms);
           for (sym = 0; sym < num_syms; sym++)
             {
               PangoDirection dir;

               dir = sit_unichar_direction (xkb_keysym_to_utf32 (syms[sym]));
               switch (dir)
                 {
                 case PANGO_DIRECTION_RTL:
                   rtl[layout]++;
                   break;
                 case PANGO_DIRECTION_LTR:
                   rtl[layout]--;
                   break;
                 case PANGO_DIRECTION_TTB_LTR:
                 case PANGO_DIRECTION_TTB_RTL:
                 case PANGO_DIRECTION_WEAK_LTR:
                 case PANGO_DIRECTION_WEAK_RTL:
                 case PANGO_DIRECTION_NEUTRAL:
                 default:
                   break;
                 }
             }
         }
    }

  have_rtl = have_ltr = FALSE;
  for (i = 0; i < num_layouts; i++)
    {
      if (rtl[i] > 0)
        {
          keymap->direction[i] = PANGO_DIRECTION_RTL;
          have_rtl = TRUE;
        }
      else
        {
          keymap->direction[i] = PANGO_DIRECTION_LTR;
          have_ltr = TRUE;
        }
    }

  if (have_rtl && have_ltr)
    keymap->bidi = TRUE;
}

SitKeymap *
_sit_wayland_keymap_new (SitDisplay *display)
{
  SitWaylandKeymap *keymap;
  struct xkb_context *context;
  struct xkb_rule_names names;

  keymap = g_object_new (_sit_wayland_keymap_get_type(), NULL);
  SIT_KEYMAP (keymap)->display = display;

  context = xkb_context_new (0);

  names.rules = "evdev";
  names.model = "pc105";
  names.layout = "us";
  names.variant = "";
  names.options = "";
  keymap->xkb_keymap = xkb_keymap_new_from_names (context, &names, 0);
  keymap->xkb_state = xkb_state_new (keymap->xkb_keymap);
  xkb_context_unref (context);

  update_direction (keymap);

  return SIT_KEYMAP (keymap);
}

static void
print_modifiers (SitDisplay        *display,
                 struct xkb_keymap *keymap)
{
  int i, j;
  uint32_t real;
  struct xkb_state *state;
  GString *str;

  if (!SIT_DISPLAY_NOTE_ENABLED_FOR (display, INPUT))
    return;

  str = g_string_new ("");

  g_string_append (str, "modifiers:\n");
  for (i = 0; i < xkb_keymap_num_mods (keymap); i++)
    g_string_append_printf (str, "%s ", xkb_keymap_mod_get_name (keymap, i));
  g_string_append (str, "\n\n");

  g_string_append (str, "modifier mapping\n");
  state = xkb_state_new (keymap);
  for (i = 0; i < 8; i++)
    {
      gboolean need_arrow = TRUE;
      g_string_append_printf (str, "%s ", xkb_keymap_mod_get_name (keymap, i));
      for (j = 8; j < xkb_keymap_num_mods (keymap); j++)
        {
          xkb_state_update_mask (state, 1 << j, 0, 0, 0, 0, 0);
          real = xkb_state_serialize_mods (state, XKB_STATE_MODS_EFFECTIVE);
          if (real & (1 << i))
            {
              if (need_arrow)
                {
                  g_string_append (str, "-> ");
                  need_arrow = FALSE;
                }
              g_string_append_printf (str, "%s ", xkb_keymap_mod_get_name (keymap, j));
            }
        }
    }

  sit_debug_message ("%s", str->str);

  g_string_free (str, TRUE);

  xkb_state_unref (state);
}

void
_sit_wayland_keymap_update_from_fd (SitKeymap *keymap,
                                    uint32_t   format,
                                    uint32_t   fd,
                                    uint32_t   size)
{
  SitWaylandKeymap *keymap_wayland = SIT_WAYLAND_KEYMAP (keymap);
  struct xkb_context *context;
  struct xkb_keymap *xkb_keymap;
  char *map_str;

  context = xkb_context_new (0);

  map_str = mmap (NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (map_str == MAP_FAILED)
    {
      close(fd);
      return;
    }

  SIT_DISPLAY_NOTE_FOR (keymap->display, INPUT, "keymap:\n%s", map_str);

  xkb_keymap = xkb_keymap_new_from_string (context, map_str, format, 0);
  munmap (map_str, size);
  close (fd);

  if (!xkb_keymap)
    {
      g_warning ("Got invalid keymap from compositor, keeping previous/default one");
      xkb_context_unref (context);
      return;
    }

  print_modifiers (keymap->display, xkb_keymap);

  xkb_keymap_unref (keymap_wayland->xkb_keymap);
  keymap_wayland->xkb_keymap = xkb_keymap;

  xkb_state_unref (keymap_wayland->xkb_state);
  keymap_wayland->xkb_state = xkb_state_new (keymap_wayland->xkb_keymap);

  xkb_context_unref (context);

  update_direction (keymap_wayland);
}

struct xkb_keymap *
_sit_wayland_keymap_get_xkb_keymap (SitKeymap *keymap)
{
  return SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
}

struct xkb_state *
_sit_wayland_keymap_get_xkb_state (SitKeymap *keymap)
{
  return SIT_WAYLAND_KEYMAP (keymap)->xkb_state;
}

gboolean
_sit_wayland_keymap_key_is_modifier (SitKeymap *keymap,
                                     guint      keycode)
{
  struct xkb_keymap *xkb_keymap = SIT_WAYLAND_KEYMAP (keymap)->xkb_keymap;
  struct xkb_state *xkb_state;
  gboolean is_modifier;

  is_modifier = FALSE;

  xkb_state = xkb_state_new (xkb_keymap);

  if (xkb_state_update_key (xkb_state, keycode, XKB_KEY_DOWN) & XKB_STATE_MODS_EFFECTIVE)
    is_modifier = TRUE;

  xkb_state_unref (xkb_state);

  return is_modifier;
}
