/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2010 Red Hat, Inc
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

#pragma once

#include "sitkeys.h"

#include "sitdisplayenums.h"

G_BEGIN_DECLS

#define SIT_TYPE_KEYMAP              (sit_keymap_get_type ())
#define SIT_KEYMAP(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_KEYMAP, SitKeymap))
#define SIT_IS_KEYMAP(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_KEYMAP))
#define SIT_KEYMAP_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_KEYMAP, SitKeymapClass))
#define SIT_IS_KEYMAP_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_KEYMAP))
#define SIT_KEYMAP_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_KEYMAP, SitKeymapClass))

typedef struct _SitKeymap             SitKeymap;
typedef struct _SitKeymapClass SitKeymapClass;

struct _SitKeymapClass
{
  GObjectClass parent_class;

  PangoDirection (* get_direction)      (SitKeymap *keymap);
  gboolean (* have_bidi_layouts)        (SitKeymap *keymap);
  gboolean (* get_caps_lock_state)      (SitKeymap *keymap);
  gboolean (* get_num_lock_state)       (SitKeymap *keymap);
  gboolean (* get_scroll_lock_state)    (SitKeymap *keymap);
  gboolean (* get_entries_for_keyval)   (SitKeymap     *keymap,
                                         guint          keyval,
                                         GArray        *array);
  gboolean (* get_entries_for_keycode)  (SitKeymap     *keymap,
                                         guint          hardware_keycode,
                                         SitKeymapKey **keys,
                                         guint        **keyvals,
                                         int           *n_entries);
  guint (* lookup_key)                  (SitKeymap          *keymap,
                                         const SitKeymapKey *key);
  gboolean (* translate_keyboard_state) (SitKeymap       *keymap,
                                         guint            hardware_keycode,
                                         SitModifierType  state,
                                         int              group,
                                         guint           *keyval,
                                         int             *effective_group,
                                         int             *level,
                                         SitModifierType *consumed_modifiers);
  guint (* get_modifier_state)          (SitKeymap *keymap);
  gint (* get_active_layout_index)      (SitKeymap *keymap);
  gchar ** (* get_layout_names)         (SitKeymap *keymap);


  /* Signals */
  void (*direction_changed) (SitKeymap *keymap);
  void (*keys_changed)      (SitKeymap *keymap);
  void (*state_changed)     (SitKeymap *keymap);
};

struct _SitKeymap
{
  GObject     parent_instance;
  SitDisplay *display;

  /* We cache an array of SitKeymapKey entries for keyval -> keycode
   * lookup. Position 0 is unused.
   *
   * The hash table maps keyvals to values that have the number of keys
   * in the low 8 bits, and the position in the array in the rest.
   *
   * The cache is cleared before ::keys-changed is emitted.
   */
  GArray *cached_keys;
  GHashTable *cache;
};

GType sit_keymap_get_type (void) G_GNUC_CONST;

guint          sit_keymap_lookup_key               (SitKeymap           *keymap,
                                                    const SitKeymapKey  *key);
gboolean       sit_keymap_translate_keyboard_state (SitKeymap           *keymap,
                                                    guint                hardware_keycode,
                                                    SitModifierType      state,
                                                    int                  group,
                                                    guint               *keyval,
                                                    int                 *effective_group,
                                                    int                 *level,
                                                    SitModifierType     *consumed_modifiers);
gboolean       sit_keymap_get_entries_for_keyval   (SitKeymap           *keymap,
                                                    guint                keyval,
                                                    SitKeymapKey       **keys,
                                                    int                 *n_keys);
gboolean       sit_keymap_get_entries_for_keycode  (SitKeymap           *keymap,
                                                    guint                hardware_keycode,
                                                    SitKeymapKey       **keys,
                                                    guint              **keyvals,
                                                    int                 *n_entries);

PangoDirection sit_keymap_get_direction            (SitKeymap           *keymap);
gboolean       sit_keymap_have_bidi_layouts        (SitKeymap           *keymap);
gboolean       sit_keymap_get_caps_lock_state      (SitKeymap           *keymap);
gboolean       sit_keymap_get_num_lock_state       (SitKeymap           *keymap);
gboolean       sit_keymap_get_scroll_lock_state    (SitKeymap           *keymap);
guint          sit_keymap_get_modifier_state       (SitKeymap           *keymap);
gchar **       sit_keymap_get_layout_names         (SitKeymap           *keymap);
gint           sit_keymap_get_active_layout_index  (SitKeymap           *keymap);

void           sit_keymap_get_cached_entries_for_keyval (SitKeymap     *keymap,
                                                         guint          keyval,
                                                         SitKeymapKey **keys,
                                                         guint         *n_keys);

G_END_DECLS

