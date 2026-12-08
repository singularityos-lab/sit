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

#include "sitdisplayprivate-broadway.h"
#include "sitdisplay-broadway.h"
#include "sitkeysprivate.h"
#include "sitkeysyms.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <limits.h>
#include <errno.h>

typedef struct _SitBroadwayKeymap   SitBroadwayKeymap;
typedef struct _SitKeymapClass SitBroadwayKeymapClass;

#define SIT_TYPE_BROADWAY_KEYMAP          (sit_broadway_keymap_get_type ())
#define SIT_BROADWAY_KEYMAP(object)       (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_BROADWAY_KEYMAP, SitBroadwayKeymap))
#define SIT_IS_BROADWAY_KEYMAP(object)    (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_BROADWAY_KEYMAP))

static GType sit_broadway_keymap_get_type (void);

typedef struct _DirectionCacheEntry DirectionCacheEntry;

struct _SitBroadwayKeymap
{
  SitKeymap     parent_instance;
};

struct _SitBroadwayKeymapClass
{
  SitKeymapClass keymap_class;
};

G_DEFINE_TYPE (SitBroadwayKeymap, sit_broadway_keymap, SIT_TYPE_KEYMAP)

static void  sit_broadway_keymap_finalize   (GObject           *object);

static void
sit_broadway_keymap_init (SitBroadwayKeymap *keymap)
{
}

static void
sit_broadway_keymap_finalize (GObject *object)
{
  G_OBJECT_CLASS (sit_broadway_keymap_parent_class)->finalize (object);
}

SitKeymap*
_sit_broadway_display_get_keymap (SitDisplay *display)
{
  SitBroadwayDisplay *broadway_display;

  g_return_val_if_fail (SIT_IS_DISPLAY (display), NULL);
  broadway_display = SIT_BROADWAY_DISPLAY (display);

  if (!broadway_display->keymap)
    broadway_display->keymap = g_object_new (sit_broadway_keymap_get_type (), NULL);

  broadway_display->keymap->display = display;

  return broadway_display->keymap;
}

static PangoDirection
sit_broadway_keymap_get_direction (SitKeymap *keymap)
{
  return PANGO_DIRECTION_NEUTRAL;
}

static gboolean
sit_broadway_keymap_have_bidi_layouts (SitKeymap *keymap)
{
  return FALSE;
}

static gboolean
sit_broadway_keymap_get_caps_lock_state (SitKeymap *keymap)
{
  return FALSE;
}

static gboolean
sit_broadway_keymap_get_num_lock_state (SitKeymap *keymap)
{
  return FALSE;
}

static gboolean
sit_broadway_keymap_get_scroll_lock_state (SitKeymap *keymap)
{
  return FALSE;
}

static gboolean
sit_broadway_keymap_get_entries_for_keyval (SitKeymap     *keymap,
                                            guint          keyval,
                                            GArray        *retval)
{
  SitKeymapKey key;

  key.keycode = keyval;
  key.group = 0;
  key.level = 0;

  g_array_append_val (retval, key);

  return TRUE;
}

static gboolean
sit_broadway_keymap_get_entries_for_keycode (SitKeymap     *keymap,
					     guint          hardware_keycode,
					     SitKeymapKey **keys,
					     guint        **keyvals,
					     int           *n_entries)
{
  if (n_entries)
    *n_entries = 1;
  if (keys)
    {
      *keys = g_new0 (SitKeymapKey, 1);
      (*keys)->keycode = hardware_keycode;
    }
  if (keyvals)
    {
      *keyvals = g_new0 (guint, 1);
      (*keyvals)[0] = hardware_keycode;
    }
  return TRUE;
}

static guint
sit_broadway_keymap_lookup_key (SitKeymap          *keymap,
				const SitKeymapKey *key)
{
  return key->keycode;
}


static gboolean
sit_broadway_keymap_translate_keyboard_state (SitKeymap       *keymap,
					      guint            hardware_keycode,
					      SitModifierType  state,
					      int              group,
					      guint           *keyval,
					      int             *effective_group,
					      int             *level,
					      SitModifierType *consumed_modifiers)
{
  if (keyval)
    *keyval = hardware_keycode;
  if (effective_group)
    *effective_group = 0;
  if (level)
    *level = 0;
  return TRUE;
}

static void
sit_broadway_keymap_class_init (SitBroadwayKeymapClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitKeymapClass *keymap_class = SIT_KEYMAP_CLASS (klass);

  object_class->finalize = sit_broadway_keymap_finalize;

  keymap_class->get_direction = sit_broadway_keymap_get_direction;
  keymap_class->have_bidi_layouts = sit_broadway_keymap_have_bidi_layouts;
  keymap_class->get_caps_lock_state = sit_broadway_keymap_get_caps_lock_state;
  keymap_class->get_num_lock_state = sit_broadway_keymap_get_num_lock_state;
  keymap_class->get_scroll_lock_state = sit_broadway_keymap_get_scroll_lock_state;
  keymap_class->get_entries_for_keyval = sit_broadway_keymap_get_entries_for_keyval;
  keymap_class->get_entries_for_keycode = sit_broadway_keymap_get_entries_for_keycode;
  keymap_class->lookup_key = sit_broadway_keymap_lookup_key;
  keymap_class->translate_keyboard_state = sit_broadway_keymap_translate_keyboard_state;
}

